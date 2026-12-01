#include "AvailableStockMessageValidator.h"

namespace Reservation
{
    bool AvailableStockMessageValidator::isValid(
        const AvailableStockMessage& message)
    {
        if (message.messageId.empty())
            return false;

        if (message.contractVersion != "1.0")
            return false;

        if (message.requestId.empty())
            return false;

        if (message.productId.empty())
            return false;

        if (message.availableQuantity < 0)
            return false;

        return true;
    }
}