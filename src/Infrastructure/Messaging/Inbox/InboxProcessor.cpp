#include "InboxProcessor.h"

#include "../../../Integration/Outgoing/AvailableStockMessageSerializer.h"
#include "../../../Integration/Validation/AvailableStockMessageValidator.h"

#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>

namespace Reservation
{
    InboxProcessor::InboxProcessor(
        InboxRepository& inboxRepository,
        ReservationInfrastructure::MemorySession& session)
        : inboxRepository_(inboxRepository),
          session_(session)
    {
    }

    std::string InboxProcessor::canonicalizeJson(const std::string& rawJson)
    {
        const auto parsed = nlohmann::json::parse(rawJson);
        return parsed.dump();
    }

    InboxProcessOutcome InboxProcessor::handle(
        const std::string& messageJson,
        long revision,
        bool failBeforeCommit)
    {
        const AvailableStockMessage message =
            AvailableStockMessageSerializer::deserialize(messageJson);

        if (!AvailableStockMessageValidator::isValid(message) ||
            message.messageId.empty() ||
            message.requestId.empty() ||
            message.productId.empty())
        {
            throw std::invalid_argument("Invalid incoming stock message");
        }

        if (revision <= 0)
        {
            throw std::invalid_argument("Message revision must be positive");
        }

        const std::string canonical = canonicalizeJson(messageJson);

        // 1. Перевірка за messageId: точний повтор або конфлікт змісту
        if (const auto existing = inboxRepository_.findByMessageId(message.messageId);
            existing.has_value())
        {
            if (existing->canonicalPayload == canonical && existing->revision == revision)
            {
                return InboxProcessOutcome{InboxHandleStatus::Duplicate, {}};
            }

            throw std::runtime_error(
                "Inbox conflict: messageId already exists with different payload or revision");
        }

        // 2. Перевірка ревізії по requestId (захист від пропусків або застарілих ревізій)
        const long latestRevision = inboxRepository_.getLatestRevision(message.requestId);
        const long expectedRevision = latestRevision + 1;

        if (revision != expectedRevision)
        {
            throw std::runtime_error(
                "Inbox revision mismatch: expected " + std::to_string(expectedRevision) +
                ", got " + std::to_string(revision));
        }

        // Зберігаємо початковий стан заявки до спроби обробки/фіксації
        const ReservationDomain::RequestId reqId(message.requestId);
        const auto originalRequestOpt = session_.findById(reqId);
        const long originalRevision = session_.getRevision(reqId);

        auto restoreBeforeCommitState = [&]()
        {
            session_.rollback();
            if (originalRequestOpt.has_value())
            {
                session_.save(*originalRequestOpt);
                session_.commit();
            }
            (void)originalRevision;
        };

        auto nextInboxRecords = inboxRepository_.cloneRecords();
        auto nextLatestRevisions = inboxRepository_.cloneLatestRevisions();

        ReservationApplication::AvailableStockMessageApplicationService service(
            session_, session_);

        ReservationApplication::MessageProcessingResult serviceResult{};

        try
        {
            serviceResult = service.processMessage(message);
        }
        catch (...)
        {
            restoreBeforeCommitState();
            throw;
        }

        // 3. Імітація збою до фіксації: відкочуємо зміни і нічого не записуємо в Inbox
        if (failBeforeCommit)
        {
            restoreBeforeCommitState();
            throw std::runtime_error("Simulated failure before commit");
        }

        nextInboxRecords[message.messageId] = InboxRecord{
            message.messageId,
            message.requestId,
            revision,
            canonical};
        nextLatestRevisions[message.requestId] = revision;

        // 4. Локальна фіксація змін заявки та запису Inbox
        session_.commit();
        inboxRepository_.applySnapshot(
            std::move(nextInboxRecords),
            std::move(nextLatestRevisions));

        return InboxProcessOutcome{InboxHandleStatus::Applied, serviceResult};
    }
}