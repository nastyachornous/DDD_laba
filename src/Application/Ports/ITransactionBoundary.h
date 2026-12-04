
#pragma once

namespace ReservationApplication
{
    class ITransactionBoundary
    {
    public:
        virtual ~ITransactionBoundary() = default;

        virtual void begin() = 0;
        virtual void commit() = 0;
        virtual void rollback() = 0;
    };
}
