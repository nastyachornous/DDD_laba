
#include "DatabaseSchema.h"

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
            status TEXT NOT NULL,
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
}
