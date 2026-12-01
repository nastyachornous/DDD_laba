#pragma once

#include "AvailableStockMessage.h"
#include <string>

namespace Reservation
{
    class AvailableStockMessageSerializer
    {
    public:
        static std::string serialize(
            const AvailableStockMessage& message);
        static AvailableStockMessage deserialize(
            const std::string& json);
    };
}
