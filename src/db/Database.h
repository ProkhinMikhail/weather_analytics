#pragma once

#include <memory>
#include <string>
#include <pqxx/pqxx>

namespace weather::db {

class Database {
public:
    explicit Database(const std::string& connectionString);

    bool isOpen() const;
    pqxx::connection& connection();
    void executeRaw(const std::string& sql);

private:
    std::unique_ptr<pqxx::connection> conn_;
};

}