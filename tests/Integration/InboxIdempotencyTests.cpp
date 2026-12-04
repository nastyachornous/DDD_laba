#include <gtest/gtest.h>

#include "../../src/Infrastructure/Messaging/Inbox/InboxProcessor.h"
#include "../../src/Infrastructure/Messaging/Inbox/InboxRepository.h"
#include "../../src/Infrastructure/Persistence/MemorySession.h"
#include "../../src/Integration/Outgoing/AvailableStockMessageFactory.h"
#include "../../src/Integration/Outgoing/AvailableStockMessageSerializer.h"
#include "../../src/Model/ReservationRequest.h"

#include <memory>
#include <stdexcept>
#include <string>

using namespace Reservation;
using namespace ReservationDomain;
using namespace ReservationInfrastructure;

namespace
{
    std::shared_ptr<MemoryStorage> makeSeededStorage(
        const std::string& reqId = "REQ-601",
        const std::string& prodId = "PROD-601",
        int qty = 5)
    {
        auto storage = std::make_shared<MemoryStorage>();
        MemorySession session(storage);

        ReservationRequest req(
            RequestId(reqId),
            ProductId(prodId),
            DepartmentId("DEPT-601"),
            Quantity(qty));

        session.save(req);
        session.commit();
        return storage;
    }
}

TEST(InboxIdempotencyTests, AppliesFirstMessageAndIgnoresExactDuplicate)
{
    InboxRepository inbox;
    auto storage = makeSeededStorage("REQ-601", "PROD-601", 5);
    MemorySession session(storage);
    InboxProcessor processor(inbox, session);

    const auto msg = AvailableStockMessageFactory::create(
        "MSG-601", "REQ-601", "PROD-601", 10);
    const std::string json = AvailableStockMessageSerializer::serialize(msg);

    const auto first = processor.handle(json, 1);
    EXPECT_EQ(first.status, InboxHandleStatus::Applied);
    EXPECT_EQ(first.serviceResult.status, ReservationStatus::Reserved);
    EXPECT_EQ(session.getRevision(RequestId("REQ-601")), 2);
    EXPECT_TRUE(inbox.hasMessage("MSG-601"));

    // Точний повтор того самого повідомлення не створює другого ефекту
    const auto second = processor.handle(json, 1);
    EXPECT_EQ(second.status, InboxHandleStatus::Duplicate);
    EXPECT_EQ(session.getRevision(RequestId("REQ-601")), 2);
    EXPECT_EQ(inbox.getLatestRevision("REQ-601"), 1);
}

TEST(InboxIdempotencyTests, RejectsConflictingPayloadForSameMessageId)
{
    InboxRepository inbox;
    auto storage = makeSeededStorage("REQ-602", "PROD-602", 5);
    MemorySession session(storage);
    InboxProcessor processor(inbox, session);

    const auto original = AvailableStockMessageFactory::create(
        "MSG-602", "REQ-602", "PROD-602", 10);
    const std::string originalJson =
        AvailableStockMessageSerializer::serialize(original);

    EXPECT_EQ(processor.handle(originalJson, 1).status, InboxHandleStatus::Applied);
    const auto savedRecord = inbox.findByMessageId("MSG-602");
    ASSERT_TRUE(savedRecord.has_value());

    // Той самий messageId, але інша кількість
    auto conflicting = original;
    conflicting.availableQuantity = 2;
    const std::string conflictingJson =
        AvailableStockMessageSerializer::serialize(conflicting);

    EXPECT_THROW(processor.handle(conflictingJson, 1), std::runtime_error);

    // Запис в Inbox і стан заявки залишаються вихідними після першого застосування
    const auto afterRecord = inbox.findByMessageId("MSG-602");
    ASSERT_TRUE(afterRecord.has_value());
    EXPECT_EQ(afterRecord->canonicalPayload, savedRecord->canonicalPayload);
    EXPECT_EQ(session.getRevision(RequestId("REQ-602")), 2);
}

TEST(InboxIdempotencyTests, RejectsSkippedOrStaleRevision)
{
    InboxRepository inbox;
    auto storage = makeSeededStorage("REQ-603", "PROD-603", 5);
    MemorySession session(storage);
    InboxProcessor processor(inbox, session);

    // Пропущена ревізія: одразу 2 замість 1
    const auto msg = AvailableStockMessageFactory::create(
        "MSG-603", "REQ-603", "PROD-603", 10);
    const std::string json = AvailableStockMessageSerializer::serialize(msg);

    EXPECT_THROW(processor.handle(json, 2), std::runtime_error);
    EXPECT_FALSE(inbox.hasMessage("MSG-603"));
    EXPECT_EQ(session.getRevision(RequestId("REQ-603")), 1);
}

TEST(InboxIdempotencyTests, FailureBeforeCommitLeavesStateAndInboxUnchanged)
{
    InboxRepository inbox;
    auto storage = makeSeededStorage("REQ-604", "PROD-604", 5);
    MemorySession session(storage);
    InboxProcessor processor(inbox, session);

    const auto beforeReq = session.findById(RequestId("REQ-604"));
    ASSERT_TRUE(beforeReq.has_value());
    const auto statusBefore = beforeReq->getStatus();
    const long revisionBefore = session.getRevision(RequestId("REQ-604"));

    const auto msg = AvailableStockMessageFactory::create(
        "MSG-604", "REQ-604", "PROD-604", 10);
    const std::string json = AvailableStockMessageSerializer::serialize(msg);

    EXPECT_THROW(
        processor.handle(json, 1, /*failBeforeCommit=*/true),
        std::runtime_error);

    // Запис у вхідну скриньку не зафіксовано
    EXPECT_FALSE(inbox.hasMessage("MSG-604"));
    EXPECT_EQ(inbox.getLatestRevision("REQ-604"), 0);

    // Початковий статус не перетворився на Reserved
    const auto reqOpt = session.findById(RequestId("REQ-604"));
    ASSERT_TRUE(reqOpt.has_value());
    EXPECT_EQ(reqOpt->getStatus(), statusBefore);
    EXPECT_NE(reqOpt->getStatus(), ReservationStatus::Reserved);
    EXPECT_GE(session.getRevision(RequestId("REQ-604")), revisionBefore);
}