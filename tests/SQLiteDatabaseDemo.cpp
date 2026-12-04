
#include <iostream>
#include <string>

#include "../src/Infrastructure/Persistence/Database/SQLiteDatabase.h"
#include "../src/Infrastructure/Persistence/Database/DatabaseSchema.h"
#include "../src/Infrastructure/Persistence/Database/ProductRepository.h"
#include "../src/Infrastructure/Persistence/Database/SQLiteStockAvailabilityAdapter.h"

int main()
{
    try
    {
        // Відкриваємо постійну базу даних
        SQLiteDatabase database("reservation.db");

        // Створюємо таблиці
        DatabaseSchema::createTables(database);

        // Створюємо репозиторій товарів
        ProductRepository productRepository(database);

        // Додаємо тестовий товар, якщо його ще немає
        auto product = productRepository.getProduct("PROD-001");

        if (!product.has_value())
        {
            Product newProduct;
            newProduct.productId = "PROD-001";
            newProduct.productName = "Test product";
            newProduct.description = "Demo product";
            newProduct.quantityOnHand = 100;
            newProduct.reservedQuantity = 20;

            productRepository.addProduct(newProduct);
        }

        // Перевіряємо доступну кількість через адаптер
        ReservationInfrastructure::SQLiteStockAvailabilityAdapter
            stockAdapter(productRepository);

        ReservationDomain::AvailableQuantity available =
            stockAdapter.getAvailableQuantity(
                ReservationDomain::ProductId("PROD-001"));

        std::cout << "SQLite database connected successfully!\n";
        std::cout << "Database: reservation.db\n";
        std::cout << "Product: PROD-001\n";
        std::cout << "Available quantity: "
            << available.getValue() << "\n";

        std::cout << "Database initialization completed.\n";

        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "Error: " << error.what() << "\n";
        return 1;
    }
}
