#pragma once

#include <cstdint>
#include <optional>

#include "business_rules/repositories/IBudgetRepository.hpp"

namespace domain {

class BudgetService {
   public:
    explicit BudgetService(IBudgetRepository& budget_rep) noexcept
            : budget_rep_(budget_rep) {}
    ~BudgetService() = default;
    BudgetService(const BudgetService&) = delete;
    BudgetService& operator=(const BudgetService&) = delete;
    BudgetService(BudgetService&&) = delete;
    BudgetService& operator=(BudgetService&&) = delete;

    void setLimit(std::int64_t amount); // в копейках
    std::optional<std::int64_t> getLimit() const;
    void clearLimit();

   private:
    IBudgetRepository& budget_rep_;
};
}  // namespace domain
