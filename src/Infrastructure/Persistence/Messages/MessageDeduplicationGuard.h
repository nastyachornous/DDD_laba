#pragma once

#include "OutgoingMessageRepository.h"
#include <memory>
#include <string>
#include <unordered_map>

namespace Reservation
{
    enum class DuplicateCheckResult
    {
        FirstSeen,
        ExactDuplicate
    };

    class MessageDeduplicationGuard
    {
    public:
        MessageDeduplicationGuard() = default;

        explicit MessageDeduplicationGuard(
            std::shared_ptr<OutgoingMessageRepository> repository);

        static std::string canonicalizeJson(const std::string& rawJson);

        DuplicateCheckResult recordOrVerify(
            const std::string& messageId,
            const std::string& rawMessageJson);

        std::string getStoredCanonicalPayload(const std::string& messageId) const;
        std::size_t size() const;

    private:
        std::shared_ptr<OutgoingMessageRepository> repository_;
        std::unordered_map<std::string, std::string> memoryRecords_;
    };
}