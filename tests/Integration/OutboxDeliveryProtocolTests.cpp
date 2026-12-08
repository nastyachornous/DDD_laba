
#include <gtest/gtest.h>

#include "../../src/Infrastructure/Messaging/Outbox/OutboxDeliveryProtocol.h"
#include "../../src/Infrastructure/Messaging/Inbox/InboxProcessor.h"
#include "../../src/Infrastructure/Messaging/Inbox/InboxRepository.h"
#include "../../src/Infrastructure/Persistence/Database/DatabaseSchema.h"
#include "../../src/Infrastructure/Persistence/Database/SQLiteDatabase.h"
#include "../../src/Infrastructure/Persistence/Messages/SQLiteOutboxRepository.h"
#include "../../src/Infrastructure/Persistence/MemorySession.h"
#include "../../src/Integration/Outgoing/AvailableStockMessageFactory.h"
#include "../../src/Integration/Outgoing/AvailableStockMessageSerializer.h"
#include "../../src/Model/ReservationRequest.h"

#include <memory>
#include <string>

using namespace Reservation;
using namespace ReservationDomain;
using namespace ReservationInfrastructure;

namespace
{
    struct DeliveryTestContext
    {
        SQLiteDatabase database{":memory:"};
        SQLiteOutboxRepository outbox{database};

        InboxRepository inbox;
        std::shared_ptr<MemoryStorage> storage =
            std::make_shared<MemoryStorage>();

        MemorySession session{storage};
        InboxProcessor processor{inbox, session};
        OutboxDeliveryProtocol protocol{outbox};

        DeliveryTestContext()
        {
            DatabaseSchema::createTables(database);

            ReservationRequest request(
                RequestId("REQ-900"),
                ProductId("PROD-900"),
                DepartmentId("DEPT-900"),
                Quantity(5));

            session.save(request);
            session.commit();
        }

        std::string createMessage()
        {
            const auto message =
                AvailableStockMessageFactory::create(
                    "MSG-900",
                    "REQ-900",
                    "PROD-900",
                    10);

            return AvailableStockMessageSerializer::serialize(
                message);
        }

        void addMessage()
        {
            outbox.add(
                "MSG-900",
                "AvailableStockMessage",
                createMessage());
        }
    };
}

// 1. Перевірка звичайного успішного доставлення.
TEST(OutboxDeliveryProtocolTests, DeliversMessageAndConfirmsIt)
{
    DeliveryTestContext context;
    context.addMessage();

    const auto result =
        context.protocol.deliverNext(context.processor, 1);

    EXPECT_EQ(
        result.status,
        DeliveryProtocolStatus::Delivered);

    EXPECT_EQ(result.messageId, "MSG-900");

    EXPECT_EQ(
        result.inboxStatus,
        InboxHandleStatus::Applied);

    EXPECT_TRUE(context.inbox.hasMessage("MSG-900"));

    // Після підтвердження в Outbox більше немає Pending.
    EXPECT_TRUE(context.outbox.getPendingMessages().empty());

    // Предметна операція виконана один раз.
    EXPECT_EQ(
        context.session.getRevision(RequestId("REQ-900")),
        2);
}

// 2. Перевірка втрати підтвердження після оброблення Inbox.
TEST(OutboxDeliveryProtocolTests, KeepsMessagePendingWhenAcknowledgementIsLost)
{
    DeliveryTestContext context;
    context.addMessage();

    const auto firstResult =
        context.protocol.deliverNext(
            context.processor,
            1,
            true);

    EXPECT_EQ(
        firstResult.status,
        DeliveryProtocolStatus::AcknowledgementLost);

    // Inbox уже обробив повідомлення.
    EXPECT_TRUE(context.inbox.hasMessage("MSG-900"));

    // Але Outbox не отримав підтвердження.
    EXPECT_EQ(
        context.outbox.getPendingMessages().size(),
        1);

    // Предметна зміна вже відбулася.
    EXPECT_EQ(
        context.session.getRevision(RequestId("REQ-900")),
        2);
}

// 3. Перевірка повторного доставлення після втрати підтвердження.
TEST(OutboxDeliveryProtocolTests, RetryDoesNotRepeatBusinessOperation)
{
    DeliveryTestContext context;
    context.addMessage();

    // Перше доставлення: повідомлення оброблено,
    // але підтвердження втрачено.
    const auto firstResult =
        context.protocol.deliverNext(
            context.processor,
            1,
            true);

    ASSERT_EQ(
        firstResult.status,
        DeliveryProtocolStatus::AcknowledgementLost);

    const long revisionAfterFirstDelivery =
        context.session.getRevision(RequestId("REQ-900"));

    const auto pendingBeforeRetry =
        context.outbox.getPendingMessages();

    ASSERT_EQ(pendingBeforeRetry.size(), 1);

    const std::string originalMessageId =
        pendingBeforeRetry.front().messageId;

    const std::string originalPayload =
        pendingBeforeRetry.front().messageJson;

    // Друге доставлення: той самий messageId та JSON.
    const auto secondResult =
        context.protocol.deliverNext(
            context.processor,
            1);

    EXPECT_EQ(
        secondResult.status,
        DeliveryProtocolStatus::Delivered);

    // Inbox розпізнав точний повтор.
    EXPECT_EQ(
        secondResult.inboxStatus,
        InboxHandleStatus::Duplicate);

    EXPECT_EQ(
        secondResult.messageId,
        originalMessageId);

    // Повідомлення тепер підтверджене.
    EXPECT_TRUE(context.outbox.getPendingMessages().empty());

    // Предметна операція не виконалася вдруге.
    EXPECT_EQ(
        context.session.getRevision(RequestId("REQ-900")),
        revisionAfterFirstDelivery);

    // Початковий вміст повідомлення залишився незмінним.
    EXPECT_EQ(originalMessageId, "MSG-900");
    EXPECT_EQ(
        AvailableStockMessageSerializer::serialize(
            AvailableStockMessageFactory::create(
                "MSG-900", "REQ-900", "PROD-900", 10)),
        originalPayload);
}

// 4. Перевірка незмінності повідомлення при повторному збереженні.
TEST(OutboxDeliveryProtocolTests, KeepsOriginalMessageContent)
{
    DeliveryTestContext context;

    const std::string originalJson = context.createMessage();

    context.outbox.add(
        "MSG-900",
        "AvailableStockMessage",
        originalJson);

    // Повторне додавання того самого повідомлення дозволене,
    // якщо його вміст повністю збігається.
    EXPECT_NO_THROW(
        context.outbox.add(
            "MSG-900",
            "AvailableStockMessage",
            originalJson));

    // Інший вміст із тим самим messageId заборонений.
    const auto changedMessage =
        AvailableStockMessageFactory::create(
            "MSG-900",
            "REQ-900",
            "PROD-900",
            99);

    const std::string changedJson =
        AvailableStockMessageSerializer::serialize(
            changedMessage);

    EXPECT_THROW(
        context.outbox.add(
            "MSG-900",
            "AvailableStockMessage",
            changedJson),
        std::runtime_error);

    const auto pending =
        context.outbox.getPendingMessages();

    ASSERT_EQ(pending.size(), 1);

    EXPECT_EQ(pending.front().messageJson, originalJson);
}

// 5. Перевірка відмови одержувача.
TEST(OutboxDeliveryProtocolTests, DoesNotConfirmMessageWhenReceiverRejectsIt)
{
    DeliveryTestContext context;
    context.addMessage();

    // Inbox очікує ревізію 1, тому ревізія 2 є пропуском.
    EXPECT_THROW(
        context.protocol.deliverNext(context.processor, 2),
        std::runtime_error);

    // Повідомлення залишається в Outbox.
    EXPECT_EQ(
        context.outbox.getPendingMessages().size(),
        1);

    // Inbox не зафіксував повідомлення.
    EXPECT_FALSE(context.inbox.hasMessage("MSG-900"));

    // Предметний стан не змінився.
    EXPECT_EQ(
        context.session.getRevision(RequestId("REQ-900")),
        1);
}

// 6. Перевірка порожнього Outbox.
TEST(OutboxDeliveryProtocolTests, ReturnsNoPendingMessageWhenOutboxIsEmpty)
{
    DeliveryTestContext context;

    const auto result =
        context.protocol.deliverNext(context.processor, 1);

    EXPECT_EQ(
        result.status,
        DeliveryProtocolStatus::NoPendingMessage);

    EXPECT_TRUE(result.messageId.empty());
}
