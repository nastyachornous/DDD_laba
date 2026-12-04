
#include <gtest/gtest.h>

#include "../../src/Infrastructure/Persistence/Database/SQLiteDatabase.h"
#include "../../src/Infrastructure/Persistence/Database/DatabaseSchema.h"
#include "../../src/Infrastructure/Persistence/Database/ProductRepository.h"
#include "../../src/Infrastructure/Persistence/Database/SQLiteStockAvailabilityAdapter.h"

using namespace ReservationInfrastructure;

class SQLiteStockAvailabilityAdapterTests : public ::testing::Test
{
protected:
    SQLiteDatabase database{ ":memory:" };
    ProductRepository productRepository{ database };
    SQLiteStockAvailabilityAdapter adapter{ productRepository };

    void SetUp() override
    {
        DatabaseSchema::createTables(database);
    }

    void addProduct(int quantityOnHand, int reservedQuantity)
    {
        Product product;
        product.productId = "PROD-TEST";
        product.productName = "Тестовий товар";
        product.description = "Тест";
        product.quantityOnHand = quantityOnHand;
        product.reservedQuantity = reservedQuantity;

        productRepository.addProduct(product);
    }
};

TEST_F(SQLiteStockAvailabilityAdapterTests, ReturnsAvailableQuantity)
{
    addProduct(20, 5);

    auto result = adapter.getAvailableQuantity(
        ReservationDomain::ProductId("PROD-TEST"));

    EXPECT_EQ(result.getValue(), 15);
}

TEST_F(SQLiteStockAvailabilityAdapterTests, ReturnsZeroWhenAllStockIsReserved)
{
    addProduct(10, 10);

    auto result = adapter.getAvailableQuantity(
        ReservationDomain::ProductId("PROD-TEST"));

    EXPECT_EQ(result.getValue(), 0);
}
