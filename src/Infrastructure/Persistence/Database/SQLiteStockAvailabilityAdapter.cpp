
#include "SQLiteStockAvailabilityAdapter.h"

namespace ReservationInfrastructure
{
    SQLiteStockAvailabilityAdapter::SQLiteStockAvailabilityAdapter(
        ProductRepository& productRepository)
        : productRepository_(productRepository)
    {
    }

    ReservationDomain::AvailableQuantity
        SQLiteStockAvailabilityAdapter::getAvailableQuantity(
            const ReservationDomain::ProductId& productId)
    {
        const int available =
            productRepository_.getAvailableQuantity(productId.getValue());

        return ReservationDomain::AvailableQuantity(available);
    }
}
