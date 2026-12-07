#ifndef UARMS_PEOPLE_AUDITLOGGER_H
#define UARMS_PEOPLE_AUDITLOGGER_H

#include <string>
#include <vector>

#include "../Common/IDatabase.h"

namespace uarms {
namespace people {

/**
 * @class AuditLogger
 * @brief Writes who did what, and when, to the audit_log table.
 *
 * Actions used: LOGIN_SUCCESS, LOGIN_FAILED, ACCOUNT_LOCKED, CREATE, UPDATE, DELETE.
 * entity_type is one of: student, faculty, admin_staff, user.
 * A logging failure never stops the real operation.
 */
class AuditLogger {
public:
    explicit AuditLogger(IDatabase& db);

    void log(int userId, const std::string& action, const std::string& entityType = "",
             int entityId = 0, const std::string& details = "");

    std::vector<std::string> readPage(int page, int& total);

private:
    IDatabase& m_db;
};

} // namespace people
} // namespace uarms

#endif // UARMS_PEOPLE_AUDITLOGGER_H
