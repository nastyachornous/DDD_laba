
#pragma once

#include "../ReadModels/ReservationQueueProjector.h"

#include <optional>
#include <string>
#include <vector>

namespace ReservationApplication
{
    class ReservationReadQueryService
    {
    private:
        const ReservationQueueProjector& projector_;

    public:
        explicit ReservationReadQueryService(
            const ReservationQueueProjector& projector);

        // Отримати всі записи читання
        std::vector<ReservationReadModel> getAll() const;

        // Отримати заявки за статусом
        std::vector<ReservationReadModel> getByStatus(
            ReservationDomain::ReservationStatus status) const;

        // Отримати заявки за товаром
        std::vector<ReservationReadModel> getByProduct(
            const std::string& productId) const;

        // Отримати заявки за відділом
        std::vector<ReservationReadModel> getByDepartment(
            const std::string& departmentId) const;

        // Знайти конкретну заявку за ідентифікатором
        std::optional<ReservationReadModel> findByRequestId(
            const std::string& requestId) const;
    };
}
