// MariaDbDatabase.h - TEST-ONLY IDatabase implementation using the MariaDB/MySQL C client
// with real prepared statements. The real project uses the team's shared database class instead.
#pragma once
#include <mysql.h>
#include <cstring>
#include <memory>
#include "../../cpp/Common/IDatabase.h"
#include "../../cpp/Common/UarmsException.h"

class MariaDbDatabase : public IDatabase {
public:
    MariaDbDatabase(const char* socket, const char* user, const char* db, const char* pass = "") {
        conn_ = mysql_init(nullptr);
        if (!mysql_real_connect(conn_, nullptr, user, pass, db, 0, socket, CLIENT_MULTI_STATEMENTS))
            throw DatabaseException(std::string("connect failed: ") + mysql_error(conn_));
        mysql_set_character_set(conn_, "utf8mb4");
    }
    ~MariaDbDatabase() override { mysql_close(conn_); }

    std::vector<Row> query(const std::string& sql, const std::vector<std::string>& params = {}) override {
        Stmt s(conn_, sql, params);
        std::vector<Row> rows;
        MYSQL_RES* meta = mysql_stmt_result_metadata(s.stmt);
        if (!meta) return rows;
        unsigned n = mysql_num_fields(meta);
        MYSQL_FIELD* f = mysql_fetch_fields(meta);
        std::vector<std::vector<char>> bufs(n, std::vector<char>(4096));
        std::vector<unsigned long> len(n);
        std::vector<my_bool> isnull(n);
        std::vector<MYSQL_BIND> out(n);
        std::memset(out.data(), 0, n * sizeof(MYSQL_BIND));
        for (unsigned i = 0; i < n; ++i) {
            out[i].buffer_type = MYSQL_TYPE_STRING; out[i].buffer = bufs[i].data();
            out[i].buffer_length = bufs[i].size(); out[i].length = &len[i]; out[i].is_null = &isnull[i];
        }
        mysql_stmt_bind_result(s.stmt, out.data());
        mysql_stmt_store_result(s.stmt);
        while (true) {
            int rc = mysql_stmt_fetch(s.stmt);
            if (rc == MYSQL_NO_DATA) break;
            if (rc == 1) throw DatabaseException(mysql_stmt_error(s.stmt));
            Row r;
            for (unsigned i = 0; i < n; ++i) r[f[i].name] = isnull[i] ? "" : std::string(bufs[i].data(), len[i]);
            rows.push_back(std::move(r));
        }
        mysql_free_result(meta);
        return rows;
    }

    unsigned long long execute(const std::string& sql, const std::vector<std::string>& params = {}) override {
        Stmt s(conn_, sql, params);
        unsigned long long affected = mysql_stmt_affected_rows(s.stmt);
        lastId_ = mysql_stmt_insert_id(s.stmt);
        while (mysql_stmt_next_result(s.stmt) == 0) {}   // drain extra results of CALL
        return affected;
    }
    unsigned long long lastInsertId() override { return lastId_; }

private:
    /** Prepares, binds all params as strings, executes. Throws DatabaseException on any error. */
    struct Stmt {
        MYSQL_STMT* stmt;
        std::vector<std::string> keep;
        Stmt(MYSQL* c, const std::string& sql, const std::vector<std::string>& params) : keep(params) {
            stmt = mysql_stmt_init(c);
            if (mysql_stmt_prepare(stmt, sql.c_str(), sql.size())) fail();
            std::vector<MYSQL_BIND> b(params.size());
            std::vector<unsigned long> lens(params.size());
            std::memset(b.data(), 0, b.size() * sizeof(MYSQL_BIND));
            for (size_t i = 0; i < params.size(); ++i) {
                lens[i] = keep[i].size();
                b[i].buffer_type = MYSQL_TYPE_STRING; b[i].buffer = (void*)keep[i].data();
                b[i].buffer_length = lens[i]; b[i].length = &lens[i];
            }
            if (!params.empty() && mysql_stmt_bind_param(stmt, b.data())) fail();
            if (mysql_stmt_execute(stmt)) fail();
        }
        ~Stmt() { mysql_stmt_close(stmt); }
        void fail() { std::string m = mysql_stmt_error(stmt); mysql_stmt_close(stmt); stmt = nullptr; throw DatabaseException(m); }
    };
    MYSQL* conn_;
    unsigned long long lastId_ = 0;
};
