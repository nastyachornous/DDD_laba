#pragma once

#include "AvailableStockMessage.h"

namespace Reservation
{
    class AvailableStockMessageFactory
    {
    public:
        static AvailableStockMessage create(
            const std::string& messageId,
            const std::string& requestId,
            const std::string& productId,
            int availableQuantity);
    };
}