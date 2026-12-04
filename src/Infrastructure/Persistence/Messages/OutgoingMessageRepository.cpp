
#include "OutgoingMessageRepository.h"
#include <cstddef>
#include <sqlite3.h>
#include <stdexcept>
#include <memory>
#include <string>

namespace Reservation
{
    namespace
    {
        struct DatabaseCloser
        {
            void operator()(sqlite3* db) const
            {
                if (db)
                    sqlite3_close(db);
            }
        };

        struct StatementCloser
        {
            void operator()(sqlite3_stmt* statement) const
            {
                if (statement)
                    sqlite3_finalize(statement);
            }
        };

        using DatabasePtr = std::unique_ptr<sqlite3, DatabaseCloser>;
        using StatementPtr = std::unique_ptr<sqlite3_stmt, StatementCloser>;

        DatabasePtr openDatabase(const std::string& path)
        {
            sqlite3* db = nullptr;

            int result = sqlite3_open(path.c_str(), &db);

            if (result != SQLITE_OK)
            {
                std::string error =
                    db ? sqlite3_errmsg(db) : "Cannot open database";

                if (db)
                    sqlite3_close(db);

                throw std::runtime_error(error);
            }

            return DatabasePtr(db);
        }

        void executeSQL(sqlite3* db, const char* sql)
        {
            char* errorMessage = nullptr;

            int result = sqlite3_exec(
                db, sql, nullptr, nullptr, &errorMessage
            );

            if (result != SQLITE_OK)
            {
                std::string error = errorMessage
                    ? errorMessage
                    : sqlite3_errmsg(db);

                sqlite3_free(errorMessage);
                throw std::runtime_error(error);
            }
        }

        StatementPtr prepareStatement(
            sqlite3* db,
            const char* sql)
        {
            sqlite3_stmt* statement = nullptr;

            int result = sqlite3_prepare_v2(
                db, sql, -1, &statement, nullptr
            );

            if (result != SQLITE_OK)
            {
                std::string error = sqlite3_errmsg(db);

                if (statement)
                    sqlite3_finalize(statement);

                throw std::runtime_error(error);
            }

            return StatementPtr(statement);
        }

        void bindText(
            sqlite3* db,
            sqlite3_stmt* statement,
            int index,
            const std::string& value)
        {
            int result = sqlite3_bind_text(
                statement,
                index,
                value.c_str(),
                -1,
                SQLITE_TRANSIENT
            );

            if (result != SQLITE_OK)
                throw std::runtime_error(sqlite3_errmsg(db));
        }
    }

    OutgoingMessageRepository::OutgoingMessageRepository(
        const std::string& databasePath)
        : databasePath(databasePath)
    {
    }

    void OutgoingMessageRepository::initialize()
    {
        auto db = openDatabase(databasePath);

        const char* sql =
            "CREATE TABLE IF NOT EXISTS outgoing_messages ("
            "message_id TEXT PRIMARY KEY,"
            "message_json TEXT NOT NULL"
            ");";

        executeSQL(db.get(), sql);
    }

    MessageSaveResult OutgoingMessageRepository::save(
        const std::string& messageId,
        const std::string& messageJson)
    {
        auto db = openDatabase(databasePath);

        executeSQL(db.get(), "BEGIN IMMEDIATE;");

        try
        {
            const char* selectSql =
                "SELECT message_json FROM outgoing_messages "
                "WHERE message_id = ?;";

            auto selectStatement =
                prepareStatement(db.get(), selectSql);

            bindText(
                db.get(),
                selectStatement.get(),
                1,
                messageId
            );

            int result = sqlite3_step(selectStatement.get());

            if (result == SQLITE_ROW)
            {
                const unsigned char* storedText =
                    sqlite3_column_text(selectStatement.get(), 0);

                std::string storedJson =
                    storedText
                    ? reinterpret_cast<const char*>(storedText)
                    : "";

                selectStatement.reset();

                if (storedJson == messageJson)
                {
                    executeSQL(db.get(), "COMMIT;");
                    return MessageSaveResult::Duplicate;
                }

                throw std::runtime_error(
                    "Message ID conflict: different message content"
                );
            }

            if (result != SQLITE_DONE)
                throw std::runtime_error(sqlite3_errmsg(db.get()));

            selectStatement.reset();

            const char* insertSql =
                "INSERT INTO outgoing_messages "
                "(message_id, message_json) VALUES (?, ?);";

            auto insertStatement =
                prepareStatement(db.get(), insertSql);

            bindText(
                db.get(),
                insertStatement.get(),
                1,
                messageId
            );

            bindText(
                db.get(),
                insertStatement.get(),
                2,
                messageJson
            );

            result = sqlite3_step(insertStatement.get());

            if (result != SQLITE_DONE)
                throw std::runtime_error(sqlite3_errmsg(db.get()));

            insertStatement.reset();

            executeSQL(db.get(), "COMMIT;");

            return MessageSaveResult::Saved;
        }
        catch (...)
        {
            sqlite3_exec(
                db.get(),
                "ROLLBACK;",
                nullptr,
                nullptr,
                nullptr
            );

            throw;
        }
    }

    std::string OutgoingMessageRepository::findById(
        const std::string& messageId)
    {
        auto db = openDatabase(databasePath);

        const char* sql =
            "SELECT message_json FROM outgoing_messages "
            "WHERE message_id = ?;";

        auto statement = prepareStatement(db.get(), sql);

        bindText(
            db.get(),
            statement.get(),
            1,
            messageId
        );

        int result = sqlite3_step(statement.get());

        if (result == SQLITE_DONE)
            return "";

        if (result != SQLITE_ROW)
            throw std::runtime_error(sqlite3_errmsg(db.get()));

        const unsigned char* text =
            sqlite3_column_text(statement.get(), 0);

        if (text == nullptr)
            return "";

        return reinterpret_cast<const char*>(text);
    }

    std::size_t OutgoingMessageRepository::count() const
    {
        auto db = openDatabase(databasePath);

        auto statement = prepareStatement(
            db.get(),
            "SELECT COUNT(*) FROM outgoing_messages;"
        );

        int result = sqlite3_step(statement.get());

        if (result != SQLITE_ROW)
            throw std::runtime_error(sqlite3_errmsg(db.get()));

        return static_cast<std::size_t>(
            sqlite3_column_int64(statement.get(), 0)
            );
    }
}
