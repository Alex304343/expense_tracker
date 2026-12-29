#include "CategoryRepository.hpp"

#include <SQLiteCpp/SQLiteCpp.h>

#include "business_rules/errors.hpp"

namespace repository {

std::int64_t CategoryRepository::addCategory(const std::string& name) {
    try {
        SQLite::Statement query(db_,
                                "INSERT INTO categories (name) "
                                "VALUES (?) ");

        query.bind(name);
        query.exec();

    } catch (const SQLite::Exception& e) {
        if (e.getExtendedErrorCode() == SQLITE_CONSTRAINT_FOREIGNKEY)
            throw domain::CategoryNotFound("Category does not exist");

        throw StorageError(e.what());
    }
}
bool removeCategory(std::int64_t category_id) {}
std::vector<domain::Category> getAllCategories() const {}

}  // namespace repository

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
