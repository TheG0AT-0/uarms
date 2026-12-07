#include "AdminStaffRepository.h"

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
                "admin_id, staff_number, first_name, middle_name, last_name, date_of_birth, gender, email, phone, address, "
                "nationality, emergency_contact_name, emergency_contact_phone, job_title, office, hire_date, is_active";

        } // namespace

        AdminStaffRepository::AdminStaffRepository(IDatabase &db) : m_db(db) {}

        AdminStaff AdminStaffRepository::fromRow(const Row &r)
        {
            AdminStaff a;
            a.setId(readInt(r, "admin_id"));
            a.setIdentifier(readText(r, "staff_number"));
            a.setFirstName(readText(r, "first_name"));
            a.setMiddleName(readText(r, "middle_name"));
            a.setLastName(readText(r, "last_name"));
            a.setDateOfBirth(readText(r, "date_of_birth"));
            a.setGender(readText(r, "gender"));
            a.setEmail(readText(r, "email"));
            a.setPhone(readText(r, "phone"));
            a.setAddress(readText(r, "address"));
            a.setNationality(readText(r, "nationality"));
            a.setEmergencyContactName(readText(r, "emergency_contact_name"));
            a.setEmergencyContactPhone(readText(r, "emergency_contact_phone"));
            a.setJobTitle(readText(r, "job_title"));
            a.setOffice(readText(r, "office"));
            a.setHireDate(readText(r, "hire_date"));
            a.setActive(readInt(r, "is_active", 1) != 0);
            return a;
        }

        int AdminStaffRepository::create(const AdminStaff &a)
        {
            m_db.execute(
                "INSERT INTO admin_staff (staff_number, first_name, middle_name, last_name, date_of_birth, gender, email, "
                "phone, address, nationality, emergency_contact_name, emergency_contact_phone, job_title, office, hire_date) "
                "VALUES (SUBSTRING(REPLACE(UUID(), '-', ''), 1, 20), ?, NULLIF(?, ''), ?, NULLIF(?, ''), NULLIF(?, ''), ?, "
                "NULLIF(?, ''), NULLIF(?, ''), NULLIF(?, ''), NULLIF(?, ''), NULLIF(?, ''), NULLIF(?, ''), "
                "NULLIF(?, ''), NULLIF(?, ''))",
                {a.getFirstName(),
                 optText(a.getMiddleName()),
                 a.getLastName(),
                 optText(a.getDateOfBirth()),
                 optText(a.getGender()),
                 a.getEmail(),
                 optText(a.getPhone()),
                 optText(a.getAddress()),
                 optText(a.getNationality()),
                 optText(a.getEmergencyContactName()),
                 optText(a.getEmergencyContactPhone()),
                 optText(a.getJobTitle()),
                 optText(a.getOffice()),
                 optText(a.getHireDate())});

            const int id = static_cast<int>(m_db.lastInsertId());
            m_db.execute("UPDATE admin_staff SET staff_number = CONCAT('A', LPAD(admin_id, 4, '0')) WHERE admin_id = ?",
                         {std::to_string(id)});
            return id;
        }

        std::optional<AdminStaff> AdminStaffRepository::findById(int id)
        {
            auto rows = m_db.query(std::string("SELECT ") + COLUMNS + " FROM admin_staff WHERE admin_id = ?",
                                   {std::to_string(id)});
            if (rows.empty())
            {
                return std::nullopt;
            }
            return fromRow(rows[0]);
        }

        std::vector<AdminStaff> AdminStaffRepository::search(const std::string &keyword, int page, int &total)
        {
            if (page < 1)
                page = 1;
            const bool filtered = !keyword.empty();
            const int idValue = looksLikeId(keyword) ? std::stoi(keyword) : 0;
            const std::string prefix = keyword + "%";
            const std::string where = filtered
                                          ? " WHERE is_active = 1 AND (admin_id = ? OR staff_number LIKE ? OR last_name LIKE ? OR first_name LIKE ?)"
                                          : " WHERE is_active = 1";

            std::vector<std::string> params;
            if (filtered)
            {
                params = {std::to_string(idValue), prefix, prefix, prefix};
            }

            auto countRows = m_db.query("SELECT COUNT(*) AS cnt FROM admin_staff" + where, params);
            total = countRows.empty() ? 0 : readInt(countRows[0], "cnt", 0);

            auto rows = m_db.query(
                std::string("SELECT ") + COLUMNS + " FROM admin_staff" + where +
                    " ORDER BY last_name, first_name, admin_id" +
                    paging::limitClause(static_cast<std::size_t>(page), PAGE_SIZE),
                params);

            std::vector<AdminStaff> people;
            people.reserve(rows.size());
            for (const auto &r : rows)
            {
                people.push_back(fromRow(r));
            }
            return people;
        }

        bool AdminStaffRepository::update(const AdminStaff &a)
        {
            m_db.execute(
                "UPDATE admin_staff SET first_name = ?, middle_name = NULLIF(?, ''), last_name = ?, "
                "date_of_birth = NULLIF(?, ''), gender = NULLIF(?, ''), email = ?, phone = NULLIF(?, ''), "
                "address = NULLIF(?, ''), nationality = NULLIF(?, ''), emergency_contact_name = NULLIF(?, ''), "
                "emergency_contact_phone = NULLIF(?, ''), job_title = NULLIF(?, ''), office = NULLIF(?, ''), "
                "hire_date = NULLIF(?, '') WHERE admin_id = ?",
                {a.getFirstName(),
                 optText(a.getMiddleName()),
                 a.getLastName(),
                 optText(a.getDateOfBirth()),
                 optText(a.getGender()),
                 a.getEmail(),
                 optText(a.getPhone()),
                 optText(a.getAddress()),
                 optText(a.getNationality()),
                 optText(a.getEmergencyContactName()),
                 optText(a.getEmergencyContactPhone()),
                 optText(a.getJobTitle()),
                 optText(a.getOffice()),
                 optText(a.getHireDate()),
                 std::to_string(a.getId())});

            auto rows = m_db.query("SELECT COUNT(*) AS cnt FROM admin_staff WHERE admin_id = ?",
                                   {std::to_string(a.getId())});
            return !rows.empty() && readInt(rows[0], "cnt", 0) > 0;
        }

        bool AdminStaffRepository::deactivate(int id)
        {
            TransactionManager tx(m_db);
            ScopedTransaction guard(tx);
            const unsigned long long changed = m_db.execute(
                "UPDATE admin_staff SET is_active = 0 WHERE admin_id = ?", {std::to_string(id)});
            m_db.execute("UPDATE users SET is_active = 0 WHERE admin_id = ?", {std::to_string(id)});
            guard.commit();
            return changed > 0;
        }

    } // namespace people
} // namespace uarms
