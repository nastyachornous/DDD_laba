
#include "ReservationReadQueryService.h"


namespace ReservationApplication
{
    ReservationReadQueryService::ReservationReadQueryService(
        const ReservationQueueProjector& projector)
        : projector_(projector)
    {
    }

    std::vector<ReservationReadModel>
        ReservationReadQueryService::getAll() const
    {
        return projector_.getAllRows();
    }

    std::vector<ReservationReadModel>
        ReservationReadQueryService::getByStatus(
            ReservationDomain::ReservationStatus status) const
    {
        const auto rows = projector_.getAllRows();
        std::vector<ReservationReadModel> result;

        for (const auto& item : rows)
        {
            if (item.status == status)
            {
                result.push_back(item);
            }
        }

        return result;
    }

    std::vector<ReservationReadModel>
        ReservationReadQueryService::getByProduct(
            const std::string& productId) const
    {
        const auto rows = projector_.getAllRows();
        std::vector<ReservationReadModel> result;

        for (const auto& item : rows)
        {
            if (item.productId == productId)
            {
                result.push_back(item);
            }
        }

        return result;
    }

    std::vector<ReservationReadModel>
        ReservationReadQueryService::getByDepartment(
            const std::string& departmentId) const
    {
        const auto rows = projector_.getAllRows();
        std::vector<ReservationReadModel> result;

        for (const auto& item : rows)
        {
            if (item.departmentId == departmentId)
            {
                result.push_back(item);
            }
        }

        return result;
    }

    std::optional<ReservationReadModel>
        ReservationReadQueryService::findByRequestId(
            const std::string& requestId) const
    {
        return projector_.findByRequestId(requestId);
    }
}
