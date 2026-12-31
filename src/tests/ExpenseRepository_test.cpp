#include "repository/ExpenseRepository.hpp"

#include <SQLiteCpp/SQLiteCpp.h>
#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

#include "business_rules/repositories/IExpenseRepository.hpp"
#include "business_rules/Models.hpp"
#include "business_rules/errors.hpp"
#include "repository/CategoryRepository.hpp"

#ifndef INIT_SQL_PATH
#error "INIT_SQL_PATH is not defined in CMakeLists.txt"
#endif

namespace {

std::string loadInitSql() {
    std::ifstream file(INIT_SQL_PATH);
    if (!file.is_open())
        return {};
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

class ExpenseRepositoryTest : public ::testing::Test {
   protected:
    ExpenseRepositoryTest()
            : db_(":memory:", SQLite::OPEN_READWRITE | SQLite::OPEN_CREATE),
              categories_(db_),
              repo_(db_) {}

    void SetUp() override {
        const std::string init_sql = loadInitSql();
        ASSERT_FALSE(init_sql.empty())
            << "Failed to read init.sql from: " << INIT_SQL_PATH;
        db_.exec(init_sql);
    }

    std::int64_t countExpenses() const {
        SQLite::Statement query(db_, "SELECT COUNT(*) FROM expenses;");
        EXPECT_TRUE(query.executeStep());
        return query.getColumn(0).getInt64();
    }

    SQLite::Database db_;
    repository::CategoryRepository categories_;
    repository::ExpenseRepository repo_;
};

TEST_F(ExpenseRepositoryTest, GetAllExpensesReturnsEmptyWhenNoExpenses) {
    EXPECT_EQ(countExpenses(), std::int64_t{0});
    EXPECT_TRUE(repo_.getAllExpenses().empty());
}

TEST_F(ExpenseRepositoryTest, AddExpensePersistsRowAndReturnsPopulatedModel) {
    const auto before = std::chrono::floor<std::chrono::minutes>(
        std::chrono::system_clock::now());
    const domain::Expense created = repo_.addExpense(15000, 1, "Кофе");
    const auto after = std::chrono::floor<std::chrono::minutes>(
        std::chrono::system_clock::now());

    EXPECT_GT(created.id, std::int64_t{0});
    EXPECT_EQ(created.amount, std::int64_t{15000});
    EXPECT_EQ(created.category_id, std::int64_t{1});
    EXPECT_EQ(created.category_name, "Без категории");
    EXPECT_EQ(created.description, "Кофе");
    EXPECT_GE(created.created_at, before);
    EXPECT_LE(created.created_at, after);

    SQLite::Statement query(
        db_,
        "SELECT id, amount, category_id, description FROM expenses "
        "WHERE id = ?;");
    query.bind(1, created.id);
    ASSERT_TRUE(query.executeStep());
    EXPECT_EQ(query.getColumn(0).getInt64(), created.id);
    EXPECT_EQ(query.getColumn(1).getInt64(), std::int64_t{15000});
    EXPECT_EQ(query.getColumn(2).getInt64(), std::int64_t{1});
    EXPECT_EQ(query.getColumn(3).getString(), "Кофе");
    EXPECT_FALSE(query.executeStep());
}

TEST_F(ExpenseRepositoryTest, AddExpenseWithCustomCategoryReturnsCategoryName) {
    const std::int64_t food_id = categories_.addCategory("Food");

    const domain::Expense created = repo_.addExpense(42500, food_id, "Lunch");

    EXPECT_EQ(created.category_id, food_id);
    EXPECT_EQ(created.category_name, "Food");
    EXPECT_EQ(created.amount, std::int64_t{42500});
    EXPECT_EQ(created.description, "Lunch");
}

TEST_F(ExpenseRepositoryTest, AddExpenseSupportsUtf8AndInt64MaxAmount) {
    constexpr std::int64_t kMaxAmount =
        std::numeric_limits<std::int64_t>::max();
    const std::int64_t cat_id = categories_.addCategory("Транспорт");

    const domain::Expense created =
        repo_.addExpense(kMaxAmount, cat_id, "Поездка на такси");

    EXPECT_EQ(created.amount, kMaxAmount);
    EXPECT_EQ(created.category_name, "Транспорт");
    EXPECT_EQ(created.description, "Поездка на такси");

    const std::vector<domain::Expense> all = repo_.getAllExpenses();
    ASSERT_EQ(all.size(), std::size_t{1});
    EXPECT_EQ(all[0].amount, kMaxAmount);
    EXPECT_EQ(all[0].category_name, "Транспорт");
    EXPECT_EQ(all[0].description, "Поездка на такси");
}

TEST_F(ExpenseRepositoryTest,
       AddExpenseThrowsCategoryNotFoundForMissingCategory) {
    EXPECT_THROW(static_cast<void>(repo_.addExpense(1000, 999, "Lunch")),
                 domain::CategoryNotFound);
    EXPECT_EQ(countExpenses(), std::int64_t{0});
}

TEST_F(ExpenseRepositoryTest,
       AddExpenseThrowsInvalidExpenseDataForNonPositiveAmount) {
    EXPECT_THROW(static_cast<void>(repo_.addExpense(0, 1, "Zero")),
                 domain::InvalidExpenseData);
    EXPECT_THROW(static_cast<void>(repo_.addExpense(-1, 1, "Negative")),
                 domain::InvalidExpenseData);
    EXPECT_THROW(static_cast<void>(repo_.addExpense(
                     std::numeric_limits<std::int64_t>::min(), 1, "Min")),
                 domain::InvalidExpenseData);
    EXPECT_EQ(countExpenses(), std::int64_t{0});
}

TEST_F(ExpenseRepositoryTest,
       AddExpenseThrowsInvalidExpenseDataForEmptyOrSpacesDescription) {
    EXPECT_THROW(static_cast<void>(repo_.addExpense(1000, 1, "")),
                 domain::InvalidExpenseData);
    EXPECT_THROW(static_cast<void>(repo_.addExpense(1000, 1, " ")),
                 domain::InvalidExpenseData);
    EXPECT_THROW(static_cast<void>(repo_.addExpense(1000, 1, "   ")),
                 domain::InvalidExpenseData);
    EXPECT_EQ(countExpenses(), std::int64_t{0});
}

TEST_F(ExpenseRepositoryTest,
       GetAllExpensesReturnsAllOrderedByIdWithCategoryNames) {
    const std::int64_t food_id = categories_.addCategory("Food");
    const std::int64_t transport_id = categories_.addCategory("Transport");

    const domain::Expense e1 = repo_.addExpense(10000, food_id, "Breakfast");
    const domain::Expense e2 = repo_.addExpense(5500, transport_id, "Metro");
    const domain::Expense e3 = repo_.addExpense(2000, 1, "Misc");

    const std::vector<domain::Expense> all = repo_.getAllExpenses();
    ASSERT_EQ(all.size(), std::size_t{3});

    EXPECT_EQ(all[0].id, e1.id);
    EXPECT_EQ(all[0].amount, e1.amount);
    EXPECT_EQ(all[0].category_id, food_id);
    EXPECT_EQ(all[0].category_name, "Food");
    EXPECT_EQ(all[0].description, "Breakfast");
    EXPECT_EQ(all[0].created_at, e1.created_at);

    EXPECT_EQ(all[1].id, e2.id);
    EXPECT_EQ(all[1].amount, e2.amount);
    EXPECT_EQ(all[1].category_id, transport_id);
    EXPECT_EQ(all[1].category_name, "Transport");
    EXPECT_EQ(all[1].description, "Metro");
    EXPECT_EQ(all[1].created_at, e2.created_at);

    EXPECT_EQ(all[2].id, e3.id);
    EXPECT_EQ(all[2].amount, e3.amount);
    EXPECT_EQ(all[2].category_id, std::int64_t{1});
    EXPECT_EQ(all[2].category_name, "Без категории");
    EXPECT_EQ(all[2].description, "Misc");
    EXPECT_EQ(all[2].created_at, e3.created_at);
}

TEST_F(ExpenseRepositoryTest, GetExpensesByCategoryFiltersAndOrdersById) {
    const std::int64_t food_id = categories_.addCategory("Food");
    const std::int64_t transport_id = categories_.addCategory("Transport");

    const domain::Expense e1 = repo_.addExpense(10000, food_id, "Breakfast");
    static_cast<void>(repo_.addExpense(5500, transport_id, "Metro"));
    const domain::Expense e3 = repo_.addExpense(25000, food_id, "Dinner");
    static_cast<void>(repo_.addExpense(2000, 1, "Misc"));

    const std::vector<domain::Expense> food_expenses =
        repo_.getExpensesByCategory(food_id);
    ASSERT_EQ(food_expenses.size(), std::size_t{2});

    EXPECT_EQ(food_expenses[0].id, e1.id);
    EXPECT_EQ(food_expenses[0].amount, std::int64_t{10000});
    EXPECT_EQ(food_expenses[0].category_id, food_id);
    EXPECT_EQ(food_expenses[0].category_name, "Food");
    EXPECT_EQ(food_expenses[0].description, "Breakfast");
    EXPECT_EQ(food_expenses[0].created_at, e1.created_at);

    EXPECT_EQ(food_expenses[1].id, e3.id);
    EXPECT_EQ(food_expenses[1].amount, std::int64_t{25000});
    EXPECT_EQ(food_expenses[1].category_id, food_id);
    EXPECT_EQ(food_expenses[1].category_name, "Food");
    EXPECT_EQ(food_expenses[1].description, "Dinner");
    EXPECT_EQ(food_expenses[1].created_at, e3.created_at);
}

TEST_F(ExpenseRepositoryTest,
       GetExpensesByCategoryReturnsEmptyForUnusedOrMissingCategory) {
    const std::int64_t empty_cat_id = categories_.addCategory("Empty");
    const std::int64_t food_id = categories_.addCategory("Food");
    static_cast<void>(repo_.addExpense(10000, food_id, "Snack"));

    EXPECT_TRUE(repo_.getExpensesByCategory(empty_cat_id).empty());
    EXPECT_TRUE(repo_.getExpensesByCategory(999).empty());
}

TEST_F(ExpenseRepositoryTest, RemoveExpenseDeletesExistingExpense) {
    const domain::Expense e1 = repo_.addExpense(10000, 1, "First");
    const domain::Expense e2 = repo_.addExpense(20000, 1, "Second");

    repo_.removeExpense(e1.id);

    const std::vector<domain::Expense> remaining = repo_.getAllExpenses();
    ASSERT_EQ(remaining.size(), std::size_t{1});
    EXPECT_EQ(remaining[0].id, e2.id);
    EXPECT_EQ(remaining[0].description, "Second");
}

TEST_F(ExpenseRepositoryTest,
       RemoveExpenseThrowsExpenseNotFoundForMissingOrDeletedId) {
    EXPECT_THROW(repo_.removeExpense(999), domain::ExpenseNotFound);

    const domain::Expense created = repo_.addExpense(5000, 1, "Temp");
    repo_.removeExpense(created.id);
    EXPECT_THROW(repo_.removeExpense(created.id), domain::ExpenseNotFound);
}

TEST_F(ExpenseRepositoryTest, DeletingCategoryMovesExpensesToDefaultCategory) {
    const std::int64_t food_id = categories_.addCategory("Food");
    const domain::Expense expense = repo_.addExpense(30000, food_id, "Pizza");

    categories_.removeCategory(food_id);

    EXPECT_TRUE(repo_.getExpensesByCategory(food_id).empty());

    const std::vector<domain::Expense> default_expenses =
        repo_.getExpensesByCategory(1);
    ASSERT_EQ(default_expenses.size(), std::size_t{1});
    EXPECT_EQ(default_expenses[0].id, expense.id);
    EXPECT_EQ(default_expenses[0].category_id, std::int64_t{1});
    EXPECT_EQ(default_expenses[0].category_name, "Без категории");
}

TEST_F(ExpenseRepositoryTest, CreatedAtMatchesUtcWithoutTimezoneShift) {
    const auto now_before = std::chrono::system_clock::now();
    const domain::Expense created = repo_.addExpense(1000, 1, "UTC check");
    const auto now_after = std::chrono::system_clock::now();

    const auto expected_min =
        std::chrono::floor<std::chrono::minutes>(now_before);
    const auto expected_max =
        std::chrono::floor<std::chrono::minutes>(now_after);

    EXPECT_GE(created.created_at, expected_min);
    EXPECT_LE(created.created_at, expected_max);

    const std::vector<domain::Expense> fetched = repo_.getAllExpenses();
    ASSERT_EQ(fetched.size(), std::size_t{1});
    EXPECT_EQ(fetched[0].created_at, created.created_at);
}

TEST_F(ExpenseRepositoryTest, ExpensesPersistAcrossRepositoryInstances) {
    domain::Expense created;
    {
        repository::ExpenseRepository writer(db_);
        created = writer.addExpense(12345, 1, "Persisted");
    }

    repository::ExpenseRepository reader(db_);
    const std::vector<domain::Expense> all = reader.getAllExpenses();
    ASSERT_EQ(all.size(), std::size_t{1});
    EXPECT_EQ(all[0].id, created.id);
    EXPECT_EQ(all[0].amount, std::int64_t{12345});
    EXPECT_EQ(all[0].description, "Persisted");
}

TEST_F(ExpenseRepositoryTest, WorksThroughIExpenseRepositoryInterface) {
    domain::IExpenseRepository& interface_ref = repo_;

    const domain::Expense created =
        interface_ref.addExpense(7700, 1, "Interface test");
    EXPECT_EQ(interface_ref.getAllExpenses().size(), std::size_t{1});
    EXPECT_EQ(interface_ref.getExpensesByCategory(1).size(), std::size_t{1});

    interface_ref.removeExpense(created.id);
    EXPECT_TRUE(interface_ref.getAllExpenses().empty());
}

TEST(ExpenseRepositoryWithoutSchemaTest,
     ThrowsStorageErrorWhenExpensesTableMissing) {
    SQLite::Database db(":memory:",
                        SQLite::OPEN_READWRITE | SQLite::OPEN_CREATE);
    repository::ExpenseRepository repo(db);

    EXPECT_THROW(static_cast<void>(repo.addExpense(1000, 1, "Test")),
                 domain::StorageError);
    EXPECT_THROW(repo.removeExpense(1), domain::StorageError);
    EXPECT_THROW(static_cast<void>(repo.getAllExpenses()),
                 domain::StorageError);
    EXPECT_THROW(static_cast<void>(repo.getExpensesByCategory(1)),
                 domain::StorageError);
}

}  // namespace