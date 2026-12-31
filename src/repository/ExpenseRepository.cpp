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
        SQLite::Statement query(
            db_,
            "INSERT INTO expenses (amount, category_id, description) "
            "VALUES (?, ?, ?) "
            "RETURNING id, unixepoch(created_at), "
            "(SELECT name FROM categories WHERE categories.id = "
            "expenses.category_id);");

        query.bind(1, amount);
        query.bind(2, category_id);
        query.bind(3, description);

        if (!query.executeStep())
            throw domain::StorageError("Не удалось создать расход");

        std::int64_t id = query.getColumn(0).getInt64();
        auto created_at = std::chrono::system_clock::from_time_t(
            query.getColumn(1).getInt64());
        std::string category_name = query.getColumn(2).getString();

        return domain::Expense(id, amount, category_id,
                               std::move(category_name), description,
                               created_at);

    } catch (const SQLite::Exception& e) {
        const int err = e.getExtendedErrorCode();

        if (err == SQLITE_CONSTRAINT_FOREIGNKEY)
            throw domain::CategoryNotFound(category_id);

        if (err == SQLITE_CONSTRAINT_CHECK)
            throw domain::InvalidExpenseData(e.what());

        throw domain::StorageError(e.what());
    }
}

void ExpenseRepository::removeExpense(std::int64_t expense_id) {
    try {
        SQLite::Statement query(db_, "DELETE FROM expenses WHERE id = ?;");
        query.bind(1, expense_id);
        if (query.exec() == 0)
            throw domain::ExpenseNotFound(expense_id);

    } catch (const SQLite::Exception& e) {
        throw domain::StorageError(e.what());
    }
}

std::vector<domain::Expense> ExpenseRepository::getAllExpenses() const {
    try {
        SQLite::Statement query(
            db_,
            "SELECT e.id, e.amount, e.category_id, c.name, e.description, "
            "unixepoch(e.created_at) "
            "FROM expenses e "
            "JOIN categories c ON c.id = e.category_id "
            "ORDER BY e.id;");

        std::vector<domain::Expense> expenses;
        while (query.executeStep()) {
            expenses.emplace_back(
                query.getColumn(0).getInt64(), query.getColumn(1).getInt64(),
                query.getColumn(2).getInt64(), query.getColumn(3).getString(),
                query.getColumn(4).getString(),
                std::chrono::system_clock::from_time_t(
                    query.getColumn(5).getInt64()));
        }
        return expenses;

    } catch (const SQLite::Exception& e) {
        throw domain::StorageError(e.what());
    }
}

std::vector<domain::Expense> ExpenseRepository::getExpensesByCategory(
    std::int64_t category_id) const {
    try {
        SQLite::Statement query(db_,
                                "SELECT e.id, e.amount, c.name, e.description, "
                                "unixepoch(e.created_at) "
                                "FROM expenses e "
                                "JOIN categories c ON c.id = e.category_id "
                                "WHERE e.category_id = ? "
                                "ORDER BY e.id;");
        query.bind(1, category_id);

        std::vector<domain::Expense> expenses;
        while (query.executeStep()) {
            expenses.emplace_back(query.getColumn(0).getInt64(),
                                  query.getColumn(1).getInt64(), category_id,
                                  query.getColumn(2).getString(),
                                  query.getColumn(3).getString(),
                                  std::chrono::system_clock::from_time_t(
                                      query.getColumn(4).getInt64()));
        }
        return expenses;

    } catch (const SQLite::Exception& e) {
        throw domain::StorageError(e.what());
    }
}

}  // namespace repository
