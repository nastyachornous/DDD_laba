#pragma once

#include "ReservationReadModel.h"

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace ReservationApplication
{
    class ReservationQueueProjector
    {
    public:
        ReservationQueueProjector() = default;

        // Застосовує повний образ стану заявки з перевіркою ревізії та ідемпотентності
        void apply(const ReservationReadModel& image);

        // Повертає всі поточні рядки читання (для шару Queries)
        std::vector<ReservationReadModel> getAllRows() const;

        // Пошук одного рядка за ідентифікатором заявки
        std::optional<ReservationReadModel> findByRequestId(
            const std::string& requestId) const;

        std::size_t size() const;

        // Атомарна заміна всіх рядків після побудови нового подання (для Rebuild)
        void replaceAll(
            std::unordered_map<std::string, ReservationReadModel> nextRows);

    private:
        std::unordered_map<std::string, ReservationReadModel> rows_;
    };
}