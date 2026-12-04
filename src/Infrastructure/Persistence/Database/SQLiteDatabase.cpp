
#include "SQLiteDatabase.h"

SQLiteDatabase::SQLiteDatabase(const std::string& databasePath)
{
    int result = sqlite3_open(databasePath.c_str(), &db);

    if (result != SQLITE_OK)
    {
        std::string error = db
            ? sqlite3_errmsg(db)
            : "Cannot open database";

        if (db)
        {
            sqlite3_close(db);
            db = nullptr;
        }

        throw std::runtime_error(error);
    }

    execute("PRAGMA foreign_keys = ON;");
}

SQLiteDatabase::~SQLiteDatabase()
{
    if (db)
    {
        sqlite3_close(db);
    }
}

sqlite3* SQLiteDatabase::getConnection() const
{
    return db;
}

void SQLiteDatabase::execute(const std::string& sql)
{
    char* errorMessage = nullptr;

    int result = sqlite3_exec(
        db,
        sql.c_str(),
        nullptr,
        nullptr,
        &errorMessage
    );

    if (result != SQLITE_OK)
    {
        std::string error = errorMessage
            ? errorMessage
            : "SQLite execution error";

        sqlite3_free(errorMessage);

        throw std::runtime_error(error);
    }
}
