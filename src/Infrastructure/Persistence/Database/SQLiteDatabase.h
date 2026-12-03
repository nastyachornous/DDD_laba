
#pragma once

#include <sqlite3.h>
#include <string>
#include <stdexcept>

class SQLiteDatabase
{
private:
    sqlite3* db = nullptr;

public:
    explicit SQLiteDatabase(const std::string& databasePath);
    ~SQLiteDatabase();

    SQLiteDatabase(const SQLiteDatabase&) = delete;
    SQLiteDatabase& operator=(const SQLiteDatabase&) = delete;

    sqlite3* getConnection() const;

    void execute(const std::string& sql);
};
