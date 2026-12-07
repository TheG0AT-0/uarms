#include "cpp\Common\UserContext.h"
#include "../Common/UarmsException.h"

UserContext::UserContext(long userId, Role role, long studentId, long facultyId)
    : userId_(userId), role_(role), studentId_(studentId), facultyId_(facultyId) {}

long UserContext::userId() const { return userId_; }
Role UserContext::role() const { return role_; }
long UserContext::studentId() const { return studentId_; }
long UserContext::facultyId() const { return facultyId_; }
std::string UserContext::roleName() const
{
    switch (role_)
    {
    case Role::ADMIN:
        return "ADMIN";
    case Role::FACULTY:
        return "FACULTY";
    default:
        return "STUDENT";
    }
}
bool UserContext::isAdmin() const { return role_ == Role::ADMIN; }
bool UserContext::isFaculty() const { return role_ == Role::FACULTY; }
bool UserContext::isStudent() const { return role_ == Role::STUDENT; }

void UserContext::requireAdmin(const std::string &action) const
{
    if (!isAdmin())
        throw AuthorizationException("Only an administrator may " + action);
}

void UserContext::requireStaff(const std::string &action) const
{
    if (isStudent())
        throw AuthorizationException("Students may not " + action);
}

Role UserContext::parseRole(const std::string &text)
{
    if (text == "ADMIN")
        return Role::ADMIN;
    if (text == "FACULTY")
        return Role::FACULTY;
    if (text == "STUDENT")
        return Role::STUDENT;
    throw ValidationException("Unknown role: " + text);
}
