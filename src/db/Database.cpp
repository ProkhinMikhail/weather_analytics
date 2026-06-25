#include "db/Database.h"

#include <stdexcept>

namespace weather::db {

Database::Database(const std::string& connectionString) {
    try {
        conn_ = std::make_unique<pqxx::connection>(connectionString);
    } catch (const std::exception& e) {
        throw std::runtime_error(
            std::string("Failed to connect to database: ") + e.what());
    }
}

bool Database::isOpen() const {
    return conn_ && conn_->is_open();
}

pqxx::connection& Database::connection() {
    if (!conn_) {
        throw std::runtime_error("Database connection is not initialized");
    }
    return *conn_;
}

void Database::executeRaw(const std::string& sql) {
    pqxx::work txn(*conn_);
    txn.exec(sql);
    txn.commit();
}

}