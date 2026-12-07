// Unit tests for the ported Person A layer (IDatabase + UarmsException + UserContext).
// Compiles with standard C++17 (no MySQL server or /clr required).
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "../../cpp/Common/IDatabase.h"
#include "../../cpp/Common/UarmsException.h"
#include "../../cpp/PersonA/AdminStaff.h"
#include "../../cpp/PersonA/AdminStaffRepository.h"
#include "../../cpp/PersonA/AuditLogger.h"
#include "../../cpp/PersonA/AuthService.h"
#include "../../cpp/PersonA/Config.h"
#include "../../cpp/PersonA/Faculty.h"
#include "../../cpp/PersonA/FacultyRepository.h"
#include "../../cpp/PersonA/PasswordHasher.h"
#include "../../cpp/PersonA/Person.h"
#include "../../cpp/PersonA/Sha256.h"
#include "../../cpp/PersonA/Student.h"
#include "../../cpp/PersonA/StudentRepository.h"
#include "../../cpp/PersonA/TransactionManager.h"
#include "../../cpp/PersonA/User.h"
#include "../../cpp/PersonC/cpp\Common\UserContext.h"

using namespace uarms;
using namespace uarms::people;

static int g_failures = 0;
static int g_checks = 0;
#define CHECK(cond)                                                       \
    do                                                                    \
    {                                                                     \
        ++g_checks;                                                       \
        if (!(cond))                                                      \
        {                                                                 \
            std::cerr << "  FAIL  " #cond " (line " << __LINE__ << ")\n"; \
            ++g_failures;                                                 \
        }                                                                 \
    } while (0)

struct RecordedCall
{
    std::string sql;
    std::vector<std::string> params;
};

class MockDatabase : public IDatabase
{
public:
    std::vector<RecordedCall> calls;
    std::vector<std::vector<Row>> queryQueue;
    unsigned long long nextAffected = 1;
    unsigned long long nextInsertId = 1;
    bool throwOnNextExecute = false;

    std::vector<Row> query(const std::string &sql, const std::vector<std::string> &params = {}) override
    {
        calls.push_back({sql, params});
        if (queryQueue.empty())
            return {};
        auto r = std::move(queryQueue.front());
        queryQueue.erase(queryQueue.begin());
        return r;
    }

    unsigned long long execute(const std::string &sql, const std::vector<std::string> &params = {}) override
    {
        calls.push_back({sql, params});
        if (throwOnNextExecute)
        {
            throwOnNextExecute = false;
            throw DatabaseException("Simulated DB error");
        }
        return nextAffected;
    }

    unsigned long long lastInsertId() override { return nextInsertId; }

    void clear()
    {
        calls.clear();
        queryQueue.clear();
        throwOnNextExecute = false;
    }
};

static void testPolymorphismAndValidation()
{
    std::cout << "1. Polymorphism & Validation\n";
    Student s;
    s.setFirstName("Ama");
    s.setMiddleName("K");
    s.setLastName("Mensah");
    s.setEmail("ama.mensah@ashesi.edu.gh");
    s.setProgrammeId(3);
    s.setStatus("ACTIVE");

    Faculty f;
    f.setFirstName("Kwame");
    f.setLastName("Boateng");
    f.setEmail("kwame.boateng@ashesi.edu.gh");
    f.setAcademicRank("Senior Lecturer");

    AdminStaff a;
    a.setFirstName("Efua");
    a.setLastName("Owusu");
    a.setEmail("efua.owusu@ashesi.edu.gh");
    a.setJobTitle("Registrar");

    std::vector<const Person *> people = {&s, &f, &a};
    CHECK(people[0]->getRole() == "STUDENT");
    CHECK(people[1]->getRole() == "FACULTY");
    CHECK(people[2]->getRole() == "ADMIN");
    CHECK(people[0]->getFullName() == "Ama K Mensah");

    std::ostringstream oss;
    for (const Person *p : people)
        p->displayProfile(oss);
    CHECK(oss.str().find("Senior Lecturer") != std::string::npos);
    CHECK(oss.str().find("Registrar") != std::string::npos);

    bool threw = false;
    try
    {
        s.setEmail("not-an-email");
    }
    catch (const std::invalid_argument &)
    {
        threw = true;
    }
    CHECK(threw);
    threw = false;
    try
    {
        s.setStatus("EXPELLED");
    }
    catch (const std::invalid_argument &)
    {
        threw = true;
    }
    CHECK(threw);
}

static void testPasswordHashing()
{
    std::cout << "2. PasswordHasher & Sha256\n";
    std::string h1 = PasswordHasher::hash("Admin@123");
    std::string h2 = PasswordHasher::hash("Admin@123");
    CHECK(h1.rfind("sha256$", 0) == 0);
    CHECK(h1 != h2); // distinct random salts
    CHECK(PasswordHasher::verify("Admin@123", h1));
    CHECK(!PasswordHasher::verify("WrongPass", h1));
    CHECK(!PasswordHasher::verify("Admin@123", "malformed"));

    std::string reason;
    CHECK(!PasswordHasher::isAcceptable("short1", reason));
    CHECK(!PasswordHasher::isAcceptable("onlyletters", reason));
    CHECK(PasswordHasher::isAcceptable("Valid1234", reason));
    std::string tmp = PasswordHasher::generateTemporaryPassword();
    CHECK(PasswordHasher::isAcceptable(tmp, reason));
}

static void testAuthAndUserContext()
{
    std::cout << "3. AuthService, Lockout & UserContext\n";
    MockDatabase db;
    AuditLogger audit(db);
    AuthService auth(db, audit);
    std::string msg;

    const std::string hash = PasswordHasher::hash("Test@1234");

    // Unknown user
    db.queryQueue.push_back({});
    CHECK(!auth.login("nobody", "x", msg).has_value());
    CHECK(msg == "Invalid username or password.");
    CHECK(db.calls.back().sql.find("INSERT INTO audit_log") != std::string::npos);
    CHECK(db.calls.back().params[0].empty()); // user_id = 0 -> "" for NULLIF

    // Successful student login -> UserContext
    db.clear();
    db.queryQueue.push_back({{{"user_id", "42"},
                              {"password_hash", hash},
                              {"role", "STUDENT"},
                              {"person_id", "105"},
                              {"is_active", "1"},
                              {"failed_attempts", "0"},
                              {"is_locked", "0"}}});
    auto ctx = auth.loginContext("202300105", "Test@1234", msg);
    CHECK(ctx.has_value());
    CHECK(ctx->userId() == 42);
    CHECK(ctx->isStudent());
    CHECK(ctx->studentId() == 105);
    CHECK(ctx->facultyId() == 0);

    bool authThrew = false;
    try
    {
        ctx->requireAdmin("delete student");
    }
    catch (const AuthorizationException &)
    {
        authThrew = true;
    }
    CHECK(authThrew);

    // Lockout on 5th failed attempt
    db.clear();
    db.queryQueue.push_back({{{"user_id", "7"},
                              {"password_hash", hash},
                              {"role", "FACULTY"},
                              {"person_id", "7"},
                              {"is_active", "1"},
                              {"failed_attempts", "4"},
                              {"is_locked", "0"}}});
    CHECK(!auth.login("f0007", "bad", msg).has_value());
    CHECK(msg.find("locked") != std::string::npos);
    CHECK(db.calls[1].sql.find("DATE_ADD(NOW(), INTERVAL CAST(? AS SIGNED) MINUTE)") != std::string::npos);

    // Locked account rejects even correct password
    db.clear();
    db.queryQueue.push_back({{{"user_id", "7"},
                              {"password_hash", hash},
                              {"role", "FACULTY"},
                              {"person_id", "7"},
                              {"is_active", "1"},
                              {"failed_attempts", "0"},
                              {"is_locked", "1"}}});
    CHECK(!auth.login("f0007", "Test@1234", msg).has_value());
    CHECK(msg.find("locked") != std::string::npos);

    // Reset password only affects active accounts
    db.clear();
    db.nextAffected = 0;
    CHECK(!auth.resetPassword(Role::STUDENT, 999, "NewPass99"));
    CHECK(db.calls[0].sql.find("is_active = 1") != std::string::npos);
}

static void testTransactionsAndAuditResilience()
{
    std::cout << "4. TransactionManager & AuditLogger Resilience\n";
    MockDatabase db;
    TransactionManager tx(db);

    {
        ScopedTransaction outer(tx);
        {
            ScopedTransaction inner(tx);
            inner.commit();
            CHECK(db.calls.size() == 1); // only START TRANSACTION so far
        }
        outer.commit();
        CHECK(db.calls.size() == 2);
        CHECK(db.calls[0].sql == "START TRANSACTION");
        CHECK(db.calls[1].sql == "COMMIT");
    }

    db.clear();
    {
        ScopedTransaction guard(tx);
        // destructor without commit() must rollback
    }
    CHECK(db.calls.size() == 2);
    CHECK(db.calls[0].sql == "START TRANSACTION");
    CHECK(db.calls[1].sql == "ROLLBACK");

    // AuditLogger must swallow DatabaseException
    db.clear();
    db.throwOnNextExecute = true;
    AuditLogger audit(db);
    audit.log(1, "CREATE", "student", 5, "test"); // should not throw
    CHECK(db.calls.size() == 1);
}

static void testRepositories()
{
    std::cout << "5. Student, Faculty & AdminStaff Repositories\n";
    MockDatabase db;

    // StudentRepository::create
    StudentRepository sRepo(db);
    Student s;
    s.setFirstName("Kofi");
    s.setLastName("Asare");
    s.setEmail("kofi.asare@ashesi.edu.gh");
    db.nextInsertId = 123;
    int newId = sRepo.create(s);
    CHECK(newId == 123);
    CHECK(db.calls.size() == 2);
    CHECK(db.calls[0].sql.find("NULLIF(?, '')") != std::string::npos);
    CHECK(db.calls[0].params[11].empty()); // programme_id = 0 -> ""
    CHECK(db.calls[1].sql.find("UPDATE students SET student_number") != std::string::npos);

    // StudentRepository::search pagination
    db.clear();
    db.queryQueue.push_back({{{"cnt", "45"}}});
    db.queryQueue.push_back({{{"student_id", "123"}, {"student_number", "202600123"}, {"first_name", "Kofi"}, {"middle_name", ""}, {"last_name", "Asare"}, {"date_of_birth", ""}, {"gender", ""}, {"email", "kofi.asare@ashesi.edu.gh"}, {"phone", ""}, {"address", ""}, {"nationality", ""}, {"emergency_contact_name", ""}, {"emergency_contact_phone", ""}, {"programme_id", ""}, {"admission_date", ""}, {"previous_school", ""}, {"status", "ACTIVE"}, {"is_active", "1"}}});
    int total = 0;
    auto found = sRepo.search("Asare", 2, total);
    CHECK(total == 45);
    CHECK(found.size() == 1);
    CHECK(found[0].getId() == 123);
    CHECK(found[0].getProgrammeId() == 0);
    CHECK(db.calls[1].sql.find("LIMIT 20 OFFSET 20") != std::string::npos);

    // FacultyRepository::deactivate (transactional)
    db.clear();
    FacultyRepository fRepo(db);
    CHECK(fRepo.deactivate(7));
    CHECK(db.calls.size() == 4);
    CHECK(db.calls[0].sql == "START TRANSACTION");
    CHECK(db.calls[1].sql.find("UPDATE faculty SET is_active = 0") != std::string::npos);
    CHECK(db.calls[2].sql.find("UPDATE users SET is_active = 0") != std::string::npos);
    CHECK(db.calls[3].sql == "COMMIT");

    // AdminStaffRepository::findById
    db.clear();
    AdminStaffRepository aRepo(db);
    db.queryQueue.push_back({{{"admin_id", "1"}, {"staff_number", "A0001"}, {"first_name", "Efua"}, {"middle_name", ""}, {"last_name", "Owusu"}, {"date_of_birth", ""}, {"gender", ""}, {"email", "efua@ashesi.edu.gh"}, {"phone", ""}, {"address", ""}, {"nationality", ""}, {"emergency_contact_name", ""}, {"emergency_contact_phone", ""}, {"job_title", "Registrar"}, {"office", "Admin 101"}, {"hire_date", ""}, {"is_active", "1"}}});
    auto adm = aRepo.findById(1);
    CHECK(adm.has_value());
    CHECK(adm->getIdentifier() == "A0001");
    CHECK(adm->getJobTitle() == "Registrar");
}

int main()
{
    testPolymorphismAndValidation();
    testPasswordHashing();
    testAuthAndUserContext();
    testTransactionsAndAuditResilience();
    testRepositories();

    std::cout << "\nSummary: " << (g_checks - g_failures) << "/" << g_checks << " checks passed.\n";
    return g_failures == 0 ? 0 : 1;
}
