#pragma once

#include <string>

namespace Reservation
{
    struct AvailableStockMessage
    {
        std::string messageId;
        std::string contractVersion;
        std::string requestId;
        std::string productId;
        int availableQuantity;
        int availableQuantity = 0;
    };
}
