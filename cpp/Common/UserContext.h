// cpp\Common\UserContext.h - who is logged in and what they may do.
#pragma once
#include <string>

/** The three roles agreed by the team (match users.role in the database). */
enum class Role
{
    ADMIN,
    FACULTY,
    STUDENT
};

/**
 * Identity of the logged-in user, created once by the login module (Person A) and passed into
 * every Person C service. Services use it for role checks, so a student can never reach another
 * student's grades even if a form is mis-wired.
 */
class UserContext
{
public:
    /** Builds a context. Use 0 for the profile ids that do not apply to the role. */
    UserContext(long userId, Role role, long studentId = 0, long facultyId = 0);

    long userId() const;    ///< users.user_id
    Role role() const;      ///< ADMIN, FACULTY or STUDENT
    long studentId() const; ///< students.student_id when role is STUDENT, else 0
    long facultyId() const; ///< faculty.faculty_id when role is FACULTY, else 0

    /** Role as text: "ADMIN", "FACULTY" or "STUDENT". */
    std::string roleName() const;

    bool isAdmin() const;   ///< true for ADMIN
    bool isFaculty() const; ///< true for FACULTY
    bool isStudent() const; ///< true for STUDENT

    /** Throws AuthorizationException unless the user is an ADMIN. */
    void requireAdmin(const std::string &action) const;
    /** Throws AuthorizationException if the user is a STUDENT (faculty and admin pass). */
    void requireStaff(const std::string &action) const;
    /** Converts "ADMIN"/"FACULTY"/"STUDENT" (users.role text) into a Role. Throws ValidationException otherwise. */
    static Role parseRole(const std::string &text);

private:
    long userId_;
    Role role_;
    long studentId_;
    long facultyId_;
};
