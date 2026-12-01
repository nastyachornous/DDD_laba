#pragma once

#include <string>

namespace Reservation
{
    class OutgoingMessageRepository
    {
    public:
        explicit OutgoingMessageRepository(
            const std::string& databasePath);

        void initialize();

        void save(
            const std::string& messageId,
            const std::string& messageJson);

        std::string findById(
            const std::string& messageId);

    private:
        std::string databasePath;
    };
}