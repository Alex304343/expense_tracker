#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "business_rules/Models.hpp"

namespace domain {
class IExpenseRepository {
   public:
    IExpenseRepository() = default;
    virtual ~IExpenseRepository() = default;
    IExpenseRepository(const IExpenseRepository&) = delete;
    IExpenseRepository& operator=(const IExpenseRepository&) = delete;
    IExpenseRepository(IExpenseRepository&&) = delete;
    IExpenseRepository& operator=(IExpenseRepository&&) = delete;

    // --- Расходы ---
    virtual Expense addExpense(std::int64_t amount,
                                    std::int64_t category_id,
                                    const std::string& description) = 0;
    virtual void removeExpense(std::int64_t expense_id) = 0;
    virtual std::vector<Expense> getAllExpenses() const = 0;
    virtual std::vector<Expense> getExpensesByCategory(
        std::int64_t category_id) const = 0;
};
}  // namespace domain