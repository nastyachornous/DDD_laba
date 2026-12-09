
#include "ReservationProjectionRebuilder.h"

#include <unordered_map>
#include <stdexcept>
#include <utility>
namespace ReservationApplication
{
    ReservationProjectionRebuilder::ReservationProjectionRebuilder(
        const ReservationInfrastructure::MemorySession& session,
        ReservationQueueProjector& projector)
        : session_(session),
        projector_(projector)
    {
    }

    void ReservationProjectionRebuilder::rebuild()
    {
        // 1. Отримуємо підтверджені стани заявок
        const auto storage = session_.getStorage();

        if (!storage)
        {
            throw std::runtime_error(
                "Cannot rebuild projection: storage is unavailable");
        }

        // 2. Створюємо тимчасовий проєктор
        ReservationQueueProjector temporaryProjector;

        // 3. Перетворюємо кожен збережений стан на образ читання
        for (const auto& pair : *storage)
        {
            const auto& state = pair.second;

            ReservationDomain::ReservationRequest request =
                ReservationDomain::ReservationRequest::restore(
                    ReservationDomain::RequestId(state.requestId),
                    ReservationDomain::ProductId(state.productId),
                    ReservationDomain::DepartmentId(state.departmentId),
                    ReservationDomain::Quantity(state.requestedQuantity),
                    state.status,
                    state.rejectionReason
                );

            const ReservationReadModel image =
                ReservationReadModel::fromRequest(
                    request,
                    state.revision
                );

            // 4. Додаємо образ до тимчасового проєктора
            temporaryProjector.apply(image);
        }

        // 5. Формуємо нову колекцію записів
        std::unordered_map<std::string, ReservationReadModel> nextRows;

        for (const auto& image : temporaryProjector.getAllRows())
        {
            nextRows.emplace(image.requestId, image);
        }

        // 6. Замінюємо поточну проєкцію тільки після успішної побудови
        projector_.replaceAll(std::move(nextRows));
    }
}
