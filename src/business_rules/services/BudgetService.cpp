#include "BudgetService.hpp"

#include <cstdint>
#include <optional>

#include "business_rules/errors.hpp"
#include "business_rules/repositories/IBudgetRepository.hpp"

namespace domain {

void BudgetService::setLimit(std::int64_t amount) {
    if (amount <= 0)
        throw InvalidBudgetAmount(amount);
    budget_rep_.setLimit(amount);
}

std::optional<std::int64_t> BudgetService::getLimit() const {
    return budget_rep_.getLimit();
}

void BudgetService::clearLimit() { budget_rep_.clearLimit(); }

}  // namespace domain
