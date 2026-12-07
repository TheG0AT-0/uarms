// Paging.h - shared paging rule: 20 rows per page (team rule for large data).
#pragma once
#include <cstddef>
#include <string>

namespace paging {

/** Rows shown per page. */
constexpr std::size_t kPageSize = 20;

/**
 * " LIMIT n OFFSET m" for a 1-based page number. Built from numbers only (never user text),
 * so it cannot be used for SQL injection. Page 0 is treated as page 1.
 */
inline std::string limitClause(std::size_t page, std::size_t pageSize = kPageSize) {
    if (page == 0) page = 1;
    return " LIMIT " + std::to_string(pageSize) + " OFFSET " + std::to_string((page - 1) * pageSize);
}

} // namespace paging
