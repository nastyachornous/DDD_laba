#include "InboxRepository.h"

#include <utility>

namespace Reservation
{
    bool InboxRepository::hasMessage(const std::string& messageId) const
    {
        return recordsByMessageId_.find(messageId) != recordsByMessageId_.end();
    }

    std::optional<InboxRecord> InboxRepository::findByMessageId(
        const std::string& messageId) const
    {
        const auto it = recordsByMessageId_.find(messageId);
        if (it == recordsByMessageId_.end())
        {
            return std::nullopt;
        }
        return it->second;
    }

    long InboxRepository::getLatestRevision(const std::string& requestId) const
    {
        const auto it = latestRevisionByRequestId_.find(requestId);
        if (it == latestRevisionByRequestId_.end())
        {
            return 0;
        }
        return it->second;
    }

    std::unordered_map<std::string, InboxRecord> InboxRepository::cloneRecords() const
    {
        return recordsByMessageId_;
    }

    std::unordered_map<std::string, long> InboxRepository::cloneLatestRevisions() const
    {
        return latestRevisionByRequestId_;
    }

    void InboxRepository::applySnapshot(
        std::unordered_map<std::string, InboxRecord> records,
        std::unordered_map<std::string, long> latestRevisions)
    {
        recordsByMessageId_ = std::move(records);
        latestRevisionByRequestId_ = std::move(latestRevisions);
    }
}