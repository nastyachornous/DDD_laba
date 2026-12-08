#include <gtest/gtest.h>

#include "../../src/Application/ReadModels/ReservationQueueProjector.h"
#include "../../src/Application/ReadModels/ReservationReadModel.h"
#include "../../src/Model/ReservationRequest.h"

#include <stdexcept>

using namespace ReservationApplication;
using namespace ReservationDomain;

namespace
{
    ReservationRequest makeSampleRequest(
        const std::string& reqId = "REQ-801",
        const std::string& prodId = "PROD-801",
        const std::string& deptId = "DEPT-801",
        int qty = 5)
    {
        return ReservationRequest(
            RequestId(reqId),
            ProductId(prodId),
            DepartmentId(deptId),
            Quantity(qty));
    }
}

TEST(ProjectionTests, AppliesFullImagesInRevisionOrderAndIgnoresDuplicates)
{
    ReservationQueueProjector projector;

    auto req = makeSampleRequest("REQ-801", "PROD-801", "DEPT-801", 5);
    const auto submittedImage = ReservationReadModel::fromRequest(req, 1);

    projector.apply(submittedImage);
    ASSERT_EQ(projector.size(), 1u);

    const auto row1 = projector.findByRequestId("REQ-801");
    ASSERT_TRUE(row1.has_value());
    EXPECT_EQ(row1->status, ReservationStatus::Submitted);
    EXPECT_EQ(row1->statusText, "Submitted");
    EXPECT_EQ(row1->revision, 1);

    // Виконуємо предметну команду в агрегаті та формуємо образ ревізії 2
    req.process(AvailableQuantity(10));
    const auto reservedImage = ReservationReadModel::fromRequest(req, 2);

    projector.apply(reservedImage);
    // Точний повтор того самого образу не змінює стан
    projector.apply(reservedImage);

    ASSERT_EQ(projector.size(), 1u);
    const auto row2 = projector.findByRequestId("REQ-801");
    ASSERT_TRUE(row2.has_value());
    EXPECT_EQ(row2->status, ReservationStatus::Reserved);
    EXPECT_EQ(row2->statusText, "Reserved");
    EXPECT_EQ(row2->revision, 2);
}

TEST(ProjectionTests, SkipsOlderRevisionImage)
{
    ReservationQueueProjector projector;

    auto req = makeSampleRequest("REQ-802", "PROD-802", "DEPT-802", 4);
    const auto rev1 = ReservationReadModel::fromRequest(req, 1);

    req.process(AvailableQuantity(10));
    const auto rev2 = ReservationReadModel::fromRequest(req, 2);

    projector.apply(rev2);
    // Старіша ревізія 1 має бути проігнорована
    projector.apply(rev1);

    const auto row = projector.findByRequestId("REQ-802");
    ASSERT_TRUE(row.has_value());
    EXPECT_EQ(row->revision, 2);
    EXPECT_EQ(row->status, ReservationStatus::Reserved);
}

TEST(ProjectionTests, ThrowsOnConflictingImageWithSameRevision)
{
    ReservationQueueProjector projector;

    auto req = makeSampleRequest("REQ-803", "PROD-803", "DEPT-803", 5);
    req.process(AvailableQuantity(10));
    const auto rev2 = ReservationReadModel::fromRequest(req, 2);

    projector.apply(rev2);

    // Інший вміст під тією самою ревізією 2
    auto conflicting = rev2;
    conflicting.status = ReservationStatus::Rejected;
    conflicting.statusText = "Rejected";
    conflicting.rejectionReason = "Tampered status";

    EXPECT_THROW(projector.apply(conflicting), std::runtime_error);

    // Попередній підтверджений рядок залишається без змін
    const auto row = projector.findByRequestId("REQ-803");
    ASSERT_TRUE(row.has_value());
    EXPECT_EQ(row->status, ReservationStatus::Reserved);
    EXPECT_EQ(row->rejectionReason, "");
}

TEST(ProjectionTests, CapturesRejectedStatusAndReason)
{
    ReservationQueueProjector projector;

    auto req = makeSampleRequest("REQ-804", "PROD-804", "DEPT-804", 10);
    req.process(AvailableQuantity(2)); // Недостатньо товару -> Rejected

    const auto rejectedImage = ReservationReadModel::fromRequest(req, 2);
    projector.apply(rejectedImage);

    const auto row = projector.findByRequestId("REQ-804");
    ASSERT_TRUE(row.has_value());
    EXPECT_EQ(row->status, ReservationStatus::Rejected);
    EXPECT_EQ(row->statusText, "Rejected");
    EXPECT_FALSE(row->rejectionReason.empty());
}