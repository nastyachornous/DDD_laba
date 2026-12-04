
#include <gtest/gtest.h>

#include "../../src/Infrastructure/Persistence/Database/SQLiteDatabase.h"
#include "../../src/Infrastructure/Persistence/Database/DatabaseSchema.h"
#include "../../src/Infrastructure/Persistence/Database/ProductRepository.h"
#include "../../src/Infrastructure/Persistence/SQLiteReservationSession.h"

#include "../../src/Model/ReservationRequest.h"

#include <string>

using namespace ReservationDomain;
using namespace ReservationInfrastructure;

namespace
{
    class SQLiteReservationSessionTests : public ::testing::Test
    {
    protected:
        SQLiteDatabase database{ ":memory:" };
        SQLiteReservationSession session{ database };

        void SetUp() override
        {
            DatabaseSchema::createTables(database);

            ProductRepository products(database);

            Product product;
            product.productId = "PROD-TEST";
            product.productName = "Гальмівні колодки";
            product.description = "Запчастина для ремонту";
            product.quantityOnHand = 20;
            product.reservedQuantity = 0;

            products.addProduct(product);
        }

        ReservationRequest createRequest(
            const std::string& requestId = "REQ-TEST",
            ReservationStatus status = ReservationStatus::Submitted,
            const std::string& rejectionReason = "")
        {
            return ReservationRequest::restore(
                RequestId(requestId),
                ProductId("PROD-TEST"),
                DepartmentId("DEPT-REPAIR"),
                Quantity(5),
                status,
                rejectionReason);
        }
    };
}

TEST_F(SQLiteReservationSessionTests, SavesAndFindsReservationRequest)
{
    auto request = createRequest();

    session.save(request);
    session.commit();

    auto result = session.findById(RequestId("REQ-TEST"));

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->getRequestId().getValue(), "REQ-TEST");
    EXPECT_EQ(result->getProductId().getValue(), "PROD-TEST");
    EXPECT_EQ(result->getDepartmentId().getValue(), "DEPT-REPAIR");
    EXPECT_EQ(result->getRequestedQuantity().getValue(), 5);
    EXPECT_EQ(result->getStatus(), ReservationStatus::Submitted);
}

TEST_F(SQLiteReservationSessionTests, SavesReservedStatus)
{
    auto request = createRequest(
        "REQ-RESERVED",
        ReservationStatus::Reserved);

    session.save(request);
    session.commit();

    auto result = session.findById(RequestId("REQ-RESERVED"));

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->getStatus(), ReservationStatus::Reserved);
    EXPECT_TRUE(result->getRejectionReason().empty());
}

TEST_F(SQLiteReservationSessionTests, SavesRejectedStatusAndReason)
{
    const std::string reason = "Недостатньо запчастин";

    auto request = createRequest(
        "REQ-REJECTED",
        ReservationStatus::Rejected,
        reason);

    session.save(request);
    session.commit();

    auto result = session.findById(RequestId("REQ-REJECTED"));

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->getStatus(), ReservationStatus::Rejected);
    EXPECT_EQ(result->getRejectionReason(), reason);
}

TEST_F(SQLiteReservationSessionTests, ReturnsEmptyForUnknownRequest)
{
    auto result = session.findById(RequestId("UNKNOWN"));

    EXPECT_FALSE(result.has_value());
}

TEST_F(SQLiteReservationSessionTests, RollbackCancelsSavedRequest)
{
    auto request = createRequest("REQ-ROLLBACK");

    session.save(request);
    session.rollback();

    auto result = session.findById(RequestId("REQ-ROLLBACK"));

    EXPECT_FALSE(result.has_value());
}
