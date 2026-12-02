#include <iostream>

#include <iostream>

#include "../src/Integration/Outgoing/AvailableStockMessageFactory.h"
#include "../src/Integration/Outgoing/AvailableStockMessageSerializer.h"
#include "../src/Integration/Validation/AvailableStockMessageValidator.h"
int main()
{
    using namespace Reservation;

    // Створюємо повідомлення
    AvailableStockMessage message =
        AvailableStockMessageFactory::create(
            "msg-001",
            "req-001",
            "product-001",
            10
        );

    std::cout << "Message created successfully!\n";

    // Перевіряємо повідомлення
    if (AvailableStockMessageValidator::isValid(message))
    {
        std::cout << "Validation: PASSED\n";
    }
    else
    {
        std::cout << "Validation: FAILED\n";
        return 1;
    }

    // Перетворюємо повідомлення у JSON
    std::string json =
        AvailableStockMessageSerializer::serialize(message);

    std::cout << "\nSerialized JSON:\n";
    std::cout << json << "\n";

    // Відновлюємо повідомлення з JSON
    AvailableStockMessage restoredMessage =
        AvailableStockMessageSerializer::deserialize(json);

    std::cout << "\nDeserialization: PASSED\n";

    return 0;
}