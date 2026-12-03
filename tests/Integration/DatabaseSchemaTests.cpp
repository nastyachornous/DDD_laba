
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

TEST(DatabaseSchemaTests, CreatesDepartmentAndRejectionColumns)
{
    SQLiteDatabase database(":memory:");

    DatabaseSchema::createTables(database);

    const char* sql =
        "PRAGMA table_info(reservation_requests);";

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

    bool hasDepartmentId = false;
    bool hasRejectionReason = false;

    while (sqlite3_step(statement) == SQLITE_ROW)
    {
        const unsigned char* name =
            sqlite3_column_text(statement, 1);

        if (!name)
            continue;

        std::string columnName(
            reinterpret_cast<const char*>(name));

        if (columnName == "department_id")
            hasDepartmentId = true;

        if (columnName == "rejection_reason")
            hasRejectionReason = true;
    }

    sqlite3_finalize(statement);

    EXPECT_TRUE(hasDepartmentId);
    EXPECT_TRUE(hasRejectionReason);
}
