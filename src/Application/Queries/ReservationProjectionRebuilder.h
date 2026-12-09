
#pragma once

#include "../ReadModels/ReservationQueueProjector.h"
#include "../../Infrastructure/Persistence/MemorySession.h"

namespace ReservationApplication
{
    class ReservationProjectionRebuilder
    {
    private:
        const ReservationInfrastructure::MemorySession& session_;
        ReservationQueueProjector& projector_;

    public:
        ReservationProjectionRebuilder(
            const ReservationInfrastructure::MemorySession& session,
            ReservationQueueProjector& projector);

        void rebuild();
    };
}
