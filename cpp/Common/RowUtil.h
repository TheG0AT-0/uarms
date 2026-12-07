// RowUtil.h - small helpers that read typed values out of a database Row.
#pragma once
#include <cstdlib>
#include <string>
#include "../Common/IDatabase.h"

namespace rowutil {

/** Text value of a column, or "" when the column is missing or NULL. */
inline std::string str(const Row& r, const std::string& col) {
    auto it = r.find(col);
    return it == r.end() ? std::string() : it->second;
}

/** Decimal value of a column (0 when missing). */
inline double num(const Row& r, const std::string& col) {
    std::string s = str(r, col);
    return s.empty() ? 0.0 : std::strtod(s.c_str(), nullptr);
}

/** Integer value of a column (0 when missing). */
inline long integer(const Row& r, const std::string& col) {
    std::string s = str(r, col);
    return s.empty() ? 0L : std::strtol(s.c_str(), nullptr, 10);
}

} // namespace rowutil
