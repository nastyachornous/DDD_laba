
#include "AvailableStockMessageApplicationService.h"
#include "../../Integration/Translation/AvailableStockMessageTranslator.h"
#include <stdexcept>

namespace ReservationApplication
{
    AvailableStockMessageApplicationService::
        AvailableStockMessageApplicationService(
            IReservationRepository& repository,
            IUnitOfWork& unitOfWork)
        : repository(repository),
        unitOfWork(unitOfWork)
    {
    }

    MessageProcessingResult
        AvailableStockMessageApplicationService::processMessage(
            const Reservation::AvailableStockMessage& message)
    {
        // Перетворюємо зовнішнє повідомлення на локальні типи.
        auto stockData =
            ReservationIntegration::AvailableStockMessageTranslator::translate(
                message);

        // Завантажуємо заявку за її ідентифікатором.
        auto request = repository.findById(stockData.requestId);

        if (!request.has_value())
        {
            throw std::runtime_error("Reservation request not found");
        }

        try
        {
            // Перевіряємо відповідність товару заявці.
            if (!(request->getProductId() == stockData.productId))
            {
                throw std::invalid_argument(
                    "Product ID in message does not match reservation request");
            }

            // Передаємо доступну кількість у доменну модель.
            auto reservation =
                request->process(stockData.availableQuantity);

            // Якщо резервування створено, зберігаємо його.
            if (reservation.has_value())
            {
                repository.saveReservation(*reservation);
            }

            // Зберігаємо змінений стан заявки.
            repository.save(*request);

            // Підтверджуємо транзакцію.
            unitOfWork.commit();

            // Повертаємо результат обробки.
            return {
                request->getStatus(),
                reservation,
                request->getRejectionReason() };
        }
        catch (...)
        {
            // У разі помилки скасовуємо транзакцію.
            unitOfWork.rollback();
            throw;
        }
    }
}
