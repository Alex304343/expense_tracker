#pragma once

#include <cstdint>
#include <optional>
namespace domain {
class IBudgetRepository {
   public:
    IBudgetRepository() = default;
    virtual ~IBudgetRepository() = default;
    IBudgetRepository(const IBudgetRepository&) = delete;
    IBudgetRepository& operator=(const IBudgetRepository&) = delete;
    IBudgetRepository(IBudgetRepository&&) = delete;
    IBudgetRepository& operator=(IBudgetRepository&&) = delete;

    // --- Бюджет ---
    virtual void setLimit(std::int64_t limit_amount) = 0;
    virtual void clearLimit() = 0;
    virtual std::optional<std::int64_t> getBudgetLimit() const = 0;
};
}  // namespace domain