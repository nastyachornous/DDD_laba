#include "OutgoingMessageRepository.h"

#include <sqlite3.h>
#include <stdexcept>

namespace Reservation
{
    OutgoingMessageRepository::OutgoingMessageRepository(
        const std::string& databasePath)
        : databasePath(databasePath)
    {
    }

    void OutgoingMessageRepository::initialize()
    {
        sqlite3* db = nullptr;

        int result = sqlite3_open(databasePath.c_str(), &db);

        if (result != SQLITE_OK)
        {
            std::string error = sqlite3_errmsg(db);
            sqlite3_close(db);
            throw std::runtime_error(error);
        }

        const char* sql =
            "CREATE TABLE IF NOT EXISTS outgoing_messages ("
            "message_id TEXT PRIMARY KEY,"
            "message_json TEXT NOT NULL"
            ");";

        char* errorMessage = nullptr;

        result = sqlite3_exec(
            db,
            sql,
            nullptr,
            nullptr,
            &errorMessage
        );

        if (result != SQLITE_OK)
        {
            std::string error = errorMessage;
            sqlite3_free(errorMessage);
            sqlite3_close(db);
            throw std::runtime_error(error);
        }

        sqlite3_close(db);
    }

    void OutgoingMessageRepository::save(
        const std::string& messageId,
        const std::string& messageJson)
    {
        sqlite3* db = nullptr;

        if (sqlite3_open(databasePath.c_str(), &db) != SQLITE_OK)
        {
            std::string error = sqlite3_errmsg(db);
            sqlite3_close(db);
            throw std::runtime_error(error);
        }

        const char* sql =
            "INSERT OR REPLACE INTO outgoing_messages "
            "(message_id, message_json) VALUES (?, ?);";

        sqlite3_stmt* statement = nullptr;

        sqlite3_prepare_v2(db, sql, -1, &statement, nullptr);

        sqlite3_bind_text(
            statement, 1, messageId.c_str(), -1, SQLITE_TRANSIENT
        );

        sqlite3_bind_text(
            statement, 2, messageJson.c_str(), -1, SQLITE_TRANSIENT
        );

        int result = sqlite3_step(statement);

        sqlite3_finalize(statement);
        sqlite3_close(db);

        if (result != SQLITE_DONE)
        {
            throw std::runtime_error("Failed to save message");
        }
    }

    std::string OutgoingMessageRepository::findById(
        const std::string& messageId)
    {
        sqlite3* db = nullptr;

        if (sqlite3_open(databasePath.c_str(), &db) != SQLITE_OK)
        {
            std::string error = sqlite3_errmsg(db);
            sqlite3_close(db);
            throw std::runtime_error(error);
        }

        const char* sql =
            "SELECT message_json FROM outgoing_messages "
            "WHERE message_id = ?;";

        sqlite3_stmt* statement = nullptr;

        sqlite3_prepare_v2(db, sql, -1, &statement, nullptr);

        sqlite3_bind_text(
            statement, 1, messageId.c_str(), -1, SQLITE_TRANSIENT
        );

        std::string result;

        if (sqlite3_step(statement) == SQLITE_ROW)
        {
            const unsigned char* text =
                sqlite3_column_text(statement, 0);

            if (text != nullptr)
            {
                result = reinterpret_cast<const char*>(text);
            }
        }

        sqlite3_finalize(statement);
        sqlite3_close(db);

        return result;
    }
}