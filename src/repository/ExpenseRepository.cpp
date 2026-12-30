#include "ExpenseRepository.hpp"

#include <SQLiteCpp/SQLiteCpp.h>
#include <sqlite3.h>

#include "business_rules/Models.hpp"
#include "business_rules/errors.hpp"

namespace repository {
domain::Expense ExpenseRepository::addExpense(std::int64_t amount,
                                           std::int64_t category_id,
                                           const std::string& description) {
    try {
        SQLite::Statement query(db_,
                                "INSERT INTO expenses (name, category_id, description) "
                                "VALUES (?, ?, ?) "
                                "RETURNING");

        query.bind(1, name);
        query.exec();
        return db_.getLastInsertRowid();

    } catch (const SQLite::Exception& e) {
        const int err = e.getExtendedErrorCode();
        if (err == SQLITE_CONSTRAINT_UNIQUE)
            throw domain::CategoryAlreadyExists(name);
        if (err == SQLITE_CONSTRAINT_CHECK)
            throw domain::InvalidCategoryName(name);

        throw domain::StorageError(e.what());
    }
}

void ExpenseRepository::removeExpense(std::int64_t expense_id) {};

std::vector<domain::Expense> ExpenseRepository::getAllExpenses() const {};

std::vector<domain::Expense> ExpenseRepository::getExpensesByCategory(
    std::int64_t category_id) const {};

}  // namespace repository

std::int64_t CategoryRepository::addCategory(const std::string& name) {
    try {
        SQLite::Statement query(db_,
                                "INSERT INTO categories (name) "
                                "VALUES (?);");

        query.bind(1, name);
        query.exec();
        return db_.getLastInsertRowid();

    } catch (const SQLite::Exception& e) {
        const int err = e.getExtendedErrorCode();
        if (err == SQLITE_CONSTRAINT_UNIQUE)
            throw domain::CategoryAlreadyExists(name);
        if (err == SQLITE_CONSTRAINT_CHECK)
            throw domain::InvalidCategoryName(name);

        throw domain::StorageError(e.what());
    }
}
void CategoryRepository::removeCategory(std::int64_t category_id) {
    try {
        SQLite::Statement query(db_, "DELETE FROM categories WHERE id = ?;");
        query.bind(1, category_id);
        if (query.exec() == 0)
            throw domain::CategoryNotFound(category_id);

    } catch (const SQLite::Exception& e) {
        throw domain::StorageError(e.what());
    }
}

std::vector<domain::Category> CategoryRepository::getAllCategories() const {
    try {
        SQLite::Statement query(db_,
                                "SELECT id, name FROM categories ORDER BY id;");

        std::vector<domain::Category> categories;
        while (query.executeStep()) {
            categories.push_back(domain::Category{
                query.getColumn(0).getInt64(),
                query.getColumn(1).getString(),
            });
        }
        return categories;

    } catch (const SQLite::Exception& e) {
        throw domain::StorageError(e.what());
    }
}
