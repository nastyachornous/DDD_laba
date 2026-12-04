
#ifndef SQLITE_STOCK_AVAILABILITY_ADAPTER_H
#define SQLITE_STOCK_AVAILABILITY_ADAPTER_H

#include "ProductRepository.h"
#include "../../../Application/Ports/IStockAvailabilityPort.h"

namespace ReservationInfrastructure
{
    class SQLiteStockAvailabilityAdapter :
        public ReservationApplication::IStockAvailabilityPort
    {
    private:
        ProductRepository& productRepository_;

    public:
        explicit SQLiteStockAvailabilityAdapter(
            ProductRepository& productRepository);

        ReservationDomain::AvailableQuantity getAvailableQuantity(
            const ReservationDomain::ProductId& productId) override;
    };
}

#endif
