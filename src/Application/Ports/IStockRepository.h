
#pragma once

#include <string>

namespace ReservationApplication
{
    class IStockRepository
    {
    public:
        virtual ~IStockRepository() = default;

        virtual void updateStock(
            const std::string& productId,
            int quantityOnHand,
            int reservedQuantity) = 0;

        virtual int getAvailableQuantity(
            const std::string& productId) = 0;
    };
}
