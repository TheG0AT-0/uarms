#include "AuthService.h"

#include "Config.h"
#include "PasswordHasher.h"
#include "SqlHelpers.h"

namespace uarms {
namespace people {

namespace {

const char* personColumn(Role role) {
    switch (role) {
        case Role::ADMIN:   return "admin_id";
        case Role::FACULTY: return "faculty_id";
        default:            return "student_id";
    }
}

} // namespace

AuthService::AuthService(IDatabase& db, AuditLogger& audit) : m_db(db), m_audit(audit) {}

std::optional<User> AuthService::login(const std::string& username, const std::string& password,
                                       std::string& message) {
    auto rows = m_db.query(
        "SELECT user_id, password_hash, role, COALESCE(student_id, faculty_id, admin_id, 0) AS person_id, "
        "is_active, failed_attempts, (locked_until IS NOT NULL AND locked_until > NOW()) AS is_locked "
        "FROM users WHERE username = ?",
        {username});

    if (rows.empty()) {
        m_audit.log(0, "LOGIN_FAILED", "", 0, "unknown username: " + username);
        message = "Invalid username or password.";
        return std::nullopt;
    }

    const Row& r = rows[0];
    const int userId = readInt(r, "user_id");
    const std::string storedHash = readText(r, "password_hash");
    const std::string roleText = readText(r, "role");
    const int personId = readInt(r, "person_id");
    const bool isActive = readInt(r, "is_active") != 0;
    const int failedAttempts = readInt(r, "failed_attempts");
    const bool isLocked = readInt(r, "is_locked") != 0;

    if (!isActive) {
        m_audit.log(userId, "LOGIN_FAILED", "user", userId, "account disabled");
        message = "This account is disabled. Contact the administrator.";
        return std::nullopt;
    }
    if (isLocked) {
        m_audit.log(userId, "LOGIN_FAILED", "user", userId, "account locked");
        message = "This account is temporarily locked after too many failed attempts. Try again later.";
        return std::nullopt;
    }

    if (!PasswordHasher::verify(password, storedHash)) {
        const int attempts = failedAttempts + 1;
        if (attempts >= MAX_FAILED_LOGINS) {
            m_db.execute(
                "UPDATE users SET failed_attempts = 0, "
                "locked_until = DATE_ADD(NOW(), INTERVAL CAST(? AS SIGNED) MINUTE) WHERE user_id = ?",
                {std::to_string(LOCK_MINUTES), std::to_string(userId)});
            m_audit.log(userId, "ACCOUNT_LOCKED", "user", userId,
                        "locked for " + std::to_string(LOCK_MINUTES) + " minutes");
            message = "Too many failed attempts. The account is locked for " +
                      std::to_string(LOCK_MINUTES) + " minutes.";
        } else {
            m_db.execute("UPDATE users SET failed_attempts = ? WHERE user_id = ?",
                         {std::to_string(attempts), std::to_string(userId)});
            m_audit.log(userId, "LOGIN_FAILED", "user", userId, "wrong password");
            message = "Invalid username or password.";
        }
        return std::nullopt;
    }

    m_db.execute("UPDATE users SET failed_attempts = 0, locked_until = NULL, last_login = NOW() WHERE user_id = ?",
                 {std::to_string(userId)});
    m_audit.log(userId, "LOGIN_SUCCESS", "user", userId);
    return User(userId, username, User::roleFromString(roleText), personId);
}

std::optional<UserContext> AuthService::loginContext(const std::string& username, const std::string& password,
                                                   std::string& message) {
    auto user = login(username, password, message);
    if (!user.has_value()) {
        return std::nullopt;
    }
    return user->toUserContext();
}

bool AuthService::changePassword(int userId, const std::string& oldPassword, const std::string& newPassword,
                                 std::string& message) {
    auto rows = m_db.query("SELECT password_hash FROM users WHERE user_id = ?", {std::to_string(userId)});
    if (rows.empty() || !PasswordHasher::verify(oldPassword, readText(rows[0], "password_hash"))) {
        message = "The current password is incorrect.";
        return false;
    }
    if (!PasswordHasher::isAcceptable(newPassword, message)) {
        return false;
    }
    m_db.execute("UPDATE users SET password_hash = ? WHERE user_id = ?",
                 {PasswordHasher::hash(newPassword), std::to_string(userId)});
    m_audit.log(userId, "UPDATE", "user", userId, "password changed");
    return true;
}

int AuthService::createAccount(Role role, int personId, const std::string& username,
                               const std::string& plainPassword) {
    m_db.execute(
        std::string("INSERT INTO users (username, password_hash, role, ") + personColumn(role) +
        ") VALUES (?, ?, ?, ?)",
        {username, PasswordHasher::hash(plainPassword), User::roleToString(role), std::to_string(personId)});
    return static_cast<int>(m_db.lastInsertId());
}

bool AuthService::resetPassword(Role role, int personId, const std::string& newPassword) {
    const unsigned long long changed = m_db.execute(
        std::string("UPDATE users SET password_hash = ?, failed_attempts = 0, locked_until = NULL WHERE ") +
        personColumn(role) + " = ? AND is_active = 1",
        {PasswordHasher::hash(newPassword), std::to_string(personId)});
    return changed > 0;
}

std::string AuthService::findUsername(Role role, int personId) {
    auto rows = m_db.query(
        std::string("SELECT username FROM users WHERE ") + personColumn(role) + " = ?",
        {std::to_string(personId)});
    return rows.empty() ? std::string() : readText(rows[0], "username");
}

} // namespace people
} // namespace uarms
