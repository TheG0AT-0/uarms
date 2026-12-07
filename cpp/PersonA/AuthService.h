#ifndef UARMS_PEOPLE_AUTHSERVICE_H
#define UARMS_PEOPLE_AUTHSERVICE_H

#include <optional>
#include <string>

#include "../Common/IDatabase.h"
#include "../Common/cpp\Common\UserContext.h"
#include "AuditLogger.h"
#include "User.h"

namespace uarms
{
    namespace people
    {

        /**
         * @class AuthService
         * @brief Login, lockout, password changes and account creation over IDatabase.
         *
         * Passwords are never stored or logged in plain text. After MAX_FAILED_LOGINS
         * wrong passwords the account is locked for LOCK_MINUTES.
         */
        class AuthService
        {
        public:
            AuthService(IDatabase &db, AuditLogger &audit);

            /**
             * @brief Tries to log in.
             * @return the User on success, or std::nullopt on failure (with reason in message)
             */
            std::optional<User> login(const std::string &username, const std::string &password, std::string &message);

            /**
             * @brief Convenience wrapper that returns Person C's UserContext directly on login.
             */
            std::optional<UserContext> loginContext(const std::string &username, const std::string &password,
                                                    std::string &message);

            bool changePassword(int userId, const std::string &oldPassword, const std::string &newPassword,
                                std::string &message);

            int createAccount(Role role, int personId, const std::string &username, const std::string &plainPassword);

            bool resetPassword(Role role, int personId, const std::string &newPassword);

            std::string findUsername(Role role, int personId);

        private:
            IDatabase &m_db;
            AuditLogger &m_audit;
        };

    } // namespace people
} // namespace uarms

#endif // UARMS_PEOPLE_AUTHSERVICE_H
