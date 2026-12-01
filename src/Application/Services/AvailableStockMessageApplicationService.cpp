// лабораторна 5 - чорноус анастасія
#include "AvailableStockMessageApplicationService.h"
#include "../../Integration/Translation/AvailableStockMessageTranslator.h"
#include <stdexcept>

namespace ReservationApplication
{
    AvailableStockMessageApplicationService::
        AvailableStockMessageApplicationService(
            IReservationRepository &repository,
            IUnitOfWork &unitOfWork)
        : repository(repository),
          unitOfWork(unitOfWork)
    {
    }

    MessageProcessingResult
    AvailableStockMessageApplicationService::processMessage(
        const Reservation::AvailableStockMessage &message)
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
            // Перевіряємо, чи відповідає товар у повідомленні заявці.
            if (!(request->getProductId() == stockData.productId))
            {
                throw std::invalid_argument(
                    "Product ID in message does not match reservation request");
            }

            // Передаємо доступну кількість у доменну модель.
            auto reservation =
                request->process(stockData.availableQuantity);

            // Зберігаємо змінений стан заявки та підтверджуємо транзакцію.
            repository.save(*request);
            unitOfWork.commit();

            // Повертаємо результат доменної обробки.
            return {
                request->getStatus(),
                reservation,
                request->getRejectionReason()};
        }
        catch (...)
        {
            // У разі технічної помилки або некоректних даних
            // скасовуємо транзакцію та передаємо помилку далі.
            unitOfWork.rollback();
            throw;
        }
    }
}

// кінець завдання