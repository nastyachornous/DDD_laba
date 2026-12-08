#include "ReservationQueueProjector.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace ReservationApplication
{
    void ReservationQueueProjector::apply(const ReservationReadModel& image)
    {
        if (image.requestId.empty())
        {
            throw std::invalid_argument("Read model image must have non-empty requestId");
        }

        if (image.revision < 0)
        {
            throw std::invalid_argument("Read model image revision cannot be negative");
        }

        const auto it = rows_.find(image.requestId);
        if (it != rows_.end())
        {
            const ReservationReadModel& current = it->second;

            // 1. Старіший повний образ пропускаємо без зміни стану читання
            if (image.revision < current.revision)
            {
                return;
            }

            // 2. Однакова ревізія: точний повтор ігноруємо, інший зміст — конфлікт
            if (image.revision == current.revision)
            {
                if (image == current)
                {
                    return;
                }
                throw std::runtime_error(
                    "Projection revision_conflict: different image for same revision");
            }
        }

        // 3. Новіший повний образ замінює поточний рядок читання
        rows_[image.requestId] = image;
    }

    std::vector<ReservationReadModel> ReservationQueueProjector::getAllRows() const
    {
        std::vector<ReservationReadModel> result;
        result.reserve(rows_.size());
        for (const auto& pair : rows_)
        {
            result.push_back(pair.second);
        }

        std::sort(
            result.begin(),
            result.end(),
            [](const ReservationReadModel& a, const ReservationReadModel& b)
            {
                return a.requestId < b.requestId;
            });

        return result;
    }

    std::optional<ReservationReadModel> ReservationQueueProjector::findByRequestId(
        const std::string& requestId) const
    {
        const auto it = rows_.find(requestId);
        if (it == rows_.end())
        {
            return std::nullopt;
        }
        return it->second;
    }

    std::size_t ReservationQueueProjector::size() const
    {
        return rows_.size();
    }

    void ReservationQueueProjector::replaceAll(
        std::unordered_map<std::string, ReservationReadModel> nextRows)
    {
        rows_ = std::move(nextRows);
    }
}