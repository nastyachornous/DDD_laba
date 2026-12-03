
#include "ProductRepository.h"

#include <sqlite3.h>
#include <stdexcept>
#include <string>

ProductRepository::ProductRepository(SQLiteDatabase& database)
    : database(database)
{
}

void ProductRepository::addProduct(const Product& product)
{
    if (product.productId.empty() ||
        product.productName.empty() ||
        product.quantityOnHand < 0 ||
        product.reservedQuantity < 0 ||
        product.reservedQuantity > product.quantityOnHand)
    {
        throw std::invalid_argument("Invalid product data");
    }

    sqlite3* connection = database.getConnection();

    database.execute("BEGIN TRANSACTION;");

    try
    {
        sqlite3_stmt* statement = nullptr;

        const char* productSql = R"(
            INSERT INTO products (
                product_id,
                product_name,
                description
            )
            VALUES (?, ?, ?);
        )";

        if (sqlite3_prepare_v2(
            connection, productSql, -1, &statement, nullptr) != SQLITE_OK)
        {
            throw std::runtime_error(sqlite3_errmsg(connection));
        }

        sqlite3_bind_text(
            statement, 1, product.productId.c_str(), -1, SQLITE_TRANSIENT);

        sqlite3_bind_text(
            statement, 2, product.productName.c_str(), -1, SQLITE_TRANSIENT);

        sqlite3_bind_text(
            statement, 3, product.description.c_str(), -1, SQLITE_TRANSIENT);

        if (sqlite3_step(statement) != SQLITE_DONE)
        {
            std::string error = sqlite3_errmsg(connection);
            sqlite3_finalize(statement);
            throw std::runtime_error(error);
        }

        sqlite3_finalize(statement);
        statement = nullptr;

        const char* stockSql = R"(
            INSERT INTO stock_balances (
                product_id,
                quantity_on_hand,
                reserved_quantity
            )
            VALUES (?, ?, ?);
        )";

        if (sqlite3_prepare_v2(
            connection, stockSql, -1, &statement, nullptr) != SQLITE_OK)
        {
            throw std::runtime_error(sqlite3_errmsg(connection));
        }

        sqlite3_bind_text(
            statement, 1, product.productId.c_str(), -1, SQLITE_TRANSIENT);

        sqlite3_bind_int(
            statement, 2, product.quantityOnHand);

        sqlite3_bind_int(
            statement, 3, product.reservedQuantity);

        if (sqlite3_step(statement) != SQLITE_DONE)
        {
            std::string error = sqlite3_errmsg(connection);
            sqlite3_finalize(statement);
            throw std::runtime_error(error);
        }

        sqlite3_finalize(statement);

        database.execute("COMMIT;");
    }
    catch (...)
    {
        database.execute("ROLLBACK;");
        throw;
    }
}

std::optional<Product> ProductRepository::getProduct(
    const std::string& productId)
{
    const char* sql = R"(
        SELECT
            p.product_id,
            p.product_name,
            p.description,
            s.quantity_on_hand,
            s.reserved_quantity
        FROM products p
        JOIN stock_balances s
            ON p.product_id = s.product_id
        WHERE p.product_id = ?;
    )";

    sqlite3_stmt* statement = nullptr;
    sqlite3* connection = database.getConnection();

    if (sqlite3_prepare_v2(
        connection, sql, -1, &statement, nullptr) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(connection));
    }

    sqlite3_bind_text(
        statement, 1, productId.c_str(), -1, SQLITE_TRANSIENT);

    int result = sqlite3_step(statement);

    if (result == SQLITE_DONE)
    {
        sqlite3_finalize(statement);
        return std::nullopt;
    }

    if (result != SQLITE_ROW)
    {
        std::string error = sqlite3_errmsg(connection);
        sqlite3_finalize(statement);
        throw std::runtime_error(error);
    }

    Product product;

    const unsigned char* id = sqlite3_column_text(statement, 0);
    const unsigned char* name = sqlite3_column_text(statement, 1);
    const unsigned char* description = sqlite3_column_text(statement, 2);

    product.productId = id
        ? reinterpret_cast<const char*>(id) : "";

    product.productName = name
        ? reinterpret_cast<const char*>(name) : "";

    product.description = description
        ? reinterpret_cast<const char*>(description) : "";

    product.quantityOnHand = sqlite3_column_int(statement, 3);
    product.reservedQuantity = sqlite3_column_int(statement, 4);

    sqlite3_finalize(statement);

    return product;
}

void ProductRepository::updateStock(
    const std::string& productId,
    int quantityOnHand,
    int reservedQuantity)
{
    if (quantityOnHand < 0 ||
        reservedQuantity < 0 ||
        reservedQuantity > quantityOnHand)
    {
        throw std::invalid_argument("Invalid stock quantities");
    }

    const char* sql = R"(
        UPDATE stock_balances
        SET quantity_on_hand = ?,
            reserved_quantity = ?
        WHERE product_id = ?;
    )";

    sqlite3_stmt* statement = nullptr;
    sqlite3* connection = database.getConnection();

    if (sqlite3_prepare_v2(
        connection, sql, -1, &statement, nullptr) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(connection));
    }

    sqlite3_bind_int(statement, 1, quantityOnHand);
    sqlite3_bind_int(statement, 2, reservedQuantity);

    sqlite3_bind_text(
        statement, 3, productId.c_str(), -1, SQLITE_TRANSIENT);

    if (sqlite3_step(statement) != SQLITE_DONE)
    {
        std::string error = sqlite3_errmsg(connection);
        sqlite3_finalize(statement);
        throw std::runtime_error(error);
    }

    int changedRows = sqlite3_changes(connection);

    sqlite3_finalize(statement);

    if (changedRows == 0)
    {
        throw std::runtime_error("Product stock not found");
    }
}

int ProductRepository::getAvailableQuantity(
    const std::string& productId)
{
    auto product = getProduct(productId);

    if (!product)
    {
        throw std::runtime_error("Product not found");
    }

    return product->getAvailableQuantity();
}
