#include "User.h"

#include <stdexcept>

namespace uarms {
namespace people {

User::User(int userId, const std::string& username, Role role, int personId)
    : m_userId(userId), m_username(username), m_role(role), m_personId(personId) {}

std::string User::getRoleName() const {
    return roleToString(m_role);
}

UserContext User::toUserContext() const {
    const long studentId = (m_role == Role::STUDENT) ? static_cast<long>(m_personId) : 0L;
    const long facultyId = (m_role == Role::FACULTY) ? static_cast<long>(m_personId) : 0L;
    return UserContext(static_cast<long>(m_userId), m_role, studentId, facultyId);
}

Role User::roleFromString(const std::string& text) {
    if (text == "ADMIN") return Role::ADMIN;
    if (text == "FACULTY") return Role::FACULTY;
    if (text == "STUDENT") return Role::STUDENT;
    throw std::invalid_argument("Unknown role: " + text);
}

std::string User::roleToString(Role role) {
    switch (role) {
        case Role::ADMIN:   return "ADMIN";
        case Role::FACULTY: return "FACULTY";
        default:            return "STUDENT";
    }
}

} // namespace people
} // namespace uarms
