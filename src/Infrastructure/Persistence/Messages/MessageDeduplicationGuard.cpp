#include "MessageDeduplicationGuard.h"

#include <nlohmann/json.hpp>
#include <stdexcept>

namespace Reservation
{
    MessageDeduplicationGuard::MessageDeduplicationGuard(
        std::shared_ptr<OutgoingMessageRepository> repository)
        : repository_(std::move(repository))
    {
    }

    std::string MessageDeduplicationGuard::canonicalizeJson(
        const std::string& rawJson)
    {
        const auto parsed = nlohmann::json::parse(rawJson);
        return parsed.dump();
    }

    DuplicateCheckResult MessageDeduplicationGuard::recordOrVerify(
        const std::string& messageId,
        const std::string& rawMessageJson)
    {
        if (messageId.empty())
        {
            throw std::invalid_argument("Message ID must not be empty");
        }

        const std::string incomingCanonical = canonicalizeJson(rawMessageJson);

        std::string existingPayload;
        bool exists = false;

        if (repository_ != nullptr)
        {
            existingPayload = repository_->findById(messageId);
            if (!existingPayload.empty())
            {
                existingPayload = canonicalizeJson(existingPayload);
                exists = true;
            }
        }
        else
        {
            const auto it = memoryRecords_.find(messageId);
            if (it != memoryRecords_.end())
            {
                existingPayload = it->second;
                exists = true;
            }
        }

        if (exists)
        {
            if (existingPayload == incomingCanonical)
            {
                return DuplicateCheckResult::ExactDuplicate;
            }

            throw std::runtime_error(
                "Conflict detected for messageId '" + messageId +
                "': payload differs from previously recorded message");
        }

        if (repository_ != nullptr)
        {
            repository_->save(messageId, incomingCanonical);
        }
        else
        {
            memoryRecords_[messageId] = incomingCanonical;
        }

        return DuplicateCheckResult::FirstSeen;
    }

    std::string MessageDeduplicationGuard::getStoredCanonicalPayload(
        const std::string& messageId) const
    {
        if (repository_ != nullptr)
        {
            const std::string raw = repository_->findById(messageId);
            return raw.empty() ? std::string{} : canonicalizeJson(raw);
        }

        const auto it = memoryRecords_.find(messageId);
        if (it == memoryRecords_.end())
        {
            return {};
        }

        return it->second;
    }

    std::size_t MessageDeduplicationGuard::size() const
    {
        if (repository_ != nullptr)
        {
            return repository_->count();
        }

        return memoryRecords_.size();
    }
}