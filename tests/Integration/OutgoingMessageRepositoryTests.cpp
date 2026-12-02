#include <stdexcept>
#include <gtest/gtest.h>

#include "../../src/Infrastructure/Persistence/Messages/OutgoingMessageRepository.h"
#include "../../src/Integration/Outgoing/AvailableStockMessageFactory.h"
#include "../../src/Integration/Validation/AvailableStockMessageValidator.h"
#include "../../src/Integration/Outgoing/AvailableStockMessageSerializer.h"
#include <nlohmann/json.hpp>
#include <cstdio>
#include <string>

using namespace Reservation;

TEST(OutgoingMessageRepositoryTests, SavesAndReadsMessage)
{
    const std::string databasePath = "outgoing_messages_test.db";

    std::remove(databasePath.c_str());

    OutgoingMessageRepository repository(databasePath);

    repository.initialize();

    const std::string messageId = "MSG-001";

    const std::string json =
        R"({"messageId":"MSG-001","contractVersion":"1.0","requestId":"REQ-001","productId":"P-001","availableQuantity":10})";

    repository.save(messageId, json);

    const std::string result = repository.findById(messageId);

    EXPECT_EQ(result, json);

    std::remove(databasePath.c_str());
}

TEST(OutgoingMessageRepositoryTests, ReturnsEmptyWhenMessageDoesNotExist)
{
    const std::string databasePath = "outgoing_messages_test.db";

    std::remove(databasePath.c_str());

    OutgoingMessageRepository repository(databasePath);

    repository.initialize();

    const std::string result = repository.findById("UNKNOWN");

    EXPECT_TRUE(result.empty());

    std::remove(databasePath.c_str());
}

TEST(OutgoingMessageRepositoryTests, CompleteMessageProcessingScenario)
{
    const std::string databasePath = "complete_message_test.db";

    std::remove(databasePath.c_str());

    // 1. Формування повідомлення
    AvailableStockMessage message =
        AvailableStockMessageFactory::create(
            "MSG-002",
            "REQ-002",
            "PRODUCT-002",
            15
        );

    // 2. Перевірка контракту
    ASSERT_TRUE(
        AvailableStockMessageValidator::isValid(message)
    );

    // 3. Серіалізація в JSON
    const std::string json =
        AvailableStockMessageSerializer::serialize(message);

    ASSERT_FALSE(json.empty());

    // 4. Ініціалізація бази даних
    OutgoingMessageRepository repository(databasePath);

    repository.initialize();

    // 5. Збереження повідомлення
    repository.save(message.messageId, json);

    // 6. Отримання повідомлення з бази
    const std::string restoredJson =
        repository.findById(message.messageId);

    ASSERT_FALSE(restoredJson.empty());

    // 7. Перевірка відновленого JSON
    EXPECT_EQ(restoredJson, json);

    // 8. Перевірка вмісту JSON
    const nlohmann::json restored =
        nlohmann::json::parse(restoredJson);

    EXPECT_EQ(restored["messageId"], "MSG-002");
    EXPECT_EQ(restored["contractVersion"], "1.0");
    EXPECT_EQ(restored["requestId"], "REQ-002");
    EXPECT_EQ(restored["productId"], "PRODUCT-002");
    EXPECT_EQ(restored["availableQuantity"], 15);

    std::remove(databasePath.c_str());
}

// Тести перевірки контракту повідомлення

TEST(AvailableStockMessageValidatorTests, AcceptsValidMessage)
{
    auto message = Reservation::AvailableStockMessageFactory::create(
        "MSG-001",
        "REQ-001",
        "PRODUCT-001",
        15
    );

    EXPECT_TRUE(
        Reservation::AvailableStockMessageValidator::isValid(message)
    );
}

TEST(AvailableStockMessageValidatorTests, RejectsEmptyMessageId)
{
    auto message = Reservation::AvailableStockMessageFactory::create(
        "",
        "REQ-001",
        "PRODUCT-001",
        15
    );

    EXPECT_FALSE(
        Reservation::AvailableStockMessageValidator::isValid(message)
    );
}

TEST(AvailableStockMessageValidatorTests, RejectsEmptyRequestId)
{
    auto message = Reservation::AvailableStockMessageFactory::create(
        "MSG-001",
        "",
        "PRODUCT-001",
        15
    );

    EXPECT_FALSE(
        Reservation::AvailableStockMessageValidator::isValid(message)
    );
}

TEST(AvailableStockMessageValidatorTests, RejectsEmptyProductId)
{
    auto message = Reservation::AvailableStockMessageFactory::create(
        "MSG-001",
        "REQ-001",
        "",
        15
    );

    EXPECT_FALSE(
        Reservation::AvailableStockMessageValidator::isValid(message)
    );
}

TEST(AvailableStockMessageValidatorTests, RejectsUnknownContractVersion)
{
    auto message = Reservation::AvailableStockMessageFactory::create(
        "MSG-001",
        "REQ-001",
        "PRODUCT-001",
        15
    );

    message.contractVersion = "2.0";

    EXPECT_FALSE(
        Reservation::AvailableStockMessageValidator::isValid(message)
    );
}

TEST(AvailableStockMessageValidatorTests, RejectsNegativeQuantity)
{
    auto message = Reservation::AvailableStockMessageFactory::create(
        "MSG-001",
        "REQ-001",
        "PRODUCT-001",
        -5
    );

    EXPECT_FALSE(
        Reservation::AvailableStockMessageValidator::isValid(message)
    );
}

TEST(AvailableStockMessageValidatorTests, AcceptsZeroQuantity)
{
    auto message = Reservation::AvailableStockMessageFactory::create(
        "MSG-001",
        "REQ-001",
        "PRODUCT-001",
        0
    );

    EXPECT_TRUE(
        Reservation::AvailableStockMessageValidator::isValid(message)
    );
}

// Тести формування повідомлення

TEST(AvailableStockMessageFactoryTests, CreatesMessageWithCorrectFields)
{
    auto message = AvailableStockMessageFactory::create(
        "MSG-100",
        "REQ-100",
        "PRODUCT-100",
        25
    );

    EXPECT_EQ(message.messageId, "MSG-100");
    EXPECT_EQ(message.contractVersion, "1.0");
    EXPECT_EQ(message.requestId, "REQ-100");
    EXPECT_EQ(message.productId, "PRODUCT-100");
    EXPECT_EQ(message.availableQuantity, 25);
}

TEST(AvailableStockMessageFactoryTests, CreatesMessageWithZeroQuantity)
{
    auto message = AvailableStockMessageFactory::create(
        "MSG-101",
        "REQ-101",
        "PRODUCT-101",
        0
    );

    EXPECT_EQ(message.availableQuantity, 0);
    EXPECT_EQ(message.contractVersion, "1.0");
}


// Тести серіалізації повідомлення

TEST(AvailableStockMessageSerializerTests, SerializesMessageToJson)
{
    auto message = AvailableStockMessageFactory::create(
        "MSG-200",
        "REQ-200",
        "PRODUCT-200",
        30
    );

    const std::string json =
        AvailableStockMessageSerializer::serialize(message);

    const nlohmann::json parsed = nlohmann::json::parse(json);

    EXPECT_EQ(parsed["messageId"], "MSG-200");
    EXPECT_EQ(parsed["contractVersion"], "1.0");
    EXPECT_EQ(parsed["requestId"], "REQ-200");
    EXPECT_EQ(parsed["productId"], "PRODUCT-200");
    EXPECT_EQ(parsed["availableQuantity"], 30);
}

TEST(AvailableStockMessageSerializerTests, SerializesZeroQuantity)
{
    auto message = AvailableStockMessageFactory::create(
        "MSG-201",
        "REQ-201",
        "PRODUCT-201",
        0
    );

    const std::string json =
        AvailableStockMessageSerializer::serialize(message);

    const nlohmann::json parsed = nlohmann::json::parse(json);

    EXPECT_EQ(parsed["availableQuantity"], 0);
}


// Тести десеріалізації повідомлення

TEST(AvailableStockMessageSerializerTests, DeserializesValidJson)
{
    const std::string json =
        R"({
            "messageId": "MSG-300",
            "contractVersion": "1.0",
            "requestId": "REQ-300",
            "productId": "PRODUCT-300",
            "availableQuantity": 20
        })";

    const auto message =
        AvailableStockMessageSerializer::deserialize(json);

    EXPECT_EQ(message.messageId, "MSG-300");
    EXPECT_EQ(message.contractVersion, "1.0");
    EXPECT_EQ(message.requestId, "REQ-300");
    EXPECT_EQ(message.productId, "PRODUCT-300");
    EXPECT_EQ(message.availableQuantity, 20);
}

TEST(AvailableStockMessageSerializerTests, RejectsInvalidJson)
{
    const std::string json = "{ invalid json }";

    EXPECT_THROW(
        AvailableStockMessageSerializer::deserialize(json),
        nlohmann::json::parse_error
    );
}

TEST(AvailableStockMessageSerializerTests, RejectsMissingRequiredField)
{
    const std::string json =
        R"({
            "messageId": "MSG-301",
            "contractVersion": "1.0",
            "requestId": "REQ-301",
            "productId": "PRODUCT-301"
        })";

    EXPECT_THROW(
        AvailableStockMessageSerializer::deserialize(json),
        std::invalid_argument
    );
}

TEST(AvailableStockMessageSerializerTests, RejectsInvalidFieldType)
{
    const std::string json =
        R"({
            "messageId": "MSG-302",
            "contractVersion": "1.0",
            "requestId": "REQ-302",
            "productId": "PRODUCT-302",
            "availableQuantity": "twenty"
        })";

    EXPECT_THROW(
        AvailableStockMessageSerializer::deserialize(json),
        std::invalid_argument
    );
}

TEST(AvailableStockMessageSerializerTests, RejectsUnknownContractVersion)
{
    const std::string json =
        R"({
            "messageId": "MSG-303",
            "contractVersion": "2.0",
            "requestId": "REQ-303",
            "productId": "PRODUCT-303",
            "availableQuantity": 20
        })";

    EXPECT_THROW(
        AvailableStockMessageSerializer::deserialize(json),
        std::invalid_argument
    );
}

TEST(AvailableStockMessageSerializerTests, RejectsNegativeQuantity)
{
    const std::string json =
        R"({
            "messageId": "MSG-304",
            "contractVersion": "1.0",
            "requestId": "REQ-304",
            "productId": "PRODUCT-304",
            "availableQuantity": -5
        })";

    EXPECT_THROW(
        AvailableStockMessageSerializer::deserialize(json),
        std::invalid_argument
    );
}


TEST(OutgoingMessageRepositoryTests, DetectsExactDuplicate)
{
    const std::string databasePath = "duplicate_test.db";
    std::remove(databasePath.c_str());

    OutgoingMessageRepository repository(databasePath);
    repository.initialize();

    const std::string json =
        R"({"messageId":"MSG-001","availableQuantity":10})";

    EXPECT_EQ(
        repository.save("MSG-001", json),
        MessageSaveResult::Saved
    );

    EXPECT_EQ(
        repository.save("MSG-001", json),
        MessageSaveResult::Duplicate
    );

    EXPECT_EQ(repository.findById("MSG-001"), json);

    std::remove(databasePath.c_str());
}

TEST(OutgoingMessageRepositoryTests, RejectsDuplicateWithDifferentContent)
{
    const std::string databasePath = "conflict_test.db";
    std::remove(databasePath.c_str());

    OutgoingMessageRepository repository(databasePath);
    repository.initialize();

    const std::string originalJson =
        R"({"messageId":"MSG-002","availableQuantity":10})";

    const std::string changedJson =
        R"({"messageId":"MSG-002","availableQuantity":20})";

    repository.save("MSG-002", originalJson);

    EXPECT_THROW(
        repository.save("MSG-002", changedJson),
        std::runtime_error
    );

    EXPECT_EQ(
        repository.findById("MSG-002"),
        originalJson
    );

    std::remove(databasePath.c_str());
}

TEST(OutgoingMessageRepositoryTests, KeepsOriginalMessageAfterConflict)
{
    const std::string databasePath = "unchanged_test.db";
    std::remove(databasePath.c_str());

    OutgoingMessageRepository repository(databasePath);
    repository.initialize();

    const std::string originalJson = R"({"quantity":10})";
    const std::string changedJson = R"({"quantity":15})";

    repository.save("MSG-003", originalJson);

    EXPECT_THROW(
        repository.save("MSG-003", changedJson),
        std::runtime_error
    );

    const std::string result =
        repository.findById("MSG-003");

    EXPECT_EQ(result, originalJson);

    std::remove(databasePath.c_str());
}
