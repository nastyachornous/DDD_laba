
#include "SQLiteOutboxRepository.h"

#include <sqlite3.h>
#include <stdexcept>
#include <string>

namespace ReservationInfrastructure
{
    SQLiteOutboxRepository::SQLiteOutboxRepository(
        SQLiteDatabase& database)
        : database_(database)
    {
    }

    void SQLiteOutboxRepository::add(
        const std::string& messageId,
        const std::string& messageType,
        const std::string& messageJson)
    {
        sqlite3* connection = database_.getConnection();
        sqlite3_stmt* statement = nullptr;

        const char* insertSql = R"(
            INSERT OR IGNORE INTO outbox_messages
                (message_id, message_type, message_json, status)
            VALUES (?, ?, ?, 'Pending');
        )";

        int result = sqlite3_prepare_v2(
            connection,
            insertSql,
            -1,
            &statement,
            nullptr
        );

        if (result != SQLITE_OK)
            throw std::runtime_error(sqlite3_errmsg(connection));

        sqlite3_bind_text(
            statement, 1, messageId.c_str(),
            -1, SQLITE_TRANSIENT
        );

        sqlite3_bind_text(
            statement, 2, messageType.c_str(),
            -1, SQLITE_TRANSIENT
        );

        sqlite3_bind_text(
            statement, 3, messageJson.c_str(),
            -1, SQLITE_TRANSIENT
        );

        result = sqlite3_step(statement);
        sqlite3_finalize(statement);

        if (result != SQLITE_DONE)
            throw std::runtime_error(sqlite3_errmsg(connection));

        // Якщо запис уже існує, перевіряємо його незмінність.
        if (sqlite3_changes(connection) == 0)
        {
            const char* selectSql = R"(
                SELECT message_type, message_json
                FROM outbox_messages
                WHERE message_id = ?;
            )";

            result = sqlite3_prepare_v2(
                connection,
                selectSql,
                -1,
                &statement,
                nullptr
            );

            if (result != SQLITE_OK)
                throw std::runtime_error(sqlite3_errmsg(connection));

            sqlite3_bind_text(
                statement, 1, messageId.c_str(),
                -1, SQLITE_TRANSIENT
            );

            result = sqlite3_step(statement);

            if (result != SQLITE_ROW)
            {
                sqlite3_finalize(statement);
                throw std::runtime_error(
                    "Cannot read existing Outbox message"
                );
            }

            const auto* storedType =
                sqlite3_column_text(statement, 0);

            const auto* storedJson =
                sqlite3_column_text(statement, 1);

            const std::string existingType =
                storedType
                ? reinterpret_cast<const char*>(storedType)
                : "";

            const std::string existingJson =
                storedJson
                ? reinterpret_cast<const char*>(storedJson)
                : "";

            sqlite3_finalize(statement);

            if (existingType != messageType ||
                existingJson != messageJson)
            {
                throw std::runtime_error(
                    "Message ID conflict: different message content"
                );
            }
        }
    }
}
