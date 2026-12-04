
#pragma once

#include <string>

#include "../Database/SQLiteDatabase.h"
#include "../../../Application/Ports/IOutboxRepository.h"

namespace ReservationInfrastructure
{
    class SQLiteOutboxRepository :
        public ReservationApplication::IOutboxRepository
    {
    private:
        SQLiteDatabase& database_;

    public:
        explicit SQLiteOutboxRepository(
            SQLiteDatabase& database);

        void add(
            const std::string& messageId,
            const std::string& messageType,
            const std::string& messageJson) override;
    };
}
