#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "business_rules/Models.hpp"
#include "business_rules/repositories/IBudgetRepository.hpp"
#include "business_rules/repositories/IExpenseRepository.hpp"

namespace domain {

class ExpenseService {
   public:
    ExpenseService(IExpenseRepository& expense_rep,
                   IBudgetRepository& budget_rep) noexcept
            : expense_rep_(expense_rep), budget_rep_(budget_rep) {}
    ~ExpenseService() = default;
    ExpenseService(const ExpenseService&) = delete;
    ExpenseService& operator=(const ExpenseService&) = delete;
    ExpenseService(ExpenseService&&) = delete;
    ExpenseService& operator=(ExpenseService&&) = delete;

    Expense addExpense(std::int64_t amount, std::int64_t category_id,
                       const std::string& description);
    void removeExpense(std::int64_t expense_id);
    std::vector<Expense> getAllExpenses() const;
    std::vector<Expense> getExpensesByCategory(std::int64_t category_id) const;
    std::int64_t getExpensesSum() const;
    std::int64_t getExpensesSum(std::int64_t category_id) const;
    BudgetStatus getBudgetStatus() const;

   private:
    IExpenseRepository& expense_rep_;
    IBudgetRepository& budget_rep_;
};
}  // namespace domain
