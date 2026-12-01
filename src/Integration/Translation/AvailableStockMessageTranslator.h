// лабораторна 5 - чорноус анастасія
#ifndef AVAILABLE_STOCK_MESSAGE_TRANSLATOR_H
#define AVAILABLE_STOCK_MESSAGE_TRANSLATOR_H

#include "../Outgoing/AvailableStockMessage.h"
#include "../../Model/ValueObjects.h"

namespace ReservationIntegration
{
    // Локальна структура з типами нашого домену.
    struct StockAvailabilityData
    {
        ReservationDomain::RequestId requestId;
        ReservationDomain::ProductId productId;
        ReservationDomain::AvailableQuantity availableQuantity;
    };

    // Перетворює зовнішнє повідомлення на локальні типи.
    class AvailableStockMessageTranslator
    {
    public:
        static StockAvailabilityData translate(
            const Reservation::AvailableStockMessage &message);
    };
}

// кінець завдання
#endif