// лабораторна 5 - чорноус анастасія
#include "AvailableStockMessageTranslator.h"
#include "../Validation/AvailableStockMessageValidator.h"
#include <stdexcept>

namespace ReservationIntegration
{
    StockAvailabilityData AvailableStockMessageTranslator::translate(
        const Reservation::AvailableStockMessage &message)
    {
        // Спочатку перевіряємо правильність отриманого повідомлення.
        if (!Reservation::AvailableStockMessageValidator::isValid(message))
        {
            throw std::invalid_argument(
                "Cannot translate an invalid stock availability message");
        }

        // Перетворюємо рядкові ідентифікатори на об'єкти локального домену.
        ReservationDomain::RequestId requestId(message.requestId);
        ReservationDomain::ProductId productId(message.productId);

        // Перетворюємо доступну кількість на відповідний Value Object.
        ReservationDomain::AvailableQuantity availableQuantity(
            message.availableQuantity);

        return {
            requestId,
            productId,
            availableQuantity};
    }
}

// кінець завдання