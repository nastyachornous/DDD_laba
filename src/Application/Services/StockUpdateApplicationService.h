
#pragma once

#include "../Ports/IStockRepository.h"
#include "../Ports/IOutboxRepository.h"
#include "../Ports/ITransactionBoundary.h"

#include <string>

namespace ReservationApplication
{
    class StockUpdateApplicationService
    {
    private:
        IStockRepository& stockRepository_;
        IOutboxRepository& outboxRepository_;
        ITransactionBoundary& transaction_;

    public:
        StockUpdateApplicationService(
            IStockRepository& stockRepository,
            IOutboxRepository& outboxRepository,
            ITransactionBoundary& transaction);

        void updateStockAndPublish(
            const std::string& messageId,
            const std::string& requestId,
            const std::string& productId,
            int quantityOnHand,
            int reservedQuantity);
    };
}
