#include "ExpenseService.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "business_rules/Models.hpp"
#include "business_rules/errors.hpp"

namespace domain {

Expense ExpenseService::addExpense(std::int64_t amount,
                                   std::int64_t category_id,
                                   const std::string& description) {
    if (amount <= 0)
        throw InvalidExpenseAmount(amount);

    if (category_id <= 0)
        throw InvalidCategory(category_id);

    if (description.empty())
        throw InvalidExpenseDescription();

    static constexpr std::string_view kWhitespace = " \t\n\r\f\v";
    const std::size_t start = description.find_first_not_of(kWhitespace);
    if (start == std::string::npos) {
        throw InvalidExpenseDescription(
            "Описание расхода не должно состоять только из пробелов");
    }

    const std::size_t end = description.find_last_not_of(kWhitespace);
    const std::string trimmed = description.substr(start, end - start + 1);

    return expense_rep_.addExpense(amount, category_id, trimmed);
}

void ExpenseService::removeExpense(std::int64_t expense_id) {
    if (expense_id <= 0)
        throw InvalidExpenseId(expense_id);
    expense_rep_.removeExpense(expense_id);
}

std::vector<Expense> ExpenseService::getAllExpenses() const {
    return expense_rep_.getAllExpenses();
}

std::vector<Expense> ExpenseService::getExpensesByCategory(
    std::int64_t category_id) const {
    if (category_id <= 0)
        throw InvalidCategory(category_id);
    return expense_rep_.getExpensesByCategory(category_id);
}

std::int64_t ExpenseService::getExpensesSum() const {
    const std::vector<Expense> expenses = expense_rep_.getAllExpenses();
    std::int64_t sum = 0;
    for (const Expense& expense : expenses)
        sum += expense.amount;
    return sum;
}

std::int64_t ExpenseService::getExpensesSum(std::int64_t category_id) const {
    if (category_id <= 0)
        throw InvalidCategory(category_id);
    const std::vector<Expense> expenses =
        expense_rep_.getExpensesByCategory(category_id);
    std::int64_t sum = 0;
    for (const Expense& expense : expenses)
        sum += expense.amount;
    return sum;
}

BudgetStatus ExpenseService::getBudgetStatus() const {
    const std::optional<std::int64_t> limit = budget_rep_.getLimit();
    const std::int64_t spent = getExpensesSum();

    BudgetStatus status;
    status.limit = limit;
    status.spent = spent;
    if (limit.has_value()) {
        status.difference = std::abs(*limit - spent);
        status.is_exceeded = spent > *limit;
    }
    return status;
}

}  // namespace domain