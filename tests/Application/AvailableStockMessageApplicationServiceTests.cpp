
// лабораторна 5 - чорноус анастасія

#include <gtest/gtest.h>
#include "../../src/Application/Services/AvailableStockMessageApplicationService.h"
#include "../../src/Integration/Translation/AvailableStockMessageTranslator.h"
#include "../../src/Model/ReservationRequest.h"
#include <optional>
#include <string>
#include <stdexcept>

using namespace ReservationDomain;
using namespace ReservationApplication;

class TestReservationRepository : public IReservationRepository
{
private:
    std::optional<ReservationRequest> request;

public:
    std::optional<ReservationDomain::Reservation> savedReservation;
    explicit TestReservationRepository(
        const ReservationRequest& initialRequest)
        : request(initialRequest)
    {
    }

    std::optional<ReservationRequest> findById(
        const RequestId& id) override
    {
        return request;
    }

    void clear()
    {
        request.reset();
    }

    void save(const ReservationRequest& updatedRequest) override
    {
        request = updatedRequest;
    }
    void saveReservation(
        const ReservationDomain::Reservation& reservation) override
    {
        savedReservation = reservation;
    }
};
// Тестова реалізація Unit of Work.
class TestUnitOfWork : public IUnitOfWork
{
public:
    bool commitCalled = false;
    bool rollbackCalled = false;

    void commit() override
    {
        commitCalled = true;
    }

    void rollback() override
    {
        rollbackCalled = true;
    }
};

// Створюємо тестову заявку.
ReservationRequest createTestRequest()
{
    return ReservationRequest(
        RequestId("REQ-500"),
        ProductId("PROD-500"),
        DepartmentId("DEPT-500"),
        Quantity(5));
}

// Створюємо тестове повідомлення.
::Reservation::AvailableStockMessage createTestMessage(
    int availableQuantity = 10)
{
    return {
        "MSG-500",
        "1.0",
        "REQ-500",
        "PROD-500",
        availableQuantity};
}

// Перевірка успішного перетворення повідомлення.
TEST(AvailableStockMessageTranslatorTests, TranslatesValidMessage)
{
    auto message = createTestMessage();

    auto result =
        ReservationIntegration::AvailableStockMessageTranslator::translate(
            message);

    EXPECT_EQ(result.requestId, RequestId("REQ-500"));
    EXPECT_EQ(result.productId, ProductId("PROD-500"));
    EXPECT_EQ(result.availableQuantity, AvailableQuantity(10));
}

// Перевірка перетворення повідомлення з нульовою кількістю.
TEST(AvailableStockMessageTranslatorTests, TranslatesZeroQuantity)
{
    auto message = createTestMessage(0);

    auto result =
        ReservationIntegration::AvailableStockMessageTranslator::translate(
            message);

    EXPECT_EQ(result.availableQuantity, AvailableQuantity(0));
}

// Перевірка повідомлення з непідтримуваною версією контракту.
TEST(AvailableStockMessageTranslatorTests, RejectsUnsupportedVersion)
{
    auto message = createTestMessage();
    message.contractVersion = "2.0";

    EXPECT_THROW(
        ReservationIntegration::AvailableStockMessageTranslator::translate(
            message),
        std::invalid_argument);
}

// Перевірка повідомлення з від'ємною кількістю.
TEST(AvailableStockMessageTranslatorTests, RejectsNegativeQuantity)
{
    auto message = createTestMessage(-1);

    EXPECT_THROW(
        ReservationIntegration::AvailableStockMessageTranslator::translate(
            message),
        std::invalid_argument);
}

// Перевірка порожнього ідентифікатора заявки.
TEST(AvailableStockMessageTranslatorTests, RejectsEmptyRequestId)
{
    auto message = createTestMessage();
    message.requestId = "";

    EXPECT_THROW(
        ReservationIntegration::AvailableStockMessageTranslator::translate(
            message),
        std::invalid_argument);
}

// Перевірка ідентифікатора заявки, який містить лише пробіли.
TEST(AvailableStockMessageTranslatorTests, RejectsWhitespaceRequestId)
{
    auto message = createTestMessage();
    message.requestId = "   ";

    EXPECT_THROW(
        ReservationIntegration::AvailableStockMessageTranslator::translate(
            message),
        std::invalid_argument);
}

// Успішне резервування, якщо товару достатньо.
TEST(AvailableStockMessageApplicationServiceTests, ReservesWhenStockIsEnough)
{
    auto request = createTestRequest();
    TestReservationRepository repository(request);
    TestUnitOfWork unitOfWork;

    AvailableStockMessageApplicationService service(
        repository, unitOfWork);

    auto result = service.processMessage(createTestMessage(10));

    EXPECT_EQ(result.status, ReservationStatus::Reserved);
    EXPECT_TRUE(result.reservation.has_value());
    EXPECT_TRUE(unitOfWork.commitCalled);
    EXPECT_FALSE(unitOfWork.rollbackCalled);
}

// Предметна відмова, якщо доступної кількості недостатньо.
TEST(AvailableStockMessageApplicationServiceTests, RejectsWhenStockIsInsufficient)
{
    auto request = createTestRequest();
    TestReservationRepository repository(request);
    TestUnitOfWork unitOfWork;

    AvailableStockMessageApplicationService service(
        repository, unitOfWork);

    auto result = service.processMessage(createTestMessage(2));

    EXPECT_EQ(result.status, ReservationStatus::Rejected);
    EXPECT_FALSE(result.reservation.has_value());
    EXPECT_FALSE(result.rejectionReason.empty());
    EXPECT_TRUE(unitOfWork.commitCalled);
    EXPECT_FALSE(unitOfWork.rollbackCalled);
}

// Перевірка ситуації, коли заявку не знайдено.
TEST(AvailableStockMessageApplicationServiceTests, ThrowsWhenRequestIsNotFound)
{
    auto request = createTestRequest();
    TestReservationRepository repository(request);

    // оновлення лр 5
    //  Очищаємо репозиторій, щоб заявка була відсутня.
    repository.clear();

    TestUnitOfWork unitOfWork;

    AvailableStockMessageApplicationService service(
        repository, unitOfWork);

    EXPECT_THROW(
        service.processMessage(createTestMessage()),
        std::runtime_error);
}

// Перевірка невідповідності ідентифікатора товару.
TEST(AvailableStockMessageApplicationServiceTests, RejectsDifferentProductId)
{
    auto request = createTestRequest();
    TestReservationRepository repository(request);
    TestUnitOfWork unitOfWork;

    AvailableStockMessageApplicationService service(
        repository, unitOfWork);

    auto message = createTestMessage();
    message.productId = "OTHER-PRODUCT";

    EXPECT_THROW(
        service.processMessage(message),
        std::invalid_argument);

    EXPECT_TRUE(unitOfWork.rollbackCalled);
    EXPECT_FALSE(unitOfWork.commitCalled);
}

// Перевірка відхилення некоректного повідомлення.
TEST(AvailableStockMessageApplicationServiceTests, RejectsInvalidMessage)
{
    auto request = createTestRequest();
    TestReservationRepository repository(request);
    TestUnitOfWork unitOfWork;

    AvailableStockMessageApplicationService service(
        repository, unitOfWork);

    auto message = createTestMessage();
    message.contractVersion = "invalid";

    EXPECT_THROW(
        service.processMessage(message),
        std::invalid_argument);
}

// Повторна обробка вже обробленої заявки не повинна виконуватися.
TEST(AvailableStockMessageApplicationServiceTests, RejectsAlreadyProcessedRequest)
{
    auto request = createTestRequest();

    request.process(AvailableQuantity(10));

    TestReservationRepository repository(request);
    TestUnitOfWork unitOfWork;

    AvailableStockMessageApplicationService service(
        repository, unitOfWork);

    EXPECT_ANY_THROW(
        service.processMessage(createTestMessage()));

    EXPECT_TRUE(unitOfWork.rollbackCalled);
}

// кінець завдання
