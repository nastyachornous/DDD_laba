#pragma once

#include "../../Model/ReservationRequest.h"

#include <string>

namespace ReservationApplication
{
    // Плоска модель читання (повний образ стану заявки без доменної поведінки)
    struct ReservationReadModel
    {
        std::string requestId;
        std::string productId;
        std::string departmentId;
        int requestedQuantity = 0;
        ReservationDomain::ReservationStatus status =
            ReservationDomain::ReservationStatus::Submitted;
        std::string statusText;
        std::string rejectionReason;
        long revision = 0;

        bool operator==(const ReservationReadModel& other) const;
        bool operator!=(const ReservationReadModel& other) const;

        static std::string statusToString(
            ReservationDomain::ReservationStatus status);

        static ReservationReadModel fromRequest(
            const ReservationDomain::ReservationRequest& request,
            long revision);
    };
}