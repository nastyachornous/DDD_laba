#pragma once

#include "../Outgoing/AvailableStockMessage.h"

namespace Reservation
{
    class AvailableStockMessageValidator
    {
    public:
        static bool isValid(const AvailableStockMessage& message);
    };
}