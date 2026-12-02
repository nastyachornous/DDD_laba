#pragma once

#include <string>

namespace Reservation
{
    enum class MessageSaveResult
    {
        Saved,
        Duplicate
    };

    class OutgoingMessageRepository
    {
    public:
        explicit OutgoingMessageRepository(
            const std::string& databasePath);

        void initialize();

        MessageSaveResult save(
            const std::string& messageId,
            const std::string& messageJson);

        std::string findById(
            const std::string& messageId);

    private:
        std::string databasePath;
    };
}