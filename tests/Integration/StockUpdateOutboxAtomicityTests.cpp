
#include <gtest/gtest.h>

#include <sqlite3.h>
#include <string>
#include <stdexcept>

#include "../../src/Application/Services/StockUpdateApplicationService.h"
#include "../../src/Infrastructure/Persistence/Database/SQLiteDatabase.h"
#include "../../src/Infrastructure/Persistence/Database/DatabaseSchema.h"
#include "../../src/Infrastructure/Persistence/Database/ProductRepository.h"
#include "../../src/Infrastructure/Persistence/Database/SQLiteTransactionBoundary.h"
#include "../../src/Infrastructure/Persistence/Messages/SQLiteOutboxRepository.h"

class StockUpdateOutboxAtomicityTests : public ::testing::Test
{
protected:
    SQLiteDatabase database{ ":memory:" };

    ProductRepository stockRepository{ database };

    ReservationInfrastructure::SQLiteOutboxRepository outboxRepository{
        database
    };

    ReservationInfrastructure::SQLiteTransactionBoundary transaction{
        database
    };

    ReservationApplication::StockUpdateApplicationService service{
        stockRepository,
        outboxRepository,
        transaction
    };

    void SetUp() override
    {
        DatabaseSchema::createTables(database);

        Product product{
            "PROD-001",
            "Test product",
            "Product for Outbox tests",
            100,
            20
        };

        stockRepository.addProduct(product);
    }

    std::string readOutboxMessage(const std::string& messageId)
    {
        const char* sql = R"(
        SELECT message_json
        FROM outbox_messages
        WHERE message_id = ?;
    )";

        sqlite3_stmt* statement = nullptr;

        int prepareResult = sqlite3_prepare_v2(
            database.getConnection(),
            sql,
            -1,
            &statement,
            nullptr
        );

        if (prepareResult != SQLITE_OK)
        {
            ADD_FAILURE() << sqlite3_errmsg(database.getConnection());
            return "";
        }

        sqlite3_bind_text(
            statement,
            1,
            messageId.c_str(),
            -1,
            SQLITE_TRANSIENT
        );

        int result = sqlite3_step(statement);

        if (result != SQLITE_ROW)
        {
            sqlite3_finalize(statement);
            return "";
        }

        const unsigned char* value =
            sqlite3_column_text(statement, 0);

        std::string json = value
            ? reinterpret_cast<const char*>(value)
            : "";

        sqlite3_finalize(statement);

        return json;
    }

    int countOutboxMessages()
    {
        const char* sql =
            "SELECT COUNT(*) FROM outbox_messages;";

        sqlite3_stmt* statement = nullptr;

        EXPECT_EQ(
            sqlite3_prepare_v2(
                database.getConnection(),
                sql,
                -1,
                &statement,
                nullptr
            ),
            SQLITE_OK
        );

        EXPECT_EQ(sqlite3_step(statement), SQLITE_ROW);

        int count = sqlite3_column_int(statement, 0);

        sqlite3_finalize(statement);

        return count;
    }
};


// 1. Перевірка успішного збереження залишків і повідомлення.
TEST_F(
    StockUpdateOutboxAtomicityTests,
    SavesStockAndOutboxMessageSuccessfully)
{
    service.updateStockAndPublish(
        "MSG-001",
        "REQ-001",
        "PROD-001",
        80,
        10
    );

    auto product = stockRepository.getProduct("PROD-001");

    ASSERT_TRUE(product.has_value());

    EXPECT_EQ(product->quantityOnHand, 80);
    EXPECT_EQ(product->reservedQuantity, 10);
    EXPECT_EQ(stockRepository.getAvailableQuantity("PROD-001"), 70);

    const std::string message =
        readOutboxMessage("MSG-001");

    EXPECT_FALSE(message.empty());
    EXPECT_NE(message.find("MSG-001"), std::string::npos);
    EXPECT_NE(message.find("REQ-001"), std::string::npos);

    EXPECT_EQ(countOutboxMessages(), 1);
}


// 2. Перевірка відкату залишків при конфлікті Outbox.
TEST_F(
    StockUpdateOutboxAtomicityTests,
    RollsBackStockWhenOutboxMessageConflicts)
{
    const std::string originalMessage =
        R"({"messageId":"MSG-002","availableQuantity":50})";

    outboxRepository.add(
        "MSG-002",
        "AvailableStockMessage",
        originalMessage
    );

    EXPECT_THROW(
        service.updateStockAndPublish(
            "MSG-002",
            "REQ-002",
            "PROD-001",
            80,
            10
        ),
        std::runtime_error
    );

    auto product = stockRepository.getProduct("PROD-001");

    ASSERT_TRUE(product.has_value());

    // Залишки повинні залишитися незмінними.
    EXPECT_EQ(product->quantityOnHand, 100);
    EXPECT_EQ(product->reservedQuantity, 20);
    EXPECT_EQ(stockRepository.getAvailableQuantity("PROD-001"), 80);

    // Початкове повідомлення також не повинно змінитися.
    EXPECT_EQ(
        readOutboxMessage("MSG-002"),
        originalMessage
    );

    EXPECT_EQ(countOutboxMessages(), 1);
}


// 3. Повторне надсилання того самого повідомлення.
TEST_F(
    StockUpdateOutboxAtomicityTests,
    RepeatedMessageKeepsOriginalContent)
{
    service.updateStockAndPublish(
        "MSG-003",
        "REQ-003",
        "PROD-001",
        90,
        15
    );

    const std::string originalMessage =
        readOutboxMessage("MSG-003");

    ASSERT_FALSE(originalMessage.empty());

    // Повторюємо ту саму операцію з тими самими даними.
    EXPECT_NO_THROW(
        service.updateStockAndPublish(
            "MSG-003",
            "REQ-003",
            "PROD-001",
            90,
            15
        )
    );

    EXPECT_EQ(
        readOutboxMessage("MSG-003"),
        originalMessage
    );

    EXPECT_EQ(countOutboxMessages(), 1);

    auto product = stockRepository.getProduct("PROD-001");

    ASSERT_TRUE(product.has_value());

    EXPECT_EQ(product->quantityOnHand, 90);
    EXPECT_EQ(product->reservedQuantity, 15);
}
// 4. Перевірка відкату транзакції при помилці оновлення залишків.
TEST_F(
    StockUpdateOutboxAtomicityTests,
    DoesNotSaveOutboxWhenStockUpdateFails)
{
    EXPECT_THROW(
        service.updateStockAndPublish(
            "MSG-004",
            "REQ-004",
            "PROD-001",
            -10,
            10
        ),
        std::exception
    );

    auto product = stockRepository.getProduct("PROD-001");

    ASSERT_TRUE(product.has_value());

    EXPECT_EQ(product->quantityOnHand, 100);
    EXPECT_EQ(product->reservedQuantity, 20);
    EXPECT_EQ(countOutboxMessages(), 0);
}