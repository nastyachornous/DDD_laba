
#include "AvailableStockMessageSerializer.h"
#include "../Validation/AvailableStockMessageValidator.h"

#include <nlohmann/json.hpp>
#include <stdexcept>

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

    AvailableStockMessage AvailableStockMessageSerializer::deserialize(
        const std::string& json)
    {
        // Перетворюємо JSON-текст на об'єкт JSON.
        const nlohmann::json jsonMessage =
            nlohmann::json::parse(json);

        // Перевіряємо, що JSON містить об'єкт.
        if (!jsonMessage.is_object())
        {
            throw std::invalid_argument(
                "Message must be a JSON object");
        }

        // Перевіряємо наявність усіх обов'язкових полів.
        if (!jsonMessage.contains("messageId") ||
            !jsonMessage.contains("contractVersion") ||
            !jsonMessage.contains("requestId") ||
            !jsonMessage.contains("productId") ||
            !jsonMessage.contains("availableQuantity"))
        {
            throw std::invalid_argument(
                "Message does not contain all required fields");
        }

        // Перевіряємо типи даних.
        if (!jsonMessage["messageId"].is_string() ||
            !jsonMessage["contractVersion"].is_string() ||
            !jsonMessage["requestId"].is_string() ||
            !jsonMessage["productId"].is_string() ||
            !jsonMessage["availableQuantity"].is_number_integer())
        {
            throw std::invalid_argument(
                "Message contains fields with invalid types");
        }

        AvailableStockMessage message;

        try
        {
            message.messageId =
                jsonMessage["messageId"].get<std::string>();

            message.contractVersion =
                jsonMessage["contractVersion"].get<std::string>();

            message.requestId =
                jsonMessage["requestId"].get<std::string>();

            message.productId =
                jsonMessage["productId"].get<std::string>();

            message.availableQuantity =
                jsonMessage["availableQuantity"].get<int>();
        }
        catch (const nlohmann::json::exception&)
        {
            throw std::invalid_argument(
                "Message contains a value outside the supported range");
        }

        // Перевіряємо відповідність контракту.
        if (!AvailableStockMessageValidator::isValid(message))
        {
            throw std::invalid_argument(
                "Message does not satisfy the contract");
        }

        return message;
    }
}
