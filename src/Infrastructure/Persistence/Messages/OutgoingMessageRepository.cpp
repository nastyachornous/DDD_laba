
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

        if (sqlite3_open(databasePath.c_str(), &db) != SQLITE_OK)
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

        int result = sqlite3_exec(
            db, sql, nullptr, nullptr, &errorMessage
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

    MessageSaveResult OutgoingMessageRepository::save(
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

        try
        {
            // Починаємо транзакцію, щоб перевірка і запис
            // виконувалися як одна узгоджена операція.
            char* errorMessage = nullptr;

            int result = sqlite3_exec(
                db, "BEGIN IMMEDIATE;",
                nullptr, nullptr, &errorMessage
            );

            if (result != SQLITE_OK)
            {
                std::string error = errorMessage
                    ? errorMessage : sqlite3_errmsg(db);

                sqlite3_free(errorMessage);
                throw std::runtime_error(error);
            }

            // Перевіряємо, чи існує повідомлення з таким ID.
            const char* selectSql =
                "SELECT message_json FROM outgoing_messages "
                "WHERE message_id = ?;";

            sqlite3_stmt* selectStatement = nullptr;

            result = sqlite3_prepare_v2(
                db, selectSql, -1, &selectStatement, nullptr
            );

            if (result != SQLITE_OK)
                throw std::runtime_error(sqlite3_errmsg(db));

            sqlite3_bind_text(
                selectStatement, 1, messageId.c_str(),
                -1, SQLITE_TRANSIENT
            );

            result = sqlite3_step(selectStatement);

            if (result == SQLITE_ROW)
            {
                const unsigned char* storedText =
                    sqlite3_column_text(selectStatement, 0);

                std::string storedJson =
                    storedText
                    ? reinterpret_cast<const char*>(storedText)
                    : "";

                sqlite3_finalize(selectStatement);

                if (storedJson == messageJson)
                {
                    sqlite3_exec(
                        db, "COMMIT;", nullptr, nullptr, nullptr
                    );

                    sqlite3_close(db);
                    return MessageSaveResult::Duplicate;
                }

                throw std::runtime_error(
                    "Message ID conflict: different message content"
                );
            }

            sqlite3_finalize(selectStatement);

            if (result != SQLITE_DONE)
                throw std::runtime_error(sqlite3_errmsg(db));

            // Якщо повідомлення нове, зберігаємо його.
            const char* insertSql =
                "INSERT INTO outgoing_messages "
                "(message_id, message_json) VALUES (?, ?);";

            sqlite3_stmt* insertStatement = nullptr;

            result = sqlite3_prepare_v2(
                db, insertSql, -1, &insertStatement, nullptr
            );

            if (result != SQLITE_OK)
                throw std::runtime_error(sqlite3_errmsg(db));

            sqlite3_bind_text(
                insertStatement, 1, messageId.c_str(),
                -1, SQLITE_TRANSIENT
            );

            sqlite3_bind_text(
                insertStatement, 2, messageJson.c_str(),
                -1, SQLITE_TRANSIENT
            );

            result = sqlite3_step(insertStatement);
            sqlite3_finalize(insertStatement);

            if (result != SQLITE_DONE)
                throw std::runtime_error(sqlite3_errmsg(db));

            sqlite3_exec(
                db, "COMMIT;", nullptr, nullptr, nullptr
            );

            sqlite3_close(db);
            return MessageSaveResult::Saved;
        }
        catch (...)
        {
            sqlite3_exec(
                db, "ROLLBACK;", nullptr, nullptr, nullptr
            );

            sqlite3_close(db);
            throw;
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

        sqlite3_prepare_v2(
            db, sql, -1, &statement, nullptr
        );

        sqlite3_bind_text(
            statement, 1, messageId.c_str(),
            -1, SQLITE_TRANSIENT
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
