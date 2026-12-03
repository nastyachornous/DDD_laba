
#ifndef SQLITE_RESERVATION_SESSION_H
#define SQLITE_RESERVATION_SESSION_H

#include "Database/SQLiteDatabase.h"
#include "../../Application/Ports/IReservationRepository.h"
#include "../../Application/Ports/IUnitOfWork.h"

namespace ReservationInfrastructure
{
    class SQLiteReservationSession :
        public ReservationApplication::IReservationRepository,
        public ReservationApplication::IUnitOfWork
    {
    private:
        SQLiteDatabase& database_;
        bool transactionActive_ = false;

        void beginTransaction();

    public:
        explicit SQLiteReservationSession(SQLiteDatabase& database);

        std::optional<ReservationDomain::ReservationRequest>
            findById(const ReservationDomain::RequestId& requestId) override;

        void save(
            const ReservationDomain::ReservationRequest& request) override;

        void saveReservation(
            const ReservationDomain::Reservation& reservation) override;

        void commit() override;
        void rollback() override;
    };
}

#endif
