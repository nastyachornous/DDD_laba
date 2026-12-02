// лабораторна 5 - чорноус анастасія
#ifndef AVAILABLE_STOCK_MESSAGE_APPLICATION_SERVICE_H
#define AVAILABLE_STOCK_MESSAGE_APPLICATION_SERVICE_H

#include "../Ports/IReservationRepository.h"
#include "../Ports/IUnitOfWork.h"
#include "../../Integration/Outgoing/AvailableStockMessage.h"
#include <optional>
#include <string>

namespace ReservationApplication
{
    // Результат обробки повідомлення про доступність товару.
    struct MessageProcessingResult
    {
        ReservationDomain::ReservationStatus status;
        std::optional<ReservationDomain::Reservation> reservation;
        std::string rejectionReason;
    };

    class AvailableStockMessageApplicationService
    {
    private:
        IReservationRepository &repository;
        IUnitOfWork &unitOfWork;

    public:
        AvailableStockMessageApplicationService(
            IReservationRepository &repository,
            IUnitOfWork &unitOfWork);

        MessageProcessingResult processMessage(
            const Reservation::AvailableStockMessage &message);
    };
}

// кінець завдання
#endif