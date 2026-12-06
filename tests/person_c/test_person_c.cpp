// Integration test for the Person C module against a real MySQL-compatible database.
#include <iostream>
#include <functional>
#include "MariaDbDatabase.h"
#include "../../cpp/PersonC/FeeService.h"
#include "../../cpp/PersonC/GradeService.h"
#include "../../cpp/PersonC/GraduationService.h"
#include "../../cpp/PersonC/GraduatingListReport.h"
#include "../../cpp/PersonC/TranscriptService.h"

static int failures = 0, checks = 0;
#define CHECK(cond) do { ++checks; if (!(cond)) { ++failures; std::cout << "FAIL line " << __LINE__ << ": " #cond "\n"; } } while (0)
template <class Ex> static bool throws(const std::function<void()>& f) { try { f(); } catch (const Ex&) { return true; } catch (...) { return false; } return false; }

int main(int argc, char** argv) {
    MariaDbDatabase db(argv[1], argc > 2 ? argv[2] : "root", "uarms_db", argc > 3 ? argv[3] : "");
    GradeService grades(db); FeeService fees(db); GraduationService grad(db); TranscriptService tr(db);
    UserContext admin(1, Role::ADMIN), esi(2, Role::FACULTY, 0, 1), yaw(3, Role::FACULTY, 0, 2);
    UserContext ama(4, Role::STUDENT, 1), kofi(5, Role::STUDENT, 2);

    // --- grading rules and permissions
    grades.assignGrade(esi, 1, 85, "initial");          // Ama CS101 A
    grades.assignGrade(esi, 2, 72, "initial");          // Ama CS102 B
    grades.assignGrade(esi, 3, 40, "initial");          // Kofi CS101 F
    grades.assignGrade(admin, 4, 90, "initial");        // Kofi CS102 A
    grades.assignGrade(esi, 3, 62, "remark");           // Kofi CS101 -> C
    grades.assignGrade(yaw, 6, 66.5, "initial");        // Ama CS201 C+ (yaw teaches it)
    CHECK(throws<ValidationException>([&] { grades.assignGrade(esi, 5, 101, "x"); }));
    CHECK(throws<AuthorizationException>([&] { grades.assignGrade(ama, 5, 50, "x"); }));
    CHECK(throws<DatabaseException>([&] { grades.assignGrade(yaw, 5, 50, "not mine"); }));
    CHECK(grades.getGrade(esi, 1).letter() == "A");
    CHECK(grades.getGrade(ama, 1).score() == 85.0);
    CHECK(throws<NotFoundException>([&] { grades.getGrade(kofi, 1); }));      // not his grade
    CHECK(throws<NotFoundException>([&] { grades.getGrade(yaw, 1); }));       // not her offering
    auto sheet = grades.markSheet(esi, 1, 1);
    CHECK(sheet.size() == 3);
    bool sawUngraded = false; for (auto& g : sheet) if (!g.isGraded()) sawUngraded = true;
    CHECK(sawUngraded);                                                        // Efua not graded
    CHECK(grades.markSheetCount(esi, 1) == 3);
    CHECK(throws<AuthorizationException>([&] { grades.markSheet(yaw, 1, 1); }));
    auto hist = grades.history(admin, 3);
    CHECK(hist.size() == 2 && !hist[0].hadOldScore && hist[1].oldScore == 40.0 && hist[1].newScore == 62.0);

    // --- transcript and GPA (Ama: 3*4 + 4*3 + 3*2.5 = 31.5 / 10 = 3.15)
    Transcript t = tr.build(admin, 1);
    CHECK(t.lines().size() == 3);
    CHECK(t.semesters().size() == 2);
    CHECK(std::abs(t.cumulativeGpa() - 3.15) < 0.001);
    CHECK(std::abs(t.semesterGpa("2026 Sem1") - 24.0 / 7.0) < 0.001);
    CHECK(throws<AuthorizationException>([&] { tr.build(kofi, 1); }));
    CHECK(throws<AuthorizationException>([&] { tr.build(esi, 1); }));
    CHECK(tr.build(ama, 1).lines().size() == 3);
    std::cout << tr.report(admin, 1).render();

    // --- graduating list: Ama lacks nothing required (CS101, CS102 passed) -> 3.15 Second Upper; Kofi 3.14? (3*2+4*4)/7=3.14
    auto g = grad.allGraduates(admin);
    CHECK(g.size() == 2);
    CHECK(grad.graduateCount(admin) == 2);
    CHECK(g[0].studentNumber() == "S002" ? false : true);                     // Ama (3.15) first
    CHECK(g[0].graduatingClass() == "Second Class Upper");
    CHECK(throws<AuthorizationException>([&] { grad.graduates(esi, 1); }));
    std::cout << GraduatingListReport(g).render();
    auto classes = grad.listClasses(admin);
    CHECK(classes.size() == 4 && grad.classify(classes, 3.605) == "First Class" && grad.classify(classes, 1.2) == "Not qualified");

    // --- grade scale CRUD
    CHECK(grades.loadScale().letterFor(79.99) == "B+");
    CHECK(throws<ValidationException>([&] { grades.createScaleEntry(admin, GradeScaleEntry("A+", 95, 100, 4.0)); }));
    CHECK(throws<AuthorizationException>([&] { grades.createScaleEntry(esi, GradeScaleEntry("A+", 95, 100, 4.0)); }));
    grades.updateScaleEntry(admin, GradeScaleEntry("D", 50, 54.99, 1.2));
    CHECK(std::abs(grades.loadScale().pointFor("D") - 1.2) < 0.001);
    grades.updateScaleEntry(admin, GradeScaleEntry("D", 50, 54.99, 1.0));
    CHECK(throws<DatabaseException>([&] { grades.deleteScaleEntry(admin, "A"); }));   // in use -> blocked
    grades.deleteScaleEntry(admin, "F");
    grades.createScaleEntry(admin, GradeScaleEntry("F", 0, 49.99, 0));

    // --- graduation class CRUD
    CHECK(throws<ValidationException>([&] { grad.createClass(admin, GraduationClass("Dup", 3.5, 3.7)); }));
    grad.updateClass(admin, classes.back().classId(), GraduationClass("Pass", 2.00, 2.49));
    CHECK(grad.listClasses(admin).back().name() == "Pass");
    grad.updateClass(admin, classes.back().classId(), GraduationClass("Third Class", 2.00, 2.49));
    CHECK(throws<AuthorizationException>([&] { grad.deleteClass(esi, 1); }));

    // --- fees
    long feeId = static_cast<long>(1);
    CHECK(fees.listFees(admin, 0, 1).size() == 1);
    long pid = fees.recordPayment(admin, FeePayment(1, feeId, 400, "R-001"));
    CHECK(pid > 0);
    CHECK(throws<ValidationException>([&] { fees.recordPayment(admin, FeePayment(1, feeId, 700, "R-002")); }));  // 400+700 > 1000
    fees.recordPayment(admin, FeePayment(1, feeId, 600, ""));                                                      // auto reference
    auto bal = fees.balances(ama, 1);
    CHECK(bal.size() == 1 && bal[0].balance == 0.0 && bal[0].amountPaid == 1000.0);
    CHECK(throws<AuthorizationException>([&] { fees.balances(ama, 2); }));
    CHECK(throws<AuthorizationException>([&] { fees.recordPayment(ama, FeePayment(1, feeId, 1, "x")); }));
    CHECK(throws<AuthorizationException>([&] { fees.listPayments(esi, 1, 1); }));
    CHECK(fees.listPayments(ama, 1, 1).size() == 2);
    CHECK(throws<ValidationException>([&] { fees.updatePayment(admin, pid, 500, "R-001"); }));   // would be 1100
    fees.updatePayment(admin, pid, 300, "R-001A");
    CHECK(fees.balances(admin, 1)[0].balance == 100.0);
    fees.deletePayment(admin, pid);
    CHECK(fees.listPayments(admin, 1, 1).size() == 1);
    long f2 = fees.createFee(admin, FeeStructure(1, "2027/2028", 1200));
    fees.updateFee(admin, f2, 1250);
    CHECK(throws<DatabaseException>([&] { fees.createFee(admin, FeeStructure(1, "2027/2028", 1)); }));   // duplicate year
    fees.deleteFee(admin, f2);
    CHECK(throws<ValidationException>([&] { FeePayment(1, 1, -5, "x"); }));
    std::cout << fees.statement(admin, 2).render();

    // --- delete grade
    CHECK(throws<AuthorizationException>([&] { grades.deleteGrade(esi, 1); }));
    grades.deleteGrade(admin, 1);
    CHECK(throws<NotFoundException>([&] { grades.getGrade(admin, 1); }));
    CHECK(tr.build(admin, 1).lines().size() == 2);

    std::cout << "\n" << (checks - failures) << "/" << checks << " checks passed\n";
    return failures ? 1 : 0;
}
