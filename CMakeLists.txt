
cmake_minimum_required(VERSION 3.16)

project(ReservationDomain LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Підключення GoogleTest
include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)
include(GoogleTest)
# Підключення SQLite
FetchContent_Declare(
    sqlite3
    URL https://www.sqlite.org/2024/sqlite-amalgamation-3460100.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

FetchContent_GetProperties(sqlite3)

if(NOT sqlite3_POPULATED)
    FetchContent_Populate(sqlite3)
endif()

# Автоматично знаходимо sqlite3.c
file(GLOB_RECURSE SQLITE3_SOURCE_FILE
    "${sqlite3_SOURCE_DIR}/sqlite3.c"
)

if(NOT SQLITE3_SOURCE_FILE)
    message(FATAL_ERROR "SQLite source file sqlite3.c was not found")
endif()

# Створюємо бібліотеку SQLite
add_library(sqlite3 STATIC
    ${SQLITE3_SOURCE_FILE}
)

# Знаходимо папку, де лежить sqlite3.h
get_filename_component(SQLITE3_INCLUDE_DIR
    "${SQLITE3_SOURCE_FILE}"
    DIRECTORY
)

target_include_directories(sqlite3 PUBLIC
    "${SQLITE3_INCLUDE_DIR}"
)

FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
)

FetchContent_MakeAvailable(nlohmann_json)

# Спільна бібліотека проєкту
add_library(
    reservation_domain

    # Domain
    src/Model/ReservationRequest.cpp

    # Application
    src/Application/Services/ReservationService.cpp
    src/Application/Services/AvailableStockMessageApplicationService.cpp
    src/Application/Services/StockUpdateApplicationService.cpp
    src/Application/ReadModels/ReservationReadModel.cpp
    src/Application/ReadModels/ReservationQueueProjector.cpp
    src/Application/Queries/ReservationReadQueryService.cpp
    src/Application/Queries/ReservationProjectionRebuilder.cpp

    # Infrastructure - Persistence
    src/Infrastructure/Persistence/Database/SQLiteDatabase.cpp
    src/Infrastructure/Persistence/Database/DatabaseSchema.cpp
    src/Infrastructure/Persistence/Database/ProductRepository.cpp
    src/Infrastructure/Persistence/MemorySession.cpp
    src/Infrastructure/Persistence/Messages/OutgoingMessageRepository.cpp
    src/Infrastructure/Persistence/Messages/MessageDeduplicationGuard.cpp
    src/Infrastructure/Messaging/Inbox/InboxRepository.cpp
    src/Infrastructure/Messaging/Inbox/InboxProcessor.cpp
    src/Infrastructure/Messaging/Outbox/OutboxDeliveryProtocol.cpp
    src/Infrastructure/Persistence/SQLiteReservationSession.cpp
    src/Infrastructure/Persistence/Database/SQLiteStockAvailabilityAdapter.cpp
    src/Infrastructure/Persistence/Messages/SQLiteOutboxRepository.cpp
    src/Infrastructure/Persistence/Database/SQLiteTransactionBoundary.cpp

    # Integration
    src/Integration/Outgoing/AvailableStockMessageFactory.cpp
    src/Integration/Validation/AvailableStockMessageValidator.cpp
    src/Integration/Outgoing/AvailableStockMessageSerializer.cpp
    src/Integration/Translation/AvailableStockMessageTranslator.cpp
)

target_include_directories(
    reservation_domain
    PUBLIC
    src
    src/Model
)

target_link_libraries(
    reservation_domain
    PUBLIC
    nlohmann_json::nlohmann_json
    sqlite3
)

# 1. Доменні та прикладні тести
add_executable(
    reservation_domain_tests
    tests/ReservationDomainTests.cpp
    tests/Integration/InboxIdempotencyTests.cpp
)

target_link_libraries(
    reservation_domain_tests
    PRIVATE
    reservation_domain
    GTest::gtest_main
)

# Демонстрація інтеграційного повідомлення
add_executable(
    message_demo
    tests/MessageDemo.cpp
)

target_link_libraries(
    message_demo
    PRIVATE
    reservation_domain
)

# Демонстрація роботи з файловою SQLite базою даних
add_executable(
    sqlite_database_demo
    tests/SQLiteDatabaseDemo.cpp
)

target_link_libraries(
    sqlite_database_demo
    PRIVATE
    reservation_domain
)

# 2. Інтеграційні тести сховища
add_executable(
    memory_session_tests
    tests/Integration/MemorySessionTests.cpp
    tests/Integration/OutgoingMessageRepositoryTests.cpp
    tests/Integration/MessageRepeatAndIntegrationTests.cpp
    tests/Integration/DatabaseSchemaTests.cpp
    tests/Integration/ProductRepositoryTests.cpp
    tests/Integration/SQLiteReservationSessionTests.cpp
    tests/Integration/SQLiteStockAvailabilityAdapterTests.cpp
    tests/Integration/SQLiteReservationServiceIntegrationTests.cpp
    tests/Integration/StockUpdateOutboxAtomicityTests.cpp
    tests/Integration/OutboxDeliveryProtocolTests.cpp
)

target_link_libraries(
    memory_session_tests
    PRIVATE
    reservation_domain
    GTest::gtest_main
)

#оновлення лр 5
# 3. Тести обробки повідомлень про доступність товару
add_executable(
    available_stock_message_application_tests
    tests/Application/AvailableStockMessageApplicationServiceTests.cpp
)

target_link_libraries(
    available_stock_message_application_tests
    PRIVATE
    reservation_domain
    GTest::gtest_main
)

# 4. Тести моделей читання, запитів та перебудови проєкцій (ЛР 7)
add_executable(
    read_model_tests
    tests/ReadModels/ProjectionTests.cpp
    tests/ReadModels/ReservationQueryAndRebuildTests.cpp
)
target_link_libraries(
    read_model_tests
    PRIVATE
    reservation_domain
    GTest::gtest_main
)

# Реєстрація тестів Google Test
enable_testing()

add_test(NAME ReservationDomainTests COMMAND reservation_domain_tests)
add_test(NAME MemorySessionTests COMMAND memory_session_tests)
add_test(NAME AvailableStockMessageApplicationServiceTests COMMAND available_stock_message_application_tests)
add_test(NAME ReadModelTests COMMAND read_model_tests)
gtest_discover_tests(available_stock_message_application_tests)
gtest_discover_tests(read_model_tests)
gtest_discover_tests(reservation_domain_tests)
gtest_discover_tests(memory_session_tests)