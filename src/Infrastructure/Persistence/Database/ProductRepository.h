
#pragma once

#include "SQLiteDatabase.h"
#include "../../../Application/Ports/IStockRepository.h"

#include <string>
#include <optional>

struct Product
{
    std::string productId;
    std::string productName;
    std::string description;
    int quantityOnHand = 0;
    int reservedQuantity = 0;

    int getAvailableQuantity() const
    {
        return quantityOnHand - reservedQuantity;
    }
};

class ProductRepository :
    public ReservationApplication::IStockRepository
{
private:
    SQLiteDatabase& database;

public:
    explicit ProductRepository(SQLiteDatabase& database);

    void addProduct(const Product& product);

    std::optional<Product> getProduct(
        const std::string& productId);

    void updateStock(
        const std::string& productId,
        int quantityOnHand,
        int reservedQuantity) override;

    int getAvailableQuantity(
        const std::string& productId) override;
};
