// IDatabase.h - the only door from the Person C module to MySQL.
#pragma once
#include <map>
#include <string>
#include <vector>

/** One result row: column name -> text value. SQL NULL becomes an empty string. */
using Row = std::map<std::string, std::string>;

/**
 * Abstract database connection (an interface). The Person C services depend only on this class,
 * so the team's shared database class can be plugged in by writing one small adapter that
 * derives from IDatabase. Implementations MUST use prepared statements: every value goes in
 * `params` (bound to the ? marks), never concatenated into `sql`.
 */
class IDatabase {
public:
    virtual ~IDatabase() = default;

    /** Runs a SELECT and returns all rows. Throws DatabaseException on error. */
    virtual std::vector<Row> query(const std::string& sql, const std::vector<std::string>& params = {}) = 0;

    /** Runs INSERT/UPDATE/DELETE/CALL and returns the number of affected rows. Throws DatabaseException on error. */
    virtual unsigned long long execute(const std::string& sql, const std::vector<std::string>& params = {}) = 0;

    /** AUTO_INCREMENT id created by the most recent INSERT on this connection. */
    virtual unsigned long long lastInsertId() = 0;
};
