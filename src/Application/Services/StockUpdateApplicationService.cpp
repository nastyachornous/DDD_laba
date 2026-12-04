
#include "StockUpdateApplicationService.h"

#include "../../Integration/Outgoing/AvailableStockMessageFactory.h"
#include "../../Integration/Outgoing/AvailableStockMessageSerializer.h"

#include <stdexcept>

namespace ReservationApplication
{
    StockUpdateApplicationService::StockUpdateApplicationService(
        IStockRepository& stockRepository,
        IOutboxRepository& outboxRepository,
        ITransactionBoundary& transaction)
        : stockRepository_(stockRepository),
        outboxRepository_(outboxRepository),
        transaction_(transaction)
    {
    }

    void StockUpdateApplicationService::updateStockAndPublish(
        const std::string& messageId,
        const std::string& requestId,
        const std::string& productId,
        int quantityOnHand,
        int reservedQuantity)
    {
        if (messageId.empty() ||
            requestId.empty() ||
            productId.empty())
        {
            throw std::invalid_argument(
                "Message ID, request ID and product ID are required");
        }

        if (quantityOnHand < 0 ||
            reservedQuantity < 0 ||
            reservedQuantity > quantityOnHand)
        {
            throw std::invalid_argument(
                "Invalid stock quantities");
        }

        transaction_.begin();

        try
        {
            // 1. Змінюємо стан складських залишків.
            stockRepository_.updateStock(
                productId,
                quantityOnHand,
                reservedQuantity);

            // 2. Отримуємо нову доступну кількість.
            const int availableQuantity =
                stockRepository_.getAvailableQuantity(productId);

            // 3. Формуємо повідомлення.
            const auto message =
                Reservation::AvailableStockMessageFactory::create(
                    messageId,
                    requestId,
                    productId,
                    availableQuantity);

            // 4. Серіалізуємо повідомлення у JSON.
            const std::string messageJson =
                Reservation::AvailableStockMessageSerializer::serialize(
                    message);

            // 5. Зберігаємо повідомлення в Outbox.
            outboxRepository_.add(
                messageId,
                "AvailableStockMessage",
                messageJson);

            // 6. Фіксуємо обидві зміни однією транзакцією.
            transaction_.commit();
        }
        catch (...)
        {
            // Якщо будь-який крок завершився помилкою,
            // скасовуємо і зміну залишків, і запис Outbox.
            transaction_.rollback();
            throw;
        }
    }
}
