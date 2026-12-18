
#pragma once

#include <sqlite3.h>

class Database {
public:
    explicit Database(const char* filename);
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    sqlite3* handle() const noexcept;

private:
    sqlite3* db_{};

    void execute(const char* sql);
    void initialize();
};
