
#include "SQLiteReservationSession.h"

#include <sqlite3.h>
#include <stdexcept>
#include <string>

namespace
{
    std::string statusToString(ReservationDomain::ReservationStatus status)
    {
        switch (status)
        {
        case ReservationDomain::ReservationStatus::Submitted:
            return "Submitted";

        case ReservationDomain::ReservationStatus::Reserved:
            return "Reserved";

        case ReservationDomain::ReservationStatus::Rejected:
            return "Rejected";
        }

        throw std::runtime_error("Unknown reservation status");
    }

    ReservationDomain::ReservationStatus stringToStatus(
        const std::string& status)
    {
        if (status == "Submitted")
            return ReservationDomain::ReservationStatus::Submitted;

        if (status == "Reserved")
            return ReservationDomain::ReservationStatus::Reserved;

        if (status == "Rejected")
            return ReservationDomain::ReservationStatus::Rejected;

        throw std::runtime_error("Unknown reservation status in database");
    }

    void checkSqliteResult(int result, sqlite3* connection)
    {
        if (result != SQLITE_OK)
            throw std::runtime_error(sqlite3_errmsg(connection));
    }
}

namespace ReservationInfrastructure
{
    SQLiteReservationSession::SQLiteReservationSession(
        SQLiteDatabase& database)
        : database_(database)
    {
    }

    void SQLiteReservationSession::beginTransaction()
    {
        if (!transactionActive_)
        {
            database_.execute("BEGIN TRANSACTION;");
            transactionActive_ = true;
        }
    }

    std::optional<ReservationDomain::ReservationRequest>
        SQLiteReservationSession::findById(
            const ReservationDomain::RequestId& requestId)
    {
        const char* sql = R"(
            SELECT
                r.request_id,
                r.department_id,
                r.status,
                r.rejection_reason,
                i.product_id,
                i.requested_quantity
            FROM reservation_requests r
            INNER JOIN reservation_request_items i
                ON r.request_id = i.request_id
            WHERE r.request_id = ?;
        )";

        sqlite3* connection = database_.getConnection();
        sqlite3_stmt* statement = nullptr;

        checkSqliteResult(
            sqlite3_prepare_v2(
                connection, sql, -1, &statement, nullptr),
            connection);

        sqlite3_bind_text(
            statement,
            1,
            requestId.getValue().c_str(),
            -1,
            SQLITE_TRANSIENT);

        const int result = sqlite3_step(statement);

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

        auto getText = [statement](int column) -> std::string
            {
                const unsigned char* value =
                    sqlite3_column_text(statement, column);

                return value
                    ? reinterpret_cast<const char*>(value)
                    : "";
            };

        const std::string departmentId = getText(1);
        const std::string status = getText(2);
        const std::string rejectionReason = getText(3);
        const std::string productId = getText(4);
        const int quantity = sqlite3_column_int(statement, 5);

        sqlite3_finalize(statement);

        return ReservationDomain::ReservationRequest::restore(
            ReservationDomain::RequestId(requestId.getValue()),
            ReservationDomain::ProductId(productId),
            ReservationDomain::DepartmentId(departmentId),
            ReservationDomain::Quantity(quantity),
            stringToStatus(status),
            rejectionReason);
    }

    void SQLiteReservationSession::save(
        const ReservationDomain::ReservationRequest& request)
    {
        beginTransaction();

        sqlite3* connection = database_.getConnection();
        sqlite3_stmt* statement = nullptr;

        const char* requestSql = R"(
            INSERT INTO reservation_requests
                (request_id, department_id, status, rejection_reason)
            VALUES (?, ?, ?, ?)
            ON CONFLICT(request_id) DO UPDATE SET
                department_id = excluded.department_id,
                status = excluded.status,
                rejection_reason = excluded.rejection_reason;
        )";

        checkSqliteResult(
            sqlite3_prepare_v2(
                connection, requestSql, -1, &statement, nullptr),
            connection);

        sqlite3_bind_text(
            statement, 1, request.getRequestId().getValue().c_str(),
            -1, SQLITE_TRANSIENT);

        sqlite3_bind_text(
            statement, 2, request.getDepartmentId().getValue().c_str(),
            -1, SQLITE_TRANSIENT);

        const std::string status = statusToString(request.getStatus());

        sqlite3_bind_text(
            statement, 3, status.c_str(), -1, SQLITE_TRANSIENT);

        sqlite3_bind_text(
            statement, 4, request.getRejectionReason().c_str(),
            -1, SQLITE_TRANSIENT);

        int result = sqlite3_step(statement);
        sqlite3_finalize(statement);

        if (result != SQLITE_DONE)
            throw std::runtime_error(sqlite3_errmsg(connection));

        const char* deleteSql = R"(
            DELETE FROM reservation_request_items
            WHERE request_id = ?;
        )";

        checkSqliteResult(
            sqlite3_prepare_v2(
                connection, deleteSql, -1, &statement, nullptr),
            connection);

        sqlite3_bind_text(
            statement, 1, request.getRequestId().getValue().c_str(),
            -1, SQLITE_TRANSIENT);

        result = sqlite3_step(statement);
        sqlite3_finalize(statement);

        if (result != SQLITE_DONE)
            throw std::runtime_error(sqlite3_errmsg(connection));

        const char* insertSql = R"(
            INSERT INTO reservation_request_items
                (request_id, product_id, requested_quantity)
            VALUES (?, ?, ?);
        )";

        checkSqliteResult(
            sqlite3_prepare_v2(
                connection, insertSql, -1, &statement, nullptr),
            connection);

        sqlite3_bind_text(
            statement, 1, request.getRequestId().getValue().c_str(),
            -1, SQLITE_TRANSIENT);

        sqlite3_bind_text(
            statement, 2, request.getProductId().getValue().c_str(),
            -1, SQLITE_TRANSIENT);

        sqlite3_bind_int(
            statement, 3, request.getRequestedQuantity().getValue());

        result = sqlite3_step(statement);
        sqlite3_finalize(statement);

        if (result != SQLITE_DONE)
            throw std::runtime_error(sqlite3_errmsg(connection));
    }


    void SQLiteReservationSession::saveReservation(
        const ReservationDomain::Reservation& reservation)
    {
        beginTransaction();

        sqlite3* connection = database_.getConnection();
        sqlite3_stmt* statement = nullptr;

        const std::string reservationId =
            reservation.requestId.getValue();

        const char* reservationSql = R"(
        INSERT INTO reservations
            (reservation_id, request_id, status)
        VALUES (?, ?, 'Confirmed');
    )";

        checkSqliteResult(
            sqlite3_prepare_v2(
                connection, reservationSql, -1, &statement, nullptr),
            connection);

        sqlite3_bind_text(
            statement, 1, reservationId.c_str(), -1, SQLITE_TRANSIENT);

        sqlite3_bind_text(
            statement, 2,
            reservation.requestId.getValue().c_str(),
            -1, SQLITE_TRANSIENT);

        int result = sqlite3_step(statement);
        sqlite3_finalize(statement);

        if (result != SQLITE_DONE)
            throw std::runtime_error(sqlite3_errmsg(connection));

        const char* itemSql = R"(
        INSERT INTO reservation_items
            (reservation_id, product_id, reserved_quantity)
        VALUES (?, ?, ?);
    )";

        checkSqliteResult(
            sqlite3_prepare_v2(
                connection, itemSql, -1, &statement, nullptr),
            connection);

        sqlite3_bind_text(
            statement, 1, reservationId.c_str(), -1, SQLITE_TRANSIENT);

        sqlite3_bind_text(
            statement, 2,
            reservation.productId.getValue().c_str(),
            -1, SQLITE_TRANSIENT);

        sqlite3_bind_int(
            statement, 3, reservation.quantity.getValue());

        result = sqlite3_step(statement);
        sqlite3_finalize(statement);

        if (result != SQLITE_DONE)
            throw std::runtime_error(sqlite3_errmsg(connection));

        const char* stockSql = R"(
        UPDATE stock_balances
        SET reserved_quantity = reserved_quantity + ?
        WHERE product_id = ?
          AND quantity_on_hand - reserved_quantity >= ?;
    )";

        checkSqliteResult(
            sqlite3_prepare_v2(
                connection, stockSql, -1, &statement, nullptr),
            connection);

        const int quantity = reservation.quantity.getValue();

        sqlite3_bind_int(statement, 1, quantity);

        sqlite3_bind_text(
            statement, 2,
            reservation.productId.getValue().c_str(),
            -1, SQLITE_TRANSIENT);

        sqlite3_bind_int(statement, 3, quantity);

        result = sqlite3_step(statement);
        const int changedRows = sqlite3_changes(connection);
        sqlite3_finalize(statement);

        if (result != SQLITE_DONE || changedRows != 1)
            throw std::runtime_error(
                "Insufficient stock or product not found");
    }

    void SQLiteReservationSession::commit()
    {
        if (transactionActive_)
        {
            database_.execute("COMMIT;");
            transactionActive_ = false;
        }
    }

    void SQLiteReservationSession::rollback()
    {
        if (transactionActive_)
        {
            database_.execute("ROLLBACK;");
            transactionActive_ = false;
        }
    }
}
