
#pragma once

#include <string>
#include <cstddef>
namespace Reservation
{
    enum class MessageSaveResult
    {
        Saved,
        Duplicate
    };

    class OutgoingMessageRepository
    {
    private:
        std::string databasePath;

    public:
        explicit OutgoingMessageRepository(
            const std::string& databasePath);

        void initialize();

        MessageSaveResult save(
            const std::string& messageId,
            const std::string& messageJson);

        std::string findById(
            const std::string& messageId);

        std::size_t count() const;
    };
}
