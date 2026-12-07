#ifndef UARMS_PEOPLE_USER_H
#define UARMS_PEOPLE_USER_H

#include <string>
#include "../Common/cpp\Common\UserContext.h"

namespace uarms
{
    namespace people
    {

        using Role = ::Role;

        /**
         * @class User
         * @brief A logged-in account: who they are and which person record it belongs to.
         *
         * Holds no password. getPersonId() is the student_id, faculty_id or admin_id
         * depending on the role, which is what modules B and C receive.
         */
        class User
        {
        public:
            User(int userId, const std::string &username, Role role, int personId);

            int getUserId() const { return m_userId; }
            const std::string &getUsername() const { return m_username; }
            Role getRole() const { return m_role; }
            int getPersonId() const { return m_personId; }

            std::string getRoleName() const;

            /** Converts this logged-in user into Person C's shared UserContext. */
            UserContext toUserContext() const;

            static Role roleFromString(const std::string &text);
            static std::string roleToString(Role role);

        private:
            int m_userId;
            std::string m_username;
            Role m_role;
            int m_personId;
        };

    } // namespace people
} // namespace uarms

#endif // UARMS_PEOPLE_USER_H
