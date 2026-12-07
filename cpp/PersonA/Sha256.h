#ifndef UARMS_PEOPLE_SHA256_H
#define UARMS_PEOPLE_SHA256_H

#include <string>

namespace uarms {
namespace people {

/**
 * @class Sha256
 * @brief Minimal SHA-256 (FIPS 180-4) used for salted password hashing.
 */
class Sha256 {
public:
    /**
     * @brief Hashes text with SHA-256.
     * @param data the bytes to hash
     * @return 64 lowercase hex characters
     */
    static std::string hashHex(const std::string& data);
};

} // namespace people
} // namespace uarms

#endif // UARMS_PEOPLE_SHA256_H
