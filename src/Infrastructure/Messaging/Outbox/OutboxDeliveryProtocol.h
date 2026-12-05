
#pragma once

#include "../Inbox/InboxProcessor.h"
#include "../../Persistence/Messages/SQLiteOutboxRepository.h"

#include <string>

namespace Reservation
{
    enum class DeliveryProtocolStatus
    {
        NoPendingMessage,
        Delivered,
        AcknowledgementLost
    };

    struct DeliveryResult
    {
        DeliveryProtocolStatus status =
            DeliveryProtocolStatus::NoPendingMessage;

        InboxHandleStatus inboxStatus =
            InboxHandleStatus::Applied;

        std::string messageId;
    };

    class OutboxDeliveryProtocol
    {
    private:
        ReservationInfrastructure::SQLiteOutboxRepository &
            outboxRepository_;

    public:
        explicit OutboxDeliveryProtocol(
            ReservationInfrastructure::SQLiteOutboxRepository &
                outboxRepository);

        // Доставляє одне повідомлення з Outbox до Inbox.
        // revision передається одержувачу для перевірки порядку.
        // simulateLostAcknowledgement моделює втрату підтвердження.
        DeliveryResult deliverNext(
            InboxProcessor &inboxProcessor,
            long revision,
            bool simulateLostAcknowledgement = false);
    };
}
