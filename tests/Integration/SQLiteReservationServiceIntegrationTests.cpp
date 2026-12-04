
#include <gtest/gtest.h>

#include "../../src/Model/ReservationRequest.h"
#include "../../src/Infrastructure/Persistence/Database/SQLiteDatabase.h"
#include "../../src/Infrastructure/Persistence/Database/DatabaseSchema.h"
#include "../../src/Infrastructure/Persistence/Database/ProductRepository.h"
#include "../../src/Infrastructure/Persistence/Database/SQLiteStockAvailabilityAdapter.h"
#include "../../src/Infrastructure/Persistence/SQLiteReservationSession.h"
#include "../../src/Application/Services/ReservationService.h"

using namespace ReservationDomain;
using namespace ReservationInfrastructure;
using namespace ReservationApplication;

class SQLiteReservationServiceIntegrationTests : public ::testing::Test
{
protected:
    SQLiteDatabase database{ ":memory:" };
    ProductRepository productRepository{ database };
    SQLiteReservationSession session{ database };
    SQLiteStockAvailabilityAdapter stockAdapter{ productRepository };
    ReservationService service{ session, session, stockAdapter };

    void SetUp() override
    {
        DatabaseSchema::createTables(database);
    }

    void addProduct(const std::string& id, int quantity)
    {
        Product product;
        product.productId = id;
        product.productName = "Тестовий товар";
        product.description = "Тест";
        product.quantityOnHand = quantity;
        product.reservedQuantity = 0;

        productRepository.addProduct(product);
    }

    void saveRequest(
        const std::string& requestId,
        const std::string& productId,
        int quantity)
    {
        auto request = ReservationRequest::restore(
            RequestId(requestId),
            ProductId(productId),
            DepartmentId("DEPT-TEST"),
            Quantity(quantity),
            ReservationStatus::Submitted,
            "");

        session.save(request);
        session.commit();
    }
};

TEST_F(SQLiteReservationServiceIntegrationTests, ReservesWhenStockIsAvailable)
{
    addProduct("PROD-1", 20);
    saveRequest("REQ-1", "PROD-1", 5);

    auto result = service.processRequest(RequestId("REQ-1"));

    EXPECT_EQ(result.status, ReservationStatus::Reserved);
    EXPECT_TRUE(result.reservation.has_value());
}

TEST_F(SQLiteReservationServiceIntegrationTests, RejectsWhenStockIsInsufficient)
{
    addProduct("PROD-2", 3);
    saveRequest("REQ-2", "PROD-2", 5);

    auto result = service.processRequest(RequestId("REQ-2"));

    EXPECT_EQ(result.status, ReservationStatus::Rejected);
    EXPECT_FALSE(result.reservation.has_value());
    EXPECT_FALSE(result.rejectionReason.empty());
}
