#include "PasswordHasher.h"

#include <cctype>
#include <random>

#include "Sha256.h"

namespace uarms {
namespace people {

namespace {

const char* PREFIX = "sha256$";

/** Random string drawn from the given alphabet. */
std::string randomText(const std::string& alphabet, size_t length) {
    static std::random_device source;
    std::uniform_int_distribution<size_t> pick(0, alphabet.size() - 1);
    std::string text;
    for (size_t i = 0; i < length; ++i) {
        text += alphabet[pick(source)];
    }
    return text;
}

/** Compares two strings without stopping at the first difference. */
bool sameText(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) {
        return false;
    }
    unsigned char diff = 0;
    for (size_t i = 0; i < a.size(); ++i) {
        diff |= static_cast<unsigned char>(a[i] ^ b[i]);
    }
    return diff == 0;
}

} // namespace

std::string PasswordHasher::hash(const std::string& password) {
    const std::string salt = randomText("0123456789abcdef", 16);
    return std::string(PREFIX) + salt + "$" + Sha256::hashHex(salt + password);
}

bool PasswordHasher::verify(const std::string& password, const std::string& stored) {
    const std::string prefix(PREFIX);
    if (stored.compare(0, prefix.size(), prefix) != 0) {
        return false;
    }
    const size_t saltEnd = stored.find('$', prefix.size());
    if (saltEnd == std::string::npos) {
        return false;
    }
    const std::string salt = stored.substr(prefix.size(), saltEnd - prefix.size());
    const std::string digest = stored.substr(saltEnd + 1);
    return sameText(Sha256::hashHex(salt + password), digest);
}

bool PasswordHasher::isAcceptable(const std::string& password, std::string& reason) {
    bool hasLetter = false;
    bool hasDigit = false;
    for (unsigned char c : password) {
        hasLetter = hasLetter || std::isalpha(c);
        hasDigit = hasDigit || std::isdigit(c);
    }
    if (password.size() < 8) {
        reason = "Password must be at least 8 characters.";
        return false;
    }
    if (!hasLetter || !hasDigit) {
        reason = "Password must contain at least one letter and one digit.";
        return false;
    }
    return true;
}

std::string PasswordHasher::generateTemporaryPassword() {
    // Letters and digits only (no look-alikes), plus a guaranteed letter and digit.
    return randomText("ABCDEFGHJKLMNPQRSTUVWXYZ", 4) + randomText("abcdefghijkmnpqrstuvwxyz", 4) +
           randomText("23456789", 2);
}

} // namespace people
} // namespace uarms
