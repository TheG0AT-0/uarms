// MySqlDatabase.cpp - compile as C++/CLI (/clr) with a reference to MySql.Data.dll.
#include "MySqlDatabase.h"
#include <fstream>
#include <map>
#include <msclr/gcroot.h>
#include "UarmsException.h"

using namespace System;
using namespace System::Globalization;
using namespace System::Text;
using namespace MySql::Data::MySqlClient;

// ---- helpers: std::string (UTF-8) <-> System::String ----
static String^ toManaged(const std::string& s) {
    return gcnew String(const_cast<char*>(s.c_str()), 0, static_cast<int>(s.size()), Encoding::UTF8);
}
static std::string toNative(String^ s) {
    array<Byte>^ bytes = Encoding::UTF8->GetBytes(s);
    std::string out(bytes->Length, '\0');
    for (int i = 0; i < bytes->Length; ++i) out[i] = static_cast<char>(bytes[i]);
    return out;
}

/** Replaces each ? (outside quotes) with @p0, @p1... because Connector/NET binds named parameters. */
static std::string numberPlaceholders(const std::string& sql) {
    std::string out;
    int n = 0;
    char quote = 0;
    for (char c : sql) {
        if (quote) { out += c; if (c == quote) quote = 0; }
        else if (c == '\'' || c == '"' || c == '`') { quote = c; out += c; }
        else if (c == '?') out += "@p" + std::to_string(n++);
        else out += c;
    }
    return out;
}

struct MySqlDatabase::Impl {
    msclr::gcroot<MySqlConnection^> conn;
    unsigned long long lastId = 0;

    /** Builds a command with all values bound as parameters. */
    MySqlCommand^ command(const std::string& sql, const std::vector<std::string>& params) {
        MySqlCommand^ cmd = gcnew MySqlCommand(toManaged(numberPlaceholders(sql)), conn);
        for (size_t i = 0; i < params.size(); ++i)
            cmd->Parameters->AddWithValue("@p" + i.ToString(), toManaged(params[i]));
        return cmd;
    }
};

MySqlDatabase::MySqlDatabase(const std::string& host, unsigned port, const std::string& database,
                             const std::string& user, const std::string& password)
    : impl_(new Impl) {
    try {
        String^ cs = "Server=" + toManaged(host) + ";Port=" + port.ToString() +
                     ";Database=" + toManaged(database) + ";Uid=" + toManaged(user) +
                     ";Pwd=" + toManaged(password) + ";CharSet=utf8mb4;";
        impl_->conn = gcnew MySqlConnection(cs);
        impl_->conn->Open();
    } catch (Exception^ e) {
        delete impl_; impl_ = nullptr;
        throw DatabaseException("Cannot connect to the database: " + toNative(e->Message));
    }
}

MySqlDatabase MySqlDatabase::fromConfigFile(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw DatabaseException("Cannot open config file: " + path);
    std::map<std::string, std::string> kv;
    std::string line;
    while (std::getline(in, line)) {
        size_t eq = line.find('=');
        if (eq == std::string::npos || line[0] == '#') continue;
        std::string v = line.substr(eq + 1);
        while (!v.empty() && (v.back() == '\r' || v.back() == ' ')) v.pop_back();
        kv[line.substr(0, eq)] = v;
    }
    unsigned port = kv.count("port") ? static_cast<unsigned>(std::stoul(kv["port"])) : 3306u;
    return MySqlDatabase(kv.count("host") ? kv["host"] : "localhost", port,
                         kv.count("database") ? kv["database"] : "uarms_db", kv["user"], kv["password"]);
}

MySqlDatabase::MySqlDatabase(MySqlDatabase&& other) noexcept : impl_(other.impl_) { other.impl_ = nullptr; }

MySqlDatabase::~MySqlDatabase() {
    if (impl_) {
        try { impl_->conn->Close(); } catch (...) {}
        delete impl_;
    }
}

std::vector<Row> MySqlDatabase::query(const std::string& sql, const std::vector<std::string>& params) {
    std::vector<Row> rows;
    try {
        MySqlCommand^ cmd = impl_->command(sql, params);
        MySqlDataReader^ reader = cmd->ExecuteReader();
        try {
            while (reader->Read()) {
                Row row;
                for (int i = 0; i < reader->FieldCount; ++i) {
                    std::string value;
                    if (!reader->IsDBNull(i)) {
                        Object^ o = reader->GetValue(i);
                        if (o->GetType() == DateTime::typeid)
                            value = toNative(safe_cast<DateTime>(o).ToString("yyyy-MM-dd HH:mm:ss", CultureInfo::InvariantCulture));
                        else
                            value = toNative(Convert::ToString(o, CultureInfo::InvariantCulture));
                    }
                    row[toNative(reader->GetName(i))] = value;
                }
                rows.push_back(std::move(row));
            }
        } finally {
            reader->Close();
        }
    } catch (Exception^ e) {
        throw DatabaseException(toNative(e->Message));
    }
    return rows;
}

unsigned long long MySqlDatabase::execute(const std::string& sql, const std::vector<std::string>& params) {
    try {
        MySqlCommand^ cmd = impl_->command(sql, params);
        int affected = cmd->ExecuteNonQuery();
        impl_->lastId = static_cast<unsigned long long>(cmd->LastInsertedId);
        return affected < 0 ? 0ULL : static_cast<unsigned long long>(affected);
    } catch (Exception^ e) {
        throw DatabaseException(toNative(e->Message));
    }
}

unsigned long long MySqlDatabase::lastInsertId() { return impl_->lastId; }
