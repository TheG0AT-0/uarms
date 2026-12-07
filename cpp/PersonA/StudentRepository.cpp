#include "StudentRepository.h"

#include "../Common/Paging.h"
#include "Config.h"
#include "SqlHelpers.h"
#include "TransactionManager.h"

namespace uarms
{
    namespace people
    {

        namespace
        {

            const char *COLUMNS =
                "student_id, student_number, first_name, middle_name, last_name, date_of_birth, gender, email, phone, "
                "address, nationality, emergency_contact_name, emergency_contact_phone, programme_id, admission_date, "
                "previous_school, status, is_active";

        } // namespace

        StudentRepository::StudentRepository(IDatabase &db) : m_db(db) {}

        Student StudentRepository::fromRow(const Row &r)
        {
            Student s;
            s.setId(readInt(r, "student_id"));
            s.setIdentifier(readText(r, "student_number"));
            s.setFirstName(readText(r, "first_name"));
            s.setMiddleName(readText(r, "middle_name"));
            s.setLastName(readText(r, "last_name"));
            s.setDateOfBirth(readText(r, "date_of_birth"));
            s.setGender(readText(r, "gender"));
            s.setEmail(readText(r, "email"));
            s.setPhone(readText(r, "phone"));
            s.setAddress(readText(r, "address"));
            s.setNationality(readText(r, "nationality"));
            s.setEmergencyContactName(readText(r, "emergency_contact_name"));
            s.setEmergencyContactPhone(readText(r, "emergency_contact_phone"));
            s.setProgrammeId(readInt(r, "programme_id", 0));
            s.setAdmissionDate(readText(r, "admission_date"));
            s.setPreviousSchool(readText(r, "previous_school"));
            s.setStatus(readText(r, "status"));
            s.setActive(readInt(r, "is_active", 1) != 0);
            return s;
        }

        int StudentRepository::create(const Student &s)
        {
            m_db.execute(
                "INSERT INTO students (student_number, first_name, middle_name, last_name, date_of_birth, gender, email, "
                "phone, address, nationality, emergency_contact_name, emergency_contact_phone, programme_id, "
                "admission_date, previous_school, status) "
                "VALUES (SUBSTRING(REPLACE(UUID(), '-', ''), 1, 20), ?, NULLIF(?, ''), ?, NULLIF(?, ''), NULLIF(?, ''), ?, "
                "NULLIF(?, ''), NULLIF(?, ''), NULLIF(?, ''), NULLIF(?, ''), NULLIF(?, ''), NULLIF(?, ''), "
                "NULLIF(?, ''), NULLIF(?, ''), ?)",
                {s.getFirstName(),
                 optText(s.getMiddleName()),
                 s.getLastName(),
                 optText(s.getDateOfBirth()),
                 optText(s.getGender()),
                 s.getEmail(),
                 optText(s.getPhone()),
                 optText(s.getAddress()),
                 optText(s.getNationality()),
                 optText(s.getEmergencyContactName()),
                 optText(s.getEmergencyContactPhone()),
                 optId(s.getProgrammeId()),
                 optText(s.getAdmissionDate()),
                 optText(s.getPreviousSchool()),
                 s.getStatus()});

            const int id = static_cast<int>(m_db.lastInsertId());
            m_db.execute(
                "UPDATE students SET student_number = CONCAT(YEAR(COALESCE(admission_date, CURDATE())), LPAD(student_id, 5, '0')) "
                "WHERE student_id = ?",
                {std::to_string(id)});
            return id;
        }

        std::optional<Student> StudentRepository::findById(int id)
        {
            auto rows = m_db.query(std::string("SELECT ") + COLUMNS + " FROM students WHERE student_id = ?",
                                   {std::to_string(id)});
            if (rows.empty())
            {
                return std::nullopt;
            }
            return fromRow(rows[0]);
        }

        std::vector<Student> StudentRepository::search(const std::string &keyword, int page, int &total)
        {
            if (page < 1)
                page = 1;
            const bool filtered = !keyword.empty();
            const int idValue = looksLikeId(keyword) ? std::stoi(keyword) : 0;
            const std::string prefix = keyword + "%";
            const std::string where = filtered
                                          ? " WHERE is_active = 1 AND (student_id = ? OR student_number LIKE ? OR last_name LIKE ? OR first_name LIKE ?)"
                                          : " WHERE is_active = 1";

            std::vector<std::string> params;
            if (filtered)
            {
                params = {std::to_string(idValue), prefix, prefix, prefix};
            }

            auto countRows = m_db.query("SELECT COUNT(*) AS cnt FROM students" + where, params);
            total = countRows.empty() ? 0 : readInt(countRows[0], "cnt", 0);

            auto rows = m_db.query(
                std::string("SELECT ") + COLUMNS + " FROM students" + where +
                    " ORDER BY last_name, first_name, student_id" +
                    paging::limitClause(static_cast<std::size_t>(page), PAGE_SIZE),
                params);

            std::vector<Student> students;
            students.reserve(rows.size());
            for (const auto &r : rows)
            {
                students.push_back(fromRow(r));
            }
            return students;
        }

        bool StudentRepository::update(const Student &s)
        {
            m_db.execute(
                "UPDATE students SET first_name = ?, middle_name = NULLIF(?, ''), last_name = ?, "
                "date_of_birth = NULLIF(?, ''), gender = NULLIF(?, ''), email = ?, phone = NULLIF(?, ''), "
                "address = NULLIF(?, ''), nationality = NULLIF(?, ''), emergency_contact_name = NULLIF(?, ''), "
                "emergency_contact_phone = NULLIF(?, ''), programme_id = NULLIF(?, ''), admission_date = NULLIF(?, ''), "
                "previous_school = NULLIF(?, ''), status = ? WHERE student_id = ?",
                {s.getFirstName(),
                 optText(s.getMiddleName()),
                 s.getLastName(),
                 optText(s.getDateOfBirth()),
                 optText(s.getGender()),
                 s.getEmail(),
                 optText(s.getPhone()),
                 optText(s.getAddress()),
                 optText(s.getNationality()),
                 optText(s.getEmergencyContactName()),
                 optText(s.getEmergencyContactPhone()),
                 optId(s.getProgrammeId()),
                 optText(s.getAdmissionDate()),
                 optText(s.getPreviousSchool()),
                 s.getStatus(),
                 std::to_string(s.getId())});

            auto rows = m_db.query("SELECT COUNT(*) AS cnt FROM students WHERE student_id = ?",
                                   {std::to_string(s.getId())});
            return !rows.empty() && readInt(rows[0], "cnt", 0) > 0;
        }

        bool StudentRepository::deactivate(int id)
        {
            TransactionManager tx(m_db);
            ScopedTransaction guard(tx);
            const unsigned long long changed = m_db.execute(
                "UPDATE students SET is_active = 0 WHERE student_id = ?", {std::to_string(id)});
            m_db.execute("UPDATE users SET is_active = 0 WHERE student_id = ?", {std::to_string(id)});
            guard.commit();
            return changed > 0;
        }

    } // namespace people
} // namespace uarms
