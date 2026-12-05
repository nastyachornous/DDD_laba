
#pragma once

#include <string>
#include <vector>

#include "../Database/SQLiteDatabase.h"
#include "../../../Application/Ports/IOutboxRepository.h"

namespace ReservationInfrastructure
{
    struct OutboxMessage
    {
        std::string messageId;
        std::string messageType;
        std::string messageJson;
    };

    class SQLiteOutboxRepository : public ReservationApplication::IOutboxRepository
    {
    private:
        SQLiteDatabase &database_;

    public:
        explicit SQLiteOutboxRepository(
            SQLiteDatabase &database);

        // Збереження нового повідомлення в Outbox
        void add(
            const std::string &messageId,
            const std::string &messageType,
            const std::string &messageJson) override;

        // Отримання повідомлень, які ще не доставлені
        std::vector<OutboxMessage> getPendingMessages();

        // Підтвердження успішного доставлення
        void markAsDelivered(
            const std::string &messageId);
    };
}
