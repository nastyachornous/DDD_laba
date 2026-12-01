#include "AvailableStockMessageFactory.h"

namespace Reservation
{
    AvailableStockMessage AvailableStockMessageFactory::create(
        const std::string& messageId,
        const std::string& requestId,
        const std::string& productId,
        int availableQuantity)
    {
        AvailableStockMessage message;

        message.messageId = messageId;
        message.contractVersion = "1.0";
        message.requestId = requestId;
        message.productId = productId;
        message.availableQuantity = availableQuantity;

        return message;
    }
}