
#pragma once

#include <string>

namespace ReservationApplication
{
    class IOutboxRepository
    {
    public:
        virtual ~IOutboxRepository() = default;

        virtual void add(
            const std::string& messageId,
            const std::string& messageType,
            const std::string& messageJson) = 0;
    };
}
