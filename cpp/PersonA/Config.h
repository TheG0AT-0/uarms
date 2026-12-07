#ifndef UARMS_COMMON_CONFIG_H
#define UARMS_COMMON_CONFIG_H

/**
 * @file Config.h
 * @brief Project-wide constants agreed in the contract (page size, lockout rule).
 */
namespace uarms {

/** Number of rows shown per page on every list or search screen. */
constexpr int PAGE_SIZE = 20;

/** Failed logins allowed before an account is locked. */
constexpr int MAX_FAILED_LOGINS = 5;

/** Minutes an account stays locked after too many failed logins. */
constexpr int LOCK_MINUTES = 15;

} // namespace uarms

#endif // UARMS_COMMON_CONFIG_H
