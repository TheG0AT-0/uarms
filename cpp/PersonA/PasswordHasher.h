#ifndef UARMS_PEOPLE_PASSWORDHASHER_H
#define UARMS_PEOPLE_PASSWORDHASHER_H

#include <string>

namespace uarms {
namespace people {

/**
 * @class PasswordHasher
 * @brief Creates and checks salted password hashes.
 *
 * Stored format (contract): sha256$<saltHex>$<digestHex>, where
 * digestHex = SHA-256(saltHex + password) in lowercase hex.
 */
class PasswordHasher {
public:
    /**
     * @brief Hashes a password with a fresh random salt.
     * @param password the plain-text password
     * @return the string to store in users.password_hash
     */
    static std::string hash(const std::string& password);

    /**
     * @brief Checks a password against a stored hash.
     * @param password the plain-text password typed by the user
     * @param stored   value of users.password_hash
     * @return true when they match; false for a wrong password or a malformed hash
     */
    static bool verify(const std::string& password, const std::string& stored);

    /**
     * @brief Checks that a new password is acceptable.
     * @param password the candidate password
     * @param reason   filled with the reason when it is rejected
     * @return true if it has 8+ characters with at least one letter and one digit
     */
    static bool isAcceptable(const std::string& password, std::string& reason);

    /**
     * @brief Makes a random temporary password for new accounts.
     * @return 10 characters that always satisfy isAcceptable()
     */
    static std::string generateTemporaryPassword();
};

} // namespace people
} // namespace uarms

#endif // UARMS_PEOPLE_PASSWORDHASHER_H
