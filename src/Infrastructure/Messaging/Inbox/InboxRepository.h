#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>

namespace Reservation
{
    enum class InboxHandleStatus
    {
        Applied,
        Duplicate
    };

    struct InboxRecord
    {
        std::string messageId;
        std::string requestId;
        long revision = 0;
        std::string canonicalPayload;
    };

    class InboxRepository
    {
    public:
        InboxRepository() = default;

        bool hasMessage(const std::string& messageId) const;
        std::optional<InboxRecord> findByMessageId(const std::string& messageId) const;

        long getLatestRevision(const std::string& requestId) const;

        // Повертає підготовлену копію мап для безпечної локальної фіксації (commit)
        std::unordered_map<std::string, InboxRecord> cloneRecords() const;
        std::unordered_map<std::string, long> cloneLatestRevisions() const;

        void applySnapshot(
            std::unordered_map<std::string, InboxRecord> records,
            std::unordered_map<std::string, long> latestRevisions);

    private:
        std::unordered_map<std::string, InboxRecord> recordsByMessageId_;
        std::unordered_map<std::string, long> latestRevisionByRequestId_;
    };
}