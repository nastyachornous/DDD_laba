
#include <gtest/gtest.h>

#include <stdexcept>

#include "Infrastructure/Persistence/Database/SQLiteDatabase.h"
#include "Infrastructure/Persistence/Database/DatabaseSchema.h"
#include "Infrastructure/Persistence/Database/ProductRepository.h"

class ProductRepositoryTests : public ::testing::Test
{
protected:
    SQLiteDatabase database{ ":memory:" };
    ProductRepository repository{ database };

    void SetUp() override
    {
        DatabaseSchema::createTables(database);
    }
};

TEST_F(ProductRepositoryTests, AddsSparePartSuccessfully)
{
    Product product{
        "PART001",
        "Підшипник",
        "Запасна частина для ремонту обладнання",
        100,
        20
    };

    repository.addProduct(product);

    auto result = repository.getProduct("PART001");

    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->productName, "Підшипник");
    EXPECT_EQ(result->quantityOnHand, 100);
    EXPECT_EQ(result->reservedQuantity, 20);
}

TEST_F(ProductRepositoryTests, CalculatesAvailableSpareParts)
{
    Product product{
        "PART002",
        "Приводний ремінь",
        "Ремінь для ремонту механізмів",
        50,
        10
    };

    repository.addProduct(product);

    EXPECT_EQ(repository.getAvailableQuantity("PART002"), 40);
}

TEST_F(ProductRepositoryTests, UpdatesSparePartStock)
{
    Product product{
        "PART003",
        "Повітряний фільтр",
        "Фільтр для технічного обслуговування",
        30,
        5
    };

    repository.addProduct(product);

    repository.updateStock("PART003", 60, 15);

    auto result = repository.getProduct("PART003");

    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->quantityOnHand, 60);
    EXPECT_EQ(result->reservedQuantity, 15);
    EXPECT_EQ(repository.getAvailableQuantity("PART003"), 45);
}

TEST_F(ProductRepositoryTests, ReturnsEmptyForUnknownSparePart)
{
    auto result = repository.getProduct("UNKNOWN");

    EXPECT_FALSE(result.has_value());
}

TEST_F(ProductRepositoryTests, RejectsInvalidStockQuantities)
{
    Product product{
        "PART004",
        "Електродвигун",
        "Двигун для ремонту обладнання",
        20,
        5
    };

    repository.addProduct(product);

    EXPECT_THROW(
        repository.updateStock("PART004", 10, 15),
        std::invalid_argument
    );
}

TEST_F(ProductRepositoryTests, RejectsNegativeSparePartQuantity)
{
    Product product{
        "PART005",
        "Насос",
        "Насос для заміни несправного обладнання",
        -10,
        0
    };

    EXPECT_THROW(
        repository.addProduct(product),
        std::invalid_argument
    );

    EXPECT_FALSE(repository.getProduct("PART005").has_value());
}
