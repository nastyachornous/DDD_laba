
#include "ProductRepository.h"

#include <sqlite3.h>
#include <stdexcept>
#include <string>
#include <memory>

ProductRepository::ProductRepository(SQLiteDatabase& database)
    : database(database)
{
}

namespace
{
    struct StatementDeleter
    {
        void operator()(sqlite3_stmt* statement) const
        {
            if (statement)
                sqlite3_finalize(statement);
        }
    };

    using StatementPtr =
        std::unique_ptr<sqlite3_stmt, StatementDeleter>;

    StatementPtr prepareStatement(
        sqlite3* connection,
        const char* sql)
    {
        sqlite3_stmt* statement = nullptr;

        int result = sqlite3_prepare_v2(
            connection, sql, -1, &statement, nullptr
        );

        if (result != SQLITE_OK)
        {
            std::string error = sqlite3_errmsg(connection);

            if (statement)
                sqlite3_finalize(statement);

            throw std::runtime_error(error);
        }

        return StatementPtr(statement);
    }

    void bindText(
        sqlite3* connection,
        sqlite3_stmt* statement,
        int index,
        const std::string& value)
    {
        int result = sqlite3_bind_text(
            statement,
            index,
            value.c_str(),
            -1,
            SQLITE_TRANSIENT
        );

        if (result != SQLITE_OK)
            throw std::runtime_error(sqlite3_errmsg(connection));
    }

    void bindInt(
        sqlite3* connection,
        sqlite3_stmt* statement,
        int index,
        int value)
    {
        int result = sqlite3_bind_int(statement, index, value);

        if (result != SQLITE_OK)
            throw std::runtime_error(sqlite3_errmsg(connection));
    }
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
        const char* productSql = R"(
            INSERT INTO products (
                product_id,
                product_name,
                description
            )
            VALUES (?, ?, ?);
        )";

        auto productStatement =
            prepareStatement(connection, productSql);

        bindText(connection, productStatement.get(),
            1, product.productId);

        bindText(connection, productStatement.get(),
            2, product.productName);

        bindText(connection, productStatement.get(),
            3, product.description);

        int result = sqlite3_step(productStatement.get());

        if (result != SQLITE_DONE)
            throw std::runtime_error(sqlite3_errmsg(connection));

        productStatement.reset();

        const char* stockSql = R"(
            INSERT INTO stock_balances (
                product_id,
                quantity_on_hand,
                reserved_quantity
            )
            VALUES (?, ?, ?);
        )";

        auto stockStatement =
            prepareStatement(connection, stockSql);

        bindText(connection, stockStatement.get(),
            1, product.productId);

        bindInt(connection, stockStatement.get(),
            2, product.quantityOnHand);

        bindInt(connection, stockStatement.get(),
            3, product.reservedQuantity);

        result = sqlite3_step(stockStatement.get());

        if (result != SQLITE_DONE)
            throw std::runtime_error(sqlite3_errmsg(connection));

        stockStatement.reset();

        database.execute("COMMIT;");
    }
    catch (...)
    {
        sqlite3_exec(
            connection,
            "ROLLBACK;",
            nullptr,
            nullptr,
            nullptr
        );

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

    sqlite3* connection = database.getConnection();

    auto statement = prepareStatement(connection, sql);

    bindText(connection, statement.get(), 1, productId);

    int result = sqlite3_step(statement.get());

    if (result == SQLITE_DONE)
        return std::nullopt;

    if (result != SQLITE_ROW)
        throw std::runtime_error(sqlite3_errmsg(connection));

    Product product;

    const unsigned char* id =
        sqlite3_column_text(statement.get(), 0);

    const unsigned char* name =
        sqlite3_column_text(statement.get(), 1);

    const unsigned char* description =
        sqlite3_column_text(statement.get(), 2);

    product.productId = id
        ? reinterpret_cast<const char*>(id) : "";

    product.productName = name
        ? reinterpret_cast<const char*>(name) : "";

    product.description = description
        ? reinterpret_cast<const char*>(description) : "";

    product.quantityOnHand =
        sqlite3_column_int(statement.get(), 3);

    product.reservedQuantity =
        sqlite3_column_int(statement.get(), 4);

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

    sqlite3* connection = database.getConnection();

    auto statement = prepareStatement(connection, sql);

    bindInt(connection, statement.get(), 1, quantityOnHand);
    bindInt(connection, statement.get(), 2, reservedQuantity);
    bindText(connection, statement.get(), 3, productId);

    int result = sqlite3_step(statement.get());

    if (result != SQLITE_DONE)
        throw std::runtime_error(sqlite3_errmsg(connection));

    int changedRows = sqlite3_changes(connection);

    if (changedRows == 0)
        throw std::runtime_error("Product stock not found");
}

int ProductRepository::getAvailableQuantity(
    const std::string& productId)
{
    auto product = getProduct(productId);

    if (!product)
        throw std::runtime_error("Product not found");

    return product->getAvailableQuantity();
}
