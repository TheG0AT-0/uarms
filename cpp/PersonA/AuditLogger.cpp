#include "AuditLogger.h"

#include <iostream>

#include "../Common/UarmsException.h"
#include "../Common/Paging.h"
#include "Config.h"
#include "SqlHelpers.h"

namespace uarms
{
    namespace people
    {

        AuditLogger::AuditLogger(IDatabase &db) : m_db(db) {}

        void AuditLogger::log(int userId, const std::string &action, const std::string &entityType,
                              int entityId, const std::string &details)
        {
            try
            {
                m_db.execute(
                    "INSERT INTO audit_log (user_id, action, entity_type, entity_id, details) "
                    "VALUES (NULLIF(?, ''), ?, NULLIF(?, ''), NULLIF(?, ''), ?)",
                    {optId(userId), action, entityType, optId(entityId), details.substr(0, 500)});
            }
            catch (const DatabaseException &e)
            {
                std::cerr << "[audit log failed: " << e.what() << "]\n";
            }
        }

        std::vector<std::string> AuditLogger::readPage(int page, int &total)
        {
            if (page < 1)
                page = 1;
            std::vector<std::string> lines;

            auto countRows = m_db.query("SELECT COUNT(*) AS cnt FROM audit_log");
            total = countRows.empty() ? 0 : readInt(countRows[0], "cnt", 0);

            auto rows = m_db.query(
                "SELECT a.audit_id, a.created_at, COALESCE(u.username, '-') AS username, a.action, "
                "COALESCE(a.entity_type, '') AS entity_type, COALESCE(a.entity_id, 0) AS entity_id, "
                "COALESCE(a.details, '') AS details "
                "FROM audit_log a LEFT JOIN users u ON u.user_id = a.user_id "
                "ORDER BY a.audit_id DESC" +
                paging::limitClause(static_cast<std::size_t>(page), PAGE_SIZE));

            for (const auto &r : rows)
            {
                std::string line = readText(r, "created_at") + "  " + readText(r, "username") + "  " +
                                   readText(r, "action");
                const std::string entity = readText(r, "entity_type");
                if (!entity.empty())
                {
                    line += "  " + entity + "#" + std::to_string(readInt(r, "entity_id", 0));
                }
                const std::string details = readText(r, "details");
                if (!details.empty())
                {
                    line += "  - " + details;
                }
                lines.push_back(std::move(line));
            }
            return lines;
        }

    } // namespace people
} // namespace uarms
