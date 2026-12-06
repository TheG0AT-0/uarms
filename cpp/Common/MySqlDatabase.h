// MySqlDatabase.h - THE shared database class for the whole UARMS team.
// Implements IDatabase on top of MySQL Connector/NET (MySql.Data) for C++/CLI Windows Forms projects.
#pragma once
#include <string>
#include <vector>
#include "IDatabase.h"

/**
 * One connection to uarms_db shared by every module (login, academics, results & fees).
 *  - Values are ALWAYS sent as prepared-statement parameters (each ? in the SQL becomes a bound
 *    parameter), so user input can never change the SQL (no SQL injection).
 *  - Connect with the limited app login (uarms_app), never root.
 *  - Errors are thrown as DatabaseException with the MySQL message.
 * Create ONE object when the app starts (after login) and pass it by reference to services.
 */
class MySqlDatabase : public IDatabase {
public:
    /** Connects immediately. Throws DatabaseException if the server cannot be reached or the login is wrong. */
    MySqlDatabase(const std::string& host, unsigned port, const std::string& database,
                  const std::string& user, const std::string& password);

    /**
     * Reads connection settings from a text file of key=value lines (host, port, database, user, password)
     * and connects. Keeps the password out of source code and GitHub. See uarms_db.config.example.
     */
    static MySqlDatabase fromConfigFile(const std::string& path);

    MySqlDatabase(MySqlDatabase&& other) noexcept;
    MySqlDatabase(const MySqlDatabase&) = delete;
    MySqlDatabase& operator=(const MySqlDatabase&) = delete;
    ~MySqlDatabase() override;

    /** Runs a SELECT. Example: db.query("SELECT * FROM students WHERE student_id = ?", {"5"}). */
    std::vector<Row> query(const std::string& sql, const std::vector<std::string>& params = {}) override;
    /** Runs INSERT/UPDATE/DELETE/CALL; returns the number of rows matched. */
    unsigned long long execute(const std::string& sql, const std::vector<std::string>& params = {}) override;
    /** AUTO_INCREMENT id of the last INSERT on this connection. */
    unsigned long long lastInsertId() override;

private:
    struct Impl;      // holds the managed MySqlConnection (hidden so headers stay plain C++)
    Impl* impl_;
};
