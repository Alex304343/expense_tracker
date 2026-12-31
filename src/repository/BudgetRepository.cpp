#include "BudgetRepository.hpp"

#include <SQLiteCpp/SQLiteCpp.h>

#include "business_rules/errors.hpp"

namespace repository {

void BudgetRepository::setLimit(std::int64_t limit_amount) {
    SQLite::Statement query(
        db_,
        "INSERT INTO budget (id, limit_amount) "
        "VALUES (1, ?) "
        "ON CONFLICT(id) DO UPDATE SET limit_amount = excluded.limit_amount;");

    query.bind(1, limit_amount);
    query.exec();
}

void BudgetRepository::clearLimit() {
    try {
        SQLite::Statement query(db_, "DELETE FROM budget WHERE id = 1;");
        if (query.exec() == 0)
            throw domain::BudgetLimitNotSet();
    } catch (const SQLite::Exception& e) {
        throw domain::StorageError(e.what());
    }
}

std::optional<std::int64_t> BudgetRepository::getBudgetLimit() const {
    SQLite::Statement query(db_,
                            "SELECT limit_amount FROM budget WHERE id = 1;");

    if (query.executeStep())
        return query.getColumn(0).getInt64();
    return std::nullopt;
}

}  // namespace repository