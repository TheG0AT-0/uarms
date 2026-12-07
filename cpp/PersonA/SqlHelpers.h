#ifndef UARMS_PEOPLE_SQLHELPERS_H
#define UARMS_PEOPLE_SQLHELPERS_H

#include <cctype>
#include <string>

#include "../Common/IDatabase.h"
#include "../Common/UarmsException.h"

namespace uarms {
namespace people {

/**
 * @brief Small helpers shared by Person A repositories and services.
 */

/** Reads a text column from a Row; missing or SQL NULL becomes "". */
inline std::string readText(const Row& row, const std::string& column) {
    auto it = row.find(column);
    return it == row.end() ? std::string() : it->second;
}

/** Reads an integer column from a Row; empty or missing returns fallback. */
inline int readInt(const Row& row, const std::string& column, int fallback = 0) {
    auto it = row.find(column);
    if (it == row.end() || it->second.empty()) {
        return fallback;
    }
    return std::stoi(it->second);
}

/** Returns value for SQL NULLIF(?, ''). */
inline std::string optText(const std::string& value) {
    return value;
}

/** Returns "" when id <= 0 (for SQL NULLIF(?, '')), otherwise decimal text. */
inline std::string optId(int id) {
    return id <= 0 ? std::string() : std::to_string(id);
}

/** @return true if text is 1-9 digits only (so it can be used as an id). */
inline bool looksLikeId(const std::string& text) {
    if (text.empty() || text.size() > 9) {
        return false;
    }
    for (unsigned char c : text) {
        if (!std::isdigit(c)) {
            return false;
        }
    }
    return true;
}

/** @return true if a DatabaseException message indicates a MySQL duplicate key (1062). */
inline bool isDuplicateKeyError(const DatabaseException& e) {
    const std::string msg = e.what();
    return msg.find("Duplicate entry") != std::string::npos || msg.find("1062") != std::string::npos;
}

} // namespace people
} // namespace uarms

#endif // UARMS_PEOPLE_SQLHELPERS_H
