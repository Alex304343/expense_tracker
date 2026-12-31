#pragma once

#include <SQLiteCpp/SQLiteCpp.h>

#include <cstdint>
#include <optional>

#include "business_rules/repositories/IBudgetRepository.hpp"

namespace repository {

class BudgetRepository : public domain::IBudgetRepository {
   public:
    explicit BudgetRepository(SQLite::Database& db) : db_(db) {}
    ~BudgetRepository() override = default;
    BudgetRepository(const BudgetRepository&) = delete;
    BudgetRepository& operator=(const BudgetRepository&) = delete;
    BudgetRepository(BudgetRepository&&) = delete;
    BudgetRepository& operator=(BudgetRepository&&) = delete;

    // --- Бюджет ---
    void setLimit(std::int64_t limit_amount) override;
    std::optional<std::int64_t> getBudgetLimit() const override;
    void clearLimit() override;

   private:
    SQLite::Database& db_;
};
}  // namespace repository