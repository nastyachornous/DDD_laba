
#include "DatabaseSchema.h"

#include <sqlite3.h>
#include <stdexcept>
#include <string>

namespace
{
    bool hasColumn(
        sqlite3* connection,
        const std::string& tableName,
        const std::string& columnName)
    {
        const std::string sql =
            "PRAGMA table_info(" + tableName + ");";

        sqlite3_stmt* statement = nullptr;

        if (sqlite3_prepare_v2(
            connection,
            sql.c_str(),
            -1,
            &statement,
            nullptr) != SQLITE_OK)
        {
            throw std::runtime_error(sqlite3_errmsg(connection));
        }

        bool found = false;

        while (sqlite3_step(statement) == SQLITE_ROW)
        {
            const unsigned char* name =
                sqlite3_column_text(statement, 1);

            if (name &&
                columnName == reinterpret_cast<const char*>(name))
            {
                found = true;
                break;
            }
        }

        sqlite3_finalize(statement);
        return found;
    }
}

void DatabaseSchema::createTables(SQLiteDatabase& database)
{
    database.execute(R"(
        CREATE TABLE IF NOT EXISTS products (
            product_id TEXT PRIMARY KEY,
            product_name TEXT NOT NULL,
            description TEXT
        );

        CREATE TABLE IF NOT EXISTS stock_balances (
            product_id TEXT PRIMARY KEY,
            quantity_on_hand INTEGER NOT NULL DEFAULT 0,
            reserved_quantity INTEGER NOT NULL DEFAULT 0,

            FOREIGN KEY (product_id)
                REFERENCES products(product_id),

            CHECK (quantity_on_hand >= 0),
            CHECK (reserved_quantity >= 0),
            CHECK (reserved_quantity <= quantity_on_hand)
        );

        CREATE TABLE IF NOT EXISTS reservation_requests (
            request_id TEXT PRIMARY KEY,
            department_id TEXT NOT NULL DEFAULT '',
            status TEXT NOT NULL,
            rejection_reason TEXT NOT NULL DEFAULT '',
            created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
        );

        CREATE TABLE IF NOT EXISTS reservation_request_items (
            item_id INTEGER PRIMARY KEY AUTOINCREMENT,
            request_id TEXT NOT NULL,
            product_id TEXT NOT NULL,
            requested_quantity INTEGER NOT NULL,

            FOREIGN KEY (request_id)
                REFERENCES reservation_requests(request_id),

            FOREIGN KEY (product_id)
                REFERENCES products(product_id),

            CHECK (requested_quantity > 0)
        );

        CREATE TABLE IF NOT EXISTS reservations (
            reservation_id TEXT PRIMARY KEY,
            request_id TEXT NOT NULL UNIQUE,
            status TEXT NOT NULL,
            created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,

            FOREIGN KEY (request_id)
                REFERENCES reservation_requests(request_id)
        );

        CREATE TABLE IF NOT EXISTS reservation_items (
            item_id INTEGER PRIMARY KEY AUTOINCREMENT,
            reservation_id TEXT NOT NULL,
            product_id TEXT NOT NULL,
            reserved_quantity INTEGER NOT NULL,

            FOREIGN KEY (reservation_id)
                REFERENCES reservations(reservation_id),

            FOREIGN KEY (product_id)
                REFERENCES products(product_id),

            CHECK (reserved_quantity > 0)
        );

        CREATE TABLE IF NOT EXISTS outbox_messages (
            message_id TEXT PRIMARY KEY,
            message_type TEXT NOT NULL,
            message_json TEXT NOT NULL,
            status TEXT NOT NULL DEFAULT 'Pending',
            created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
            delivered_at TEXT
        );

        CREATE TABLE IF NOT EXISTS inbox_messages (
            message_id TEXT PRIMARY KEY,
            message_type TEXT NOT NULL,
            message_json TEXT NOT NULL,
            processed_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
        );
    )");

    sqlite3* connection = database.getConnection();

    // Міграція для вже створеної бази даних.
    if (!hasColumn(
        connection,
        "reservation_requests",
        "department_id"))
    {
        database.execute(R"(
            ALTER TABLE reservation_requests
            ADD COLUMN department_id TEXT NOT NULL DEFAULT '';
        )");
    }

    if (!hasColumn(
        connection,
        "reservation_requests",
        "rejection_reason"))
    {
        database.execute(R"(
            ALTER TABLE reservation_requests
            ADD COLUMN rejection_reason TEXT NOT NULL DEFAULT '';
        )");
    }
}
