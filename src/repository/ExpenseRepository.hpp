#pragma once

#include <SQLiteCpp/SQLiteCpp.h>

#include <cstdint>
#include <string>
#include <vector>

#include "business_rules/repositories/IExpenseRepository.hpp"
#include "business_rules/Models.hpp"

namespace repository {
class ExpenseRepository : public domain::IExpenseRepository {
   public:
    explicit ExpenseRepository(SQLite::Database& db) : db_(db) {}
    ~ExpenseRepository() override = default;
    ExpenseRepository(const ExpenseRepository&) = delete;
    ExpenseRepository& operator=(const ExpenseRepository&) = delete;
    ExpenseRepository(ExpenseRepository&&) = delete;
    ExpenseRepository& operator=(ExpenseRepository&&) = delete;

    // --- Расходы ---
    domain::Expense addExpense(std::int64_t amount, std::int64_t category_id,
                               const std::string& description) override;

    void removeExpense(std::int64_t expense_id) override;

    std::vector<domain::Expense> getAllExpenses() const override;

    std::vector<domain::Expense> getExpensesByCategory(
        std::int64_t category_id) const override;

   private:
    SQLite::Database& db_;
};
}  // namespace repository