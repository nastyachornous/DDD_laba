#include "ReservationReadModel.h"

#include <stdexcept>

namespace ReservationApplication
{
    bool ReservationReadModel::operator==(const ReservationReadModel& other) const
    {
        return requestId == other.requestId &&
               productId == other.productId &&
               departmentId == other.departmentId &&
               requestedQuantity == other.requestedQuantity &&
               status == other.status &&
               statusText == other.statusText &&
               rejectionReason == other.rejectionReason &&
               revision == other.revision;
    }

    bool ReservationReadModel::operator!=(const ReservationReadModel& other) const
    {
        return !(*this == other);
    }

    std::string ReservationReadModel::statusToString(
        ReservationDomain::ReservationStatus status)
    {
        switch (status)
        {
        case ReservationDomain::ReservationStatus::Submitted:
            return "Submitted";
        case ReservationDomain::ReservationStatus::Reserved:
            return "Reserved";
        case ReservationDomain::ReservationStatus::Rejected:
            return "Rejected";
        }
        return "Unknown";
    }

    ReservationReadModel ReservationReadModel::fromRequest(
        const ReservationDomain::ReservationRequest& request,
        long revision)
    {
        if (revision < 0)
        {
            throw std::invalid_argument("Read model revision cannot be negative");
        }

        ReservationReadModel item;
        item.requestId = request.getRequestId().getValue();
        item.productId = request.getProductId().getValue();
        item.departmentId = request.getDepartmentId().getValue();
        item.requestedQuantity = request.getRequestedQuantity().getValue();
        item.status = request.getStatus();
        item.statusText = statusToString(request.getStatus());
        item.rejectionReason = request.getRejectionReason();
        item.revision = revision;
        return item;
    }
}