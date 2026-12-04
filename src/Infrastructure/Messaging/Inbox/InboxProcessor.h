#pragma once

#include "../../../Application/Services/AvailableStockMessageApplicationService.h"
#include "../../Persistence/MemorySession.h"
#include "InboxRepository.h"

#include <string>

namespace Reservation
{
    struct InboxProcessOutcome
    {
        InboxHandleStatus status = InboxHandleStatus::Applied;
        ReservationApplication::MessageProcessingResult serviceResult{};
    };

    class InboxProcessor
    {
    public:
        InboxProcessor(
            InboxRepository& inboxRepository,
            ReservationInfrastructure::MemorySession& session);

        static std::string canonicalizeJson(const std::string& rawJson);

        InboxProcessOutcome handle(
            const std::string& messageJson,
            long revision,
            bool failBeforeCommit = false);

    private:
        InboxRepository& inboxRepository_;
        ReservationInfrastructure::MemorySession& session_;
    };
}