#include "AvailableStockMessageSerializer.h"
#include <nlohmann/json.hpp>

namespace Reservation
{
    std::string AvailableStockMessageSerializer::serialize(
        const AvailableStockMessage& message)
    {
        nlohmann::json jsonMessage;

        jsonMessage["messageId"] = message.messageId;
        jsonMessage["contractVersion"] = message.contractVersion;
        jsonMessage["requestId"] = message.requestId;
        jsonMessage["productId"] = message.productId;
        jsonMessage["availableQuantity"] = message.availableQuantity;

        return jsonMessage.dump(4);
    }
}