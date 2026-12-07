#include "FacultyRepository.h"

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
                "faculty_id, staff_number, first_name, middle_name, last_name, date_of_birth, gender, email, phone, address, "
                "nationality, emergency_contact_name, emergency_contact_phone, department_id, academic_rank, "
                "highest_qualification, hire_date, is_active";

        } // namespace

        FacultyRepository::FacultyRepository(IDatabase &db) : m_db(db) {}

        Faculty FacultyRepository::fromRow(const Row &r)
        {
            Faculty f;
            f.setId(readInt(r, "faculty_id"));
            f.setIdentifier(readText(r, "staff_number"));
            f.setFirstName(readText(r, "first_name"));
            f.setMiddleName(readText(r, "middle_name"));
            f.setLastName(readText(r, "last_name"));
            f.setDateOfBirth(readText(r, "date_of_birth"));
            f.setGender(readText(r, "gender"));
            f.setEmail(readText(r, "email"));
            f.setPhone(readText(r, "phone"));
            f.setAddress(readText(r, "address"));
            f.setNationality(readText(r, "nationality"));
            f.setEmergencyContactName(readText(r, "emergency_contact_name"));
            f.setEmergencyContactPhone(readText(r, "emergency_contact_phone"));
            f.setDepartmentId(readInt(r, "department_id", 0));
            f.setAcademicRank(readText(r, "academic_rank"));
            f.setHighestQualification(readText(r, "highest_qualification"));
            f.setHireDate(readText(r, "hire_date"));
            f.setActive(readInt(r, "is_active", 1) != 0);
            return f;
        }

        int FacultyRepository::create(const Faculty &f)
        {
            m_db.execute(
                "INSERT INTO faculty (staff_number, first_name, middle_name, last_name, date_of_birth, gender, email, "
                "phone, address, nationality, emergency_contact_name, emergency_contact_phone, department_id, "
                "academic_rank, highest_qualification, hire_date) "
                "VALUES (SUBSTRING(REPLACE(UUID(), '-', ''), 1, 20), ?, NULLIF(?, ''), ?, NULLIF(?, ''), NULLIF(?, ''), ?, "
                "NULLIF(?, ''), NULLIF(?, ''), NULLIF(?, ''), NULLIF(?, ''), NULLIF(?, ''), NULLIF(?, ''), "
                "NULLIF(?, ''), NULLIF(?, ''), NULLIF(?, ''))",
                {f.getFirstName(),
                 optText(f.getMiddleName()),
                 f.getLastName(),
                 optText(f.getDateOfBirth()),
                 optText(f.getGender()),
                 f.getEmail(),
                 optText(f.getPhone()),
                 optText(f.getAddress()),
                 optText(f.getNationality()),
                 optText(f.getEmergencyContactName()),
                 optText(f.getEmergencyContactPhone()),
                 optId(f.getDepartmentId()),
                 optText(f.getAcademicRank()),
                 optText(f.getHighestQualification()),
                 optText(f.getHireDate())});

            const int id = static_cast<int>(m_db.lastInsertId());
            m_db.execute("UPDATE faculty SET staff_number = CONCAT('F', LPAD(faculty_id, 4, '0')) WHERE faculty_id = ?",
                         {std::to_string(id)});
            return id;
        }

        std::optional<Faculty> FacultyRepository::findById(int id)
        {
            auto rows = m_db.query(std::string("SELECT ") + COLUMNS + " FROM faculty WHERE faculty_id = ?",
                                   {std::to_string(id)});
            if (rows.empty())
            {
                return std::nullopt;
            }
            return fromRow(rows[0]);
        }

        std::vector<Faculty> FacultyRepository::search(const std::string &keyword, int page, int &total)
        {
            if (page < 1)
                page = 1;
            const bool filtered = !keyword.empty();
            const int idValue = looksLikeId(keyword) ? std::stoi(keyword) : 0;
            const std::string prefix = keyword + "%";
            const std::string where = filtered
                                          ? " WHERE is_active = 1 AND (faculty_id = ? OR department_id = ? OR staff_number LIKE ? OR last_name LIKE ? OR first_name LIKE ?)"
                                          : " WHERE is_active = 1";

            std::vector<std::string> params;
            if (filtered)
            {
                params = {std::to_string(idValue), std::to_string(idValue), prefix, prefix, prefix};
            }

            auto countRows = m_db.query("SELECT COUNT(*) AS cnt FROM faculty" + where, params);
            total = countRows.empty() ? 0 : readInt(countRows[0], "cnt", 0);

            auto rows = m_db.query(
                std::string("SELECT ") + COLUMNS + " FROM faculty" + where +
                    " ORDER BY last_name, first_name, faculty_id" +
                    paging::limitClause(static_cast<std::size_t>(page), PAGE_SIZE),
                params);

            std::vector<Faculty> people;
            people.reserve(rows.size());
            for (const auto &r : rows)
            {
                people.push_back(fromRow(r));
            }
            return people;
        }

        bool FacultyRepository::update(const Faculty &f)
        {
            m_db.execute(
                "UPDATE faculty SET first_name = ?, middle_name = NULLIF(?, ''), last_name = ?, "
                "date_of_birth = NULLIF(?, ''), gender = NULLIF(?, ''), email = ?, phone = NULLIF(?, ''), "
                "address = NULLIF(?, ''), nationality = NULLIF(?, ''), emergency_contact_name = NULLIF(?, ''), "
                "emergency_contact_phone = NULLIF(?, ''), department_id = NULLIF(?, ''), "
                "academic_rank = NULLIF(?, ''), highest_qualification = NULLIF(?, ''), hire_date = NULLIF(?, '') "
                "WHERE faculty_id = ?",
                {f.getFirstName(),
                 optText(f.getMiddleName()),
                 f.getLastName(),
                 optText(f.getDateOfBirth()),
                 optText(f.getGender()),
                 f.getEmail(),
                 optText(f.getPhone()),
                 optText(f.getAddress()),
                 optText(f.getNationality()),
                 optText(f.getEmergencyContactName()),
                 optText(f.getEmergencyContactPhone()),
                 optId(f.getDepartmentId()),
                 optText(f.getAcademicRank()),
                 optText(f.getHighestQualification()),
                 optText(f.getHireDate()),
                 std::to_string(f.getId())});

            auto rows = m_db.query("SELECT COUNT(*) AS cnt FROM faculty WHERE faculty_id = ?",
                                   {std::to_string(f.getId())});
            return !rows.empty() && readInt(rows[0], "cnt", 0) > 0;
        }

        bool FacultyRepository::deactivate(int id)
        {
            TransactionManager tx(m_db);
            ScopedTransaction guard(tx);
            const unsigned long long changed = m_db.execute(
                "UPDATE faculty SET is_active = 0 WHERE faculty_id = ?", {std::to_string(id)});
            m_db.execute("UPDATE users SET is_active = 0 WHERE faculty_id = ?", {std::to_string(id)});
            guard.commit();
            return changed > 0;
        }

    } // namespace people
} // namespace uarms
