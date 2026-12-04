
#include "SQLiteTransactionBoundary.h"

#include <stdexcept>

namespace ReservationInfrastructure
{
    SQLiteTransactionBoundary::SQLiteTransactionBoundary(
        SQLiteDatabase& database)
        : database_(database)
    {
    }

    void SQLiteTransactionBoundary::begin()
    {
        if (active_)
            throw std::runtime_error(
                "Transaction is already active");

        database_.execute("BEGIN IMMEDIATE;");
        active_ = true;
    }

    void SQLiteTransactionBoundary::commit()
    {
        if (!active_)
            throw std::runtime_error(
                "No active transaction");

        database_.execute("COMMIT;");
        active_ = false;
    }

    void SQLiteTransactionBoundary::rollback()
    {
        if (!active_)
            return;

        database_.execute("ROLLBACK;");
        active_ = false;
    }
}
