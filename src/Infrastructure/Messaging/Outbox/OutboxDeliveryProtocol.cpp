
#include "OutboxDeliveryProtocol.h"

#include <stdexcept>

namespace Reservation
{
    OutboxDeliveryProtocol::OutboxDeliveryProtocol(
        ReservationInfrastructure::SQLiteOutboxRepository &
            outboxRepository)
        : outboxRepository_(outboxRepository)
    {
    }

    DeliveryResult OutboxDeliveryProtocol::deliverNext(
        InboxProcessor &inboxProcessor,
        long revision,
        bool simulateLostAcknowledgement)
    {
        // 1. Отримуємо повідомлення, які очікують доставлення.
        const auto pendingMessages =
            outboxRepository_.getPendingMessages();

        // Якщо немає повідомлень, доставляти нічого.
        if (pendingMessages.empty())
        {
            return DeliveryResult{
                DeliveryProtocolStatus::NoPendingMessage,
                InboxHandleStatus::Applied,
                ""};
        }

        // 2. Вибираємо перше повідомлення.
        const auto &message = pendingMessages.front();

        // 3. Передаємо незмінний JSON до Inbox одержувача.
        // Inbox перевіряє messageId, вміст і ревізію.
        const InboxProcessOutcome receiverResult =
            inboxProcessor.handle(
                message.messageJson,
                revision);

        // 4. Моделюємо ситуацію, коли одержувач
        // успішно обробив повідомлення, але підтвердження
        // не дійшло назад до відправника.
        if (simulateLostAcknowledgement)
        {
            return DeliveryResult{
                DeliveryProtocolStatus::AcknowledgementLost,
                receiverResult.status,
                message.messageId};
        }

        // 5. Підтвердження отримано.
        // Тільки тепер Outbox змінює статус повідомлення.
        outboxRepository_.markAsDelivered(
            message.messageId);

        return DeliveryResult{
            DeliveryProtocolStatus::Delivered,
            receiverResult.status,
            message.messageId};
    }
}
