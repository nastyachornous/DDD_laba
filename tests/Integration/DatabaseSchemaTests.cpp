
#include <gtest/gtest.h>

#include "Infrastructure/Persistence/Database/SQLiteDatabase.h"
#include "Infrastructure/Persistence/Database/DatabaseSchema.h"

TEST(DatabaseSchemaTests, CreatesAllRequiredTables)
{
    SQLiteDatabase database(":memory:");

    DatabaseSchema::createTables(database);

    const char* sql = R"(
        SELECT COUNT(*)
        FROM sqlite_master
        WHERE type = 'table'
        AND name IN (
            'products',
            'stock_balances',
            'reservation_requests',
            'reservation_request_items',
            'reservations',
            'reservation_items',
            'outbox_messages',
            'inbox_messages'
        );
    )";

    sqlite3_stmt* statement = nullptr;

    ASSERT_EQ(
        sqlite3_prepare_v2(
            database.getConnection(),
            sql,
            -1,
            &statement,
            nullptr
        ),
        SQLITE_OK
    );

    ASSERT_EQ(sqlite3_step(statement), SQLITE_ROW);

    EXPECT_EQ(sqlite3_column_int(statement, 0), 8);

    sqlite3_finalize(statement);
}
