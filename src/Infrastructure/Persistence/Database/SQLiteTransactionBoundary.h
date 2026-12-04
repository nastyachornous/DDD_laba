
#pragma once

#include "SQLiteDatabase.h"
#include "../../../Application/Ports/ITransactionBoundary.h"

namespace ReservationInfrastructure
{
    class SQLiteTransactionBoundary :
        public ReservationApplication::ITransactionBoundary
    {
    private:
        SQLiteDatabase& database_;
        bool active_ = false;

    public:
        explicit SQLiteTransactionBoundary(
            SQLiteDatabase& database);

        void begin() override;
        void commit() override;
        void rollback() override;
    };
}
