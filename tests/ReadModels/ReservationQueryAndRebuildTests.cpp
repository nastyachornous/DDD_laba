
#include <gtest/gtest.h>

#include "../../src/Application/Queries/ReservationReadQueryService.h"
#include "../../src/Application/Queries/ReservationProjectionRebuilder.h"
#include "../../src/Application/ReadModels/ReservationReadModel.h"
#include "../../src/Application/ReadModels/ReservationQueueProjector.h"
#include "../../src/Infrastructure/Persistence/MemorySession.h"

using namespace ReservationApplication;
using namespace ReservationDomain;
using namespace ReservationInfrastructure;

namespace
{
    ReservationRequest makeRequest(
        const std::string& requestId,
        const std::string& productId,
        const std::string& departmentId,
        int quantity)
    {
        return ReservationRequest(
            RequestId(requestId),
            ProductId(productId),
            DepartmentId(departmentId),
            Quantity(quantity));
    }

    void seedRequest(
        MemorySession& session,
        const std::string& requestId,
        const std::string& productId,
        const std::string& departmentId,
        int quantity,
        ReservationStatus status,
        const std::string& rejectionReason,
        long revision)
    {
        session.seed({
            requestId,
            productId,
            departmentId,
            quantity,
            status,
            rejectionReason,
            revision
            });
    }
}


// 1. Отримання всіх заявок
TEST(ReservationQueryTests, ReturnsAllReadModels)
{
    ReservationQueueProjector projector;

    auto request1 = makeRequest(
        "REQ-901", "PROD-A", "DEPT-1", 5);

    auto request2 = makeRequest(
        "REQ-902", "PROD-B", "DEPT-2", 8);

    projector.apply(ReservationReadModel::fromRequest(request1, 1));
    projector.apply(ReservationReadModel::fromRequest(request2, 1));

    ReservationReadQueryService queryService(projector);

    const auto result = queryService.getAll();

    ASSERT_EQ(result.size(), 2u);
}


// 2. Фільтрація заявок за статусом
TEST(ReservationQueryTests, FiltersRequestsByStatus)
{
    ReservationQueueProjector projector;

    auto submittedRequest = makeRequest(
        "REQ-903", "PROD-A", "DEPT-1", 5);

    auto reservedRequest = makeRequest(
        "REQ-904", "PROD-B", "DEPT-2", 8);

    reservedRequest.process(AvailableQuantity(10));

    projector.apply(
        ReservationReadModel::fromRequest(submittedRequest, 1));

    projector.apply(
        ReservationReadModel::fromRequest(reservedRequest, 2));

    ReservationReadQueryService queryService(projector);

    const auto result =
        queryService.getByStatus(ReservationStatus::Reserved);

    ASSERT_EQ(result.size(), 1u);
    EXPECT_EQ(result.front().requestId, "REQ-904");
    EXPECT_EQ(result.front().status, ReservationStatus::Reserved);
}


// 3. Фільтрація заявок за товаром
TEST(ReservationQueryTests, FiltersRequestsByProduct)
{
    ReservationQueueProjector projector;

    auto request1 = makeRequest(
        "REQ-905", "PROD-A", "DEPT-1", 5);

    auto request2 = makeRequest(
        "REQ-906", "PROD-A", "DEPT-2", 7);

    auto request3 = makeRequest(
        "REQ-907", "PROD-B", "DEPT-1", 3);

    projector.apply(ReservationReadModel::fromRequest(request1, 1));
    projector.apply(ReservationReadModel::fromRequest(request2, 1));
    projector.apply(ReservationReadModel::fromRequest(request3, 1));

    ReservationReadQueryService queryService(projector);

    const auto result = queryService.getByProduct("PROD-A");

    ASSERT_EQ(result.size(), 2u);

    for (const auto& item : result)
    {
        EXPECT_EQ(item.productId, "PROD-A");
    }
}


// 4. Фільтрація заявок за відділом
TEST(ReservationQueryTests, FiltersRequestsByDepartment)
{
    ReservationQueueProjector projector;

    auto request1 = makeRequest(
        "REQ-908", "PROD-A", "DEPT-1", 5);

    auto request2 = makeRequest(
        "REQ-909", "PROD-B", "DEPT-1", 7);

    auto request3 = makeRequest(
        "REQ-910", "PROD-C", "DEPT-2", 3);

    projector.apply(ReservationReadModel::fromRequest(request1, 1));
    projector.apply(ReservationReadModel::fromRequest(request2, 1));
    projector.apply(ReservationReadModel::fromRequest(request3, 1));

    ReservationReadQueryService queryService(projector);

    const auto result = queryService.getByDepartment("DEPT-1");

    ASSERT_EQ(result.size(), 2u);

    for (const auto& item : result)
    {
        EXPECT_EQ(item.departmentId, "DEPT-1");
    }
}


// 5. Пошук заявки за ідентифікатором
TEST(ReservationQueryTests, FindsRequestById)
{
    ReservationQueueProjector projector;

    auto request = makeRequest(
        "REQ-911", "PROD-A", "DEPT-1", 5);

    projector.apply(ReservationReadModel::fromRequest(request, 1));

    ReservationReadQueryService queryService(projector);

    const auto result = queryService.findByRequestId("REQ-911");

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->requestId, "REQ-911");
    EXPECT_EQ(result->productId, "PROD-A");
}


// 6. Пошук неіснуючої заявки
TEST(ReservationQueryTests, ReturnsEmptyWhenRequestDoesNotExist)
{
    ReservationQueueProjector projector;

    ReservationReadQueryService queryService(projector);

    const auto result = queryService.findByRequestId("REQ-999");

    EXPECT_FALSE(result.has_value());
}


// 7. Перебудова проєкції з первинного сховища
TEST(ReservationRebuildTests, RebuildsProjectionFromMemorySession)
{
    MemorySession session;

    seedRequest(
        session,
        "REQ-912",
        "PROD-A",
        "DEPT-1",
        5,
        ReservationStatus::Reserved,
        "",
        2);

    seedRequest(
        session,
        "REQ-913",
        "PROD-B",
        "DEPT-2",
        10,
        ReservationStatus::Rejected,
        "Недостатня кількість товару",
        3);

    ReservationQueueProjector projector;

    ReservationProjectionRebuilder rebuilder(
        session,
        projector);

    rebuilder.rebuild();

    ASSERT_EQ(projector.size(), 2u);

    const auto reserved =
        projector.findByRequestId("REQ-912");

    ASSERT_TRUE(reserved.has_value());
    EXPECT_EQ(reserved->status, ReservationStatus::Reserved);
    EXPECT_EQ(reserved->revision, 2);

    const auto rejected =
        projector.findByRequestId("REQ-913");

    ASSERT_TRUE(rejected.has_value());
    EXPECT_EQ(rejected->status, ReservationStatus::Rejected);
    EXPECT_EQ(
        rejected->rejectionReason,
        "Недостатня кількість товару");
    EXPECT_EQ(rejected->revision, 3);
}


// 8. Перебудова повністю замінює стару проєкцію
TEST(ReservationRebuildTests, ReplacesOldProjection)
{
    MemorySession session;

    seedRequest(
        session,
        "REQ-914",
        "PROD-A",
        "DEPT-1",
        5,
        ReservationStatus::Submitted,
        "",
        1);

    ReservationQueueProjector projector;

    auto oldRequest = makeRequest(
        "REQ-OLD", "PROD-OLD", "DEPT-OLD", 2);

    projector.apply(
        ReservationReadModel::fromRequest(oldRequest, 1));

    ReservationProjectionRebuilder rebuilder(
        session,
        projector);

    rebuilder.rebuild();

    ASSERT_EQ(projector.size(), 1u);

    EXPECT_FALSE(
        projector.findByRequestId("REQ-OLD").has_value());

    EXPECT_TRUE(
        projector.findByRequestId("REQ-914").has_value());
}


// 9. Перебудова не змінює первинні дані
TEST(ReservationRebuildTests, DoesNotModifySourceAggregates)
{
    MemorySession session;

    seedRequest(
        session,
        "REQ-915",
        "PROD-A",
        "DEPT-1",
        5,
        ReservationStatus::Reserved,
        "",
        4);

    ReservationQueueProjector projector;

    ReservationProjectionRebuilder rebuilder(
        session,
        projector);

    rebuilder.rebuild();

    const auto stored = session.findById(RequestId("REQ-915"));

    ASSERT_TRUE(stored.has_value());

    EXPECT_EQ(stored->getStatus(), ReservationStatus::Reserved);
    EXPECT_EQ(
        stored->getRequestId().getValue(),
        "REQ-915");

    EXPECT_EQ(
        session.getRevision(RequestId("REQ-915")),
        4);
}

// 10. Запити не змінюють первинний агрегат
TEST(ReservationQueryTests, QueriesDoNotModifySourceAggregate)
{
    MemorySession session;

    seedRequest(
        session,
        "REQ-916",
        "PROD-A",
        "DEPT-1",
        5,
        ReservationStatus::Reserved,
        "",
        2);

    auto storedBefore =
        session.findById(RequestId("REQ-916"));

    ASSERT_TRUE(storedBefore.has_value());

    ReservationQueueProjector projector;

    projector.apply(
        ReservationReadModel::fromRequest(*storedBefore, 2));

    ReservationReadQueryService queryService(projector);

    // Виконуємо різні запити
    queryService.getAll();
    queryService.getByStatus(ReservationStatus::Reserved);
    queryService.getByProduct("PROD-A");
    queryService.getByDepartment("DEPT-1");
    queryService.findByRequestId("REQ-916");

    auto storedAfter =
        session.findById(RequestId("REQ-916"));

    ASSERT_TRUE(storedAfter.has_value());

    EXPECT_EQ(
        storedAfter->getStatus(),
        storedBefore->getStatus());

    EXPECT_EQ(
        storedAfter->getRequestId().getValue(),
        storedBefore->getRequestId().getValue());

    EXPECT_EQ(
        session.getRevision(RequestId("REQ-916")),
        2);
}
// 11. Невдала перебудова не пошкоджує стару проєкцію
TEST(ReservationRebuildTests, FailedRebuildKeepsOldProjection)
{
    MemorySession session;

    // Некоректний стан: відхилена заявка без причини відмови
    seedRequest(
        session,
        "REQ-917",
        "PROD-B",
        "DEPT-2",
        10,
        ReservationStatus::Rejected,
        "",
        3);

    ReservationQueueProjector projector;

    // Спочатку додаємо коректний старий запис
    auto oldRequest = makeRequest(
        "REQ-OLD",
        "PROD-OLD",
        "DEPT-OLD",
        2);

    projector.apply(
        ReservationReadModel::fromRequest(oldRequest, 1));

    ReservationProjectionRebuilder rebuilder(
        session,
        projector);

    // Перебудова повинна завершитися помилкою
    EXPECT_THROW(
        rebuilder.rebuild(),
        std::invalid_argument);

    // Перевіряємо, що стара проєкція залишилася
    ASSERT_EQ(projector.size(), 1u);

    EXPECT_TRUE(
        projector.findByRequestId("REQ-OLD").has_value());

    EXPECT_FALSE(
        projector.findByRequestId("REQ-917").has_value());
}