#include "BudgetRepository.hpp"

#include <SQLiteCpp/SQLiteCpp.h>

namespace repository {

void BudgetRepository::setBudgetLimit(std::int64_t limit_amount) {
    SQLite::Statement query(
        db_,
        "INSERT INTO budget (id, limit_amount) "
        "VALUES (1, ?) "
        "ON CONFLICT(id) DO UPDATE SET limit_amount = excluded.limit_amount;");

    query.bind(1, limit_amount);
    query.exec();
}

std::optional<std::int64_t> BudgetRepository::getBudgetLimit() const {
    SQLite::Statement query(db_,
                            "SELECT limit_amount FROM budget WHERE id = 1;");

    if (query.executeStep())
        return query.getColumn(0).getInt64();
    return std::nullopt;
}

}  // namespace repository