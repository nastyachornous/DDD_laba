#include <gtest/gtest.h>

#include "../../src/Application/Services/AvailableStockMessageApplicationService.h"
#include "../../src/Infrastructure/Persistence/MemorySession.h"
#include "../../src/Infrastructure/Persistence/Messages/MessageDeduplicationGuard.h"
#include "../../src/Integration/Outgoing/AvailableStockMessageFactory.h"
#include "../../src/Integration/Outgoing/AvailableStockMessageSerializer.h"
#include "../../src/Integration/Translation/AvailableStockMessageTranslator.h"
#include "../../src/Model/ReservationRequest.h"

#include <nlohmann/json.hpp>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>

using namespace Reservation;
using namespace ReservationApplication;
using namespace ReservationDomain;
using namespace ReservationInfrastructure;

namespace
{
    ReservationRequest makePendingRequest(
        const std::string& reqId = "REQ-700",
        const std::string& prodId = "PROD-700",
        const std::string& deptId = "DEPT-700",
        int qty = 5)
    {
        return ReservationRequest(
            RequestId(reqId),
            ProductId(prodId),
            DepartmentId(deptId),
            Quantity(qty));
    }
}

TEST(MessageDeduplicationGuardTests, DetectsExactDuplicateMessage)
{
    MessageDeduplicationGuard guard;

    const auto msg = AvailableStockMessageFactory::create(
        "MSG-701", "REQ-701", "PROD-701", 12);
    const std::string jsonPretty = AvailableStockMessageSerializer::serialize(msg);

    const std::string firstCanonical =
        MessageDeduplicationGuard::canonicalizeJson(jsonPretty);

    EXPECT_EQ(
        guard.recordOrVerify(msg.messageId, jsonPretty),
        DuplicateCheckResult::FirstSeen);

    const std::string jsonCompact =
        R"({"availableQuantity":12,"contractVersion":"1.0","messageId":"MSG-701","productId":"PROD-701","requestId":"REQ-701"})";

    EXPECT_EQ(
        guard.recordOrVerify(msg.messageId, jsonCompact),
        DuplicateCheckResult::ExactDuplicate);

    EXPECT_EQ(guard.getStoredCanonicalPayload(msg.messageId), firstCanonical);
}

TEST(MessageDeduplicationGuardTests, ThrowsOnConflictAndKeepsOriginalPayload)
{
    MessageDeduplicationGuard guard;

    const auto originalMsg = AvailableStockMessageFactory::create(
        "MSG-702", "REQ-702", "PROD-702", 10);
    const std::string originalJson =
        AvailableStockMessageSerializer::serialize(originalMsg);
    const std::string originalCanonical =
        MessageDeduplicationGuard::canonicalizeJson(originalJson);

    EXPECT_EQ(
        guard.recordOrVerify(originalMsg.messageId, originalJson),
        DuplicateCheckResult::FirstSeen);

    auto conflictingMsg = originalMsg;
    conflictingMsg.availableQuantity = 99;
    const std::string conflictingJson =
        AvailableStockMessageSerializer::serialize(conflictingMsg);

    EXPECT_THROW(
        guard.recordOrVerify(conflictingMsg.messageId, conflictingJson),
        std::runtime_error);

    EXPECT_EQ(
        guard.getStoredCanonicalPayload(originalMsg.messageId),
        originalCanonical);
}

TEST(MessageRepeatAndIntegrationTests, StateRemainsUnchangedAfterRejection)
{
    auto storage = std::make_shared<MemoryStorage>();
    MemorySession session(storage);

    const auto req = makePendingRequest("REQ-703", "PROD-703", "DEPT-703", 5);
    session.save(req);
    session.commit();

    const auto beforeOpt = session.findById(RequestId("REQ-703"));
    ASSERT_TRUE(beforeOpt.has_value());
    const auto statusBefore = beforeOpt->getStatus();
    const long revisionBefore = session.getRevision(RequestId("REQ-703"));

    AvailableStockMessageApplicationService service(session, session);

    AvailableStockMessage invalidMsg{
        "MSG-703-BAD",
        "9.9",
        "REQ-703",
        "PROD-703",
        10};

    EXPECT_THROW(
        service.processMessage(invalidMsg),
        std::invalid_argument);

    const auto afterOpt = session.findById(RequestId("REQ-703"));
    ASSERT_TRUE(afterOpt.has_value());
    EXPECT_EQ(afterOpt->getStatus(), statusBefore);
    EXPECT_EQ(session.getRevision(RequestId("REQ-703")), revisionBefore);
}

TEST(MessageRepeatAndIntegrationTests, FullEndToEndFlowWithSqliteAndMemorySession)
{
    const std::string dbPath = "lab5_participant3_repeat_test.db";
    std::remove(dbPath.c_str());

    auto msgRepo = std::make_shared<OutgoingMessageRepository>(dbPath);
    msgRepo->initialize();
    MessageDeduplicationGuard guard(msgRepo);

    auto storage = std::make_shared<MemoryStorage>();
    MemorySession session(storage);

    const auto req = makePendingRequest("REQ-704", "PROD-704", "DEPT-704", 4);
    session.save(req);
    session.commit();

    const auto msg = AvailableStockMessageFactory::create(
        "MSG-704", "REQ-704", "PROD-704", 8);
    const std::string json = AvailableStockMessageSerializer::serialize(msg);

    EXPECT_EQ(
        guard.recordOrVerify(msg.messageId, json),
        DuplicateCheckResult::FirstSeen);

    const auto parsed = AvailableStockMessageSerializer::deserialize(json);
    AvailableStockMessageApplicationService service(session, session);
    const auto res = service.processMessage(parsed);

    EXPECT_EQ(res.status, ReservationStatus::Reserved);
    EXPECT_EQ(session.getRevision(RequestId("REQ-704")), 2);

    EXPECT_EQ(
        guard.recordOrVerify(msg.messageId, json),
        DuplicateCheckResult::ExactDuplicate);

    auto alteredMsg = msg;
    alteredMsg.availableQuantity = 1;
    const std::string alteredJson =
        AvailableStockMessageSerializer::serialize(alteredMsg);

    EXPECT_THROW(
        guard.recordOrVerify(alteredMsg.messageId, alteredJson),
        std::runtime_error);

    const auto finalReq = session.findById(RequestId("REQ-704"));
    ASSERT_TRUE(finalReq.has_value());
    EXPECT_EQ(finalReq->getStatus(), ReservationStatus::Reserved);
    EXPECT_EQ(session.getRevision(RequestId("REQ-704")), 2);

    std::remove(dbPath.c_str());
}