#include "business_rules/services/ExpenseService.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "business_rules/Models.hpp"
#include "business_rules/errors.hpp"
#include "business_rules/repositories/IBudgetRepository.hpp"
#include "business_rules/repositories/IExpenseRepository.hpp"

namespace {

class BudgetRepositoryFake : public domain::IBudgetRepository {
   public:
    void setLimit(std::int64_t limit_amount) override { limit = limit_amount; }

    void clearLimit() override {
        if (!limit.has_value())
            throw domain::BudgetLimitNotSet();
        limit.reset();
    }

    std::optional<std::int64_t> getLimit() const override {
        ++get_limit_calls;
        if (throw_on_get.has_value())
            throw *throw_on_get;
        return limit;
    }

    std::optional<std::int64_t> limit;
    mutable int get_limit_calls = 0;
    std::optional<domain::StorageError> throw_on_get;
};

class ExpenseRepositoryFake : public domain::IExpenseRepository {
   public:
    ExpenseRepositoryFake() : categories{{1, "Без категории"}} {}

    domain::Expense addExpense(std::int64_t amount, std::int64_t category_id,
                               const std::string& description) override {
        ++add_calls;
        last_added_description = description;
        if (throw_on_add.has_value())
            throw *throw_on_add;

        const auto cat_it = categories.find(category_id);
        if (cat_it == categories.end())
            throw domain::CategoryNotFound(category_id);

        const std::int64_t id = next_id++;
        domain::Expense expense(id, amount, category_id, cat_it->second,
                                description);
        expenses.push_back(expense);
        return expense;
    }

    void removeExpense(std::int64_t expense_id) override {
        ++remove_calls;
        last_removed_id = expense_id;
        if (throw_on_remove.has_value())
            throw *throw_on_remove;

        const auto it =
            std::find_if(expenses.begin(), expenses.end(),
                         [expense_id](const domain::Expense& expense) {
                             return expense.id == expense_id;
                         });
        if (it == expenses.end())
            throw domain::ExpenseNotFound(expense_id);
        expenses.erase(it);
    }

    std::vector<domain::Expense> getAllExpenses() const override {
        ++get_all_calls;
        if (throw_on_get_all.has_value())
            throw *throw_on_get_all;
        return expenses;
    }

    std::vector<domain::Expense> getExpensesByCategory(
        std::int64_t category_id) const override {
        ++get_by_category_calls;
        last_queried_category_id = category_id;
        if (throw_on_get_by_category.has_value())
            throw *throw_on_get_by_category;

        std::vector<domain::Expense> result;
        for (const domain::Expense& expense : expenses) {
            if (expense.category_id == category_id)
                result.push_back(expense);
        }
        return result;
    }

    std::unordered_map<std::int64_t, std::string> categories;
    std::vector<domain::Expense> expenses;
    std::int64_t next_id = 1;
    int add_calls = 0;
    int remove_calls = 0;
    mutable int get_all_calls = 0;
    mutable int get_by_category_calls = 0;
    std::optional<std::string> last_added_description;
    std::optional<std::int64_t> last_removed_id;
    mutable std::optional<std::int64_t> last_queried_category_id;
    std::optional<domain::StorageError> throw_on_add;
    std::optional<domain::StorageError> throw_on_remove;
    std::optional<domain::StorageError> throw_on_get_all;
    std::optional<domain::StorageError> throw_on_get_by_category;
};

class ExpenseServiceTest : public ::testing::Test {
   protected:
    ExpenseServiceTest() : service_(expense_repo_, budget_repo_) {
        expense_repo_.categories.emplace(2, "Food");
        expense_repo_.categories.emplace(3, "Transport");
    }

    ExpenseRepositoryFake expense_repo_;
    BudgetRepositoryFake budget_repo_;
    domain::ExpenseService service_;
};

TEST_F(ExpenseServiceTest,
       AddExpenseStoresTrimmedDescriptionAndReturnsCreatedExpense) {
    const domain::Expense created =
        service_.addExpense(15000, 2, " \t\n\r\f\vОбед \t\n\r\f\v");

    EXPECT_EQ(expense_repo_.add_calls, 1);
    EXPECT_EQ(expense_repo_.last_added_description,
              std::optional<std::string>{"Обед"});
    EXPECT_EQ(created.id, std::int64_t{1});
    EXPECT_EQ(created.amount, std::int64_t{15000});
    EXPECT_EQ(created.category_id, std::int64_t{2});
    EXPECT_EQ(created.category_name, "Food");
    EXPECT_EQ(created.description, "Обед");
}

TEST_F(ExpenseServiceTest, AddExpenseAcceptsBoundaryPositiveAmounts) {
    const domain::Expense min_expense = service_.addExpense(1, 1, "Min");
    EXPECT_EQ(min_expense.amount, std::int64_t{1});

    constexpr std::int64_t kMaxAmount = std::numeric_limits<std::int64_t>::max();
    const domain::Expense max_expense =
        service_.addExpense(kMaxAmount, 1, "Max");
    EXPECT_EQ(max_expense.amount, kMaxAmount);
    EXPECT_EQ(expense_repo_.add_calls, 2);
}

TEST_F(ExpenseServiceTest,
       AddExpenseThrowsInvalidAmountForNonPositiveWithoutCallingRepo) {
    EXPECT_THROW(static_cast<void>(service_.addExpense(0, 1, "Zero")),
                 domain::InvalidExpenseAmount);
    EXPECT_THROW(static_cast<void>(service_.addExpense(-1, 1, "Negative")),
                 domain::InvalidExpenseAmount);
    EXPECT_THROW(
        static_cast<void>(service_.addExpense(
            std::numeric_limits<std::int64_t>::min(), 1, "Min")),
        domain::InvalidExpenseAmount);
    EXPECT_EQ(expense_repo_.add_calls, 0);
}

TEST_F(ExpenseServiceTest,
       AddExpenseThrowsInvalidCategoryForNonPositiveIdWithoutCallingRepo) {
    EXPECT_THROW(static_cast<void>(service_.addExpense(1000, 0, "Zero")),
                 domain::InvalidCategory);
    EXPECT_THROW(static_cast<void>(service_.addExpense(1000, -5, "Neg")),
                 domain::InvalidCategory);
    EXPECT_THROW(
        static_cast<void>(service_.addExpense(
            1000, std::numeric_limits<std::int64_t>::min(), "Min")),
        domain::InvalidCategory);
    EXPECT_EQ(expense_repo_.add_calls, 0);
}

TEST_F(ExpenseServiceTest,
       AddExpenseThrowsInvalidDescriptionForEmptyOrWhitespaceWithoutCallingRepo) {
    EXPECT_THROW(static_cast<void>(service_.addExpense(1000, 1, "")),
                 domain::InvalidExpenseDescription);
    EXPECT_THROW(static_cast<void>(service_.addExpense(1000, 1, " ")),
                 domain::InvalidExpenseDescription);
    EXPECT_THROW(static_cast<void>(service_.addExpense(1000, 1, "   ")),
                 domain::InvalidExpenseDescription);
    EXPECT_THROW(static_cast<void>(service_.addExpense(1000, 1, "\t\n\r\f\v")),
                 domain::InvalidExpenseDescription);
    EXPECT_EQ(expense_repo_.add_calls, 0);
}

TEST_F(ExpenseServiceTest, AddExpensePropagatesCategoryNotFound) {
    EXPECT_THROW(static_cast<void>(service_.addExpense(1000, 999, "Lunch")),
                 domain::CategoryNotFound);
    EXPECT_EQ(expense_repo_.add_calls, 1);
}

TEST_F(ExpenseServiceTest, RemoveExpenseDeletesExistingExpense) {
    const domain::Expense created = service_.addExpense(5000, 1, "Coffee");

    service_.removeExpense(created.id);

    EXPECT_EQ(expense_repo_.remove_calls, 1);
    EXPECT_EQ(expense_repo_.last_removed_id,
              std::optional<std::int64_t>{created.id});
    EXPECT_TRUE(service_.getAllExpenses().empty());
}

TEST_F(ExpenseServiceTest,
       RemoveExpenseThrowsInvalidIdForNonPositiveWithoutCallingRepo) {
    EXPECT_THROW(service_.removeExpense(0), domain::InvalidExpenseId);
    EXPECT_THROW(service_.removeExpense(-1), domain::InvalidExpenseId);
    EXPECT_THROW(
        service_.removeExpense(std::numeric_limits<std::int64_t>::min()),
        domain::InvalidExpenseId);
    EXPECT_EQ(expense_repo_.remove_calls, 0);
}

TEST_F(ExpenseServiceTest, RemoveExpensePropagatesExpenseNotFound) {
    EXPECT_THROW(service_.removeExpense(999), domain::ExpenseNotFound);
    EXPECT_EQ(expense_repo_.remove_calls, 1);
}

TEST_F(ExpenseServiceTest, GetAllExpensesReturnsEmptyAndPopulatedLists) {
    EXPECT_TRUE(service_.getAllExpenses().empty());
    EXPECT_EQ(expense_repo_.get_all_calls, 1);

    static_cast<void>(service_.addExpense(10000, 2, "Breakfast"));
    static_cast<void>(service_.addExpense(5500, 3, "Metro"));

    const std::vector<domain::Expense> all = service_.getAllExpenses();
    ASSERT_EQ(all.size(), std::size_t{2});
    EXPECT_EQ(all[0].description, "Breakfast");
    EXPECT_EQ(all[1].description, "Metro");
}

TEST_F(ExpenseServiceTest, GetExpensesByCategoryFiltersAndAllowsEmptyResult) {
    EXPECT_TRUE(service_.getExpensesByCategory(2).empty());
    EXPECT_EQ(expense_repo_.last_queried_category_id,
              std::optional<std::int64_t>{2});

    static_cast<void>(service_.addExpense(10000, 2, "Breakfast"));
    static_cast<void>(service_.addExpense(5500, 3, "Metro"));
    static_cast<void>(service_.addExpense(25000, 2, "Dinner"));

    const std::vector<domain::Expense> food = service_.getExpensesByCategory(2);
    ASSERT_EQ(food.size(), std::size_t{2});
    EXPECT_EQ(food[0].description, "Breakfast");
    EXPECT_EQ(food[1].description, "Dinner");

    EXPECT_TRUE(service_.getExpensesByCategory(999).empty());
}

TEST_F(ExpenseServiceTest,
       GetExpensesByCategoryThrowsInvalidCategoryWithoutCallingRepo) {
    EXPECT_THROW(static_cast<void>(service_.getExpensesByCategory(0)),
                 domain::InvalidCategory);
    EXPECT_THROW(static_cast<void>(service_.getExpensesByCategory(-2)),
                 domain::InvalidCategory);
    EXPECT_EQ(expense_repo_.get_by_category_calls, 0);
}

TEST_F(ExpenseServiceTest, GetExpensesSumReturnsZeroWhenEmpty) {
    EXPECT_EQ(service_.getExpensesSum(), std::int64_t{0});
    EXPECT_EQ(expense_repo_.get_all_calls, 1);
}

TEST_F(ExpenseServiceTest, GetExpensesSumComputesTotal) {
    static_cast<void>(service_.addExpense(10000, 2, "Breakfast"));
    static_cast<void>(service_.addExpense(5500, 3, "Metro"));
    static_cast<void>(service_.addExpense(2000, 1, "Misc"));

    EXPECT_EQ(service_.getExpensesSum(), std::int64_t{17500});
}

TEST_F(ExpenseServiceTest, GetExpensesSumByCategoryReturnsZeroWhenEmpty) {
    EXPECT_EQ(service_.getExpensesSum(2), std::int64_t{0});
    EXPECT_EQ(service_.getExpensesSum(999), std::int64_t{0});
    EXPECT_EQ(expense_repo_.get_by_category_calls, 2);
}

TEST_F(ExpenseServiceTest, GetExpensesSumByCategoryComputesTotal) {
    static_cast<void>(service_.addExpense(10000, 2, "Breakfast"));
    static_cast<void>(service_.addExpense(5500, 3, "Metro"));
    static_cast<void>(service_.addExpense(25000, 2, "Dinner"));
    static_cast<void>(service_.addExpense(2000, 1, "Misc"));

    EXPECT_EQ(service_.getExpensesSum(2), std::int64_t{35000});
    EXPECT_EQ(service_.getExpensesSum(3), std::int64_t{5500});
    EXPECT_EQ(service_.getExpensesSum(1), std::int64_t{2000});
}

TEST_F(ExpenseServiceTest,
       GetExpensesSumByCategoryThrowsInvalidCategoryWithoutCallingRepo) {
    EXPECT_THROW(static_cast<void>(service_.getExpensesSum(0)),
                 domain::InvalidCategory);
    EXPECT_THROW(static_cast<void>(service_.getExpensesSum(-2)),
                 domain::InvalidCategory);
    EXPECT_THROW(
        static_cast<void>(service_.getExpensesSum(
            std::numeric_limits<std::int64_t>::min())),
        domain::InvalidCategory);
    EXPECT_EQ(expense_repo_.get_by_category_calls, 0);
}

TEST_F(ExpenseServiceTest, GetBudgetStatusWithoutLimit) {
    const domain::BudgetStatus empty_status = service_.getBudgetStatus();
    EXPECT_EQ(empty_status.limit, std::nullopt);
    EXPECT_EQ(empty_status.spent, std::int64_t{0});
    EXPECT_EQ(empty_status.difference, std::nullopt);
    EXPECT_FALSE(empty_status.is_exceeded);

    static_cast<void>(service_.addExpense(15000, 2, "Lunch"));
    const domain::BudgetStatus status = service_.getBudgetStatus();
    EXPECT_EQ(status.limit, std::nullopt);
    EXPECT_EQ(status.spent, std::int64_t{15000});
    EXPECT_EQ(status.difference, std::nullopt);
    EXPECT_FALSE(status.is_exceeded);
}

TEST_F(ExpenseServiceTest, GetBudgetStatusUnderAtAndOverLimit) {
    budget_repo_.limit = 100000;

    static_cast<void>(service_.addExpense(40000, 2, "Groceries"));
    const domain::BudgetStatus under = service_.getBudgetStatus();
    EXPECT_EQ(under.limit, std::optional<std::int64_t>{100000});
    EXPECT_EQ(under.spent, std::int64_t{40000});
    EXPECT_EQ(under.difference, std::optional<std::int64_t>{60000});
    EXPECT_FALSE(under.is_exceeded);

    static_cast<void>(service_.addExpense(60000, 3, "Tickets"));
    const domain::BudgetStatus at_limit = service_.getBudgetStatus();
    EXPECT_EQ(at_limit.spent, std::int64_t{100000});
    EXPECT_EQ(at_limit.difference, std::optional<std::int64_t>{0});
    EXPECT_FALSE(at_limit.is_exceeded);

    static_cast<void>(service_.addExpense(25000, 1, "Extra"));
    const domain::BudgetStatus over = service_.getBudgetStatus();
    EXPECT_EQ(over.spent, std::int64_t{125000});
    EXPECT_EQ(over.difference, std::optional<std::int64_t>{25000});
    EXPECT_TRUE(over.is_exceeded);
}

TEST_F(ExpenseServiceTest, PropagatesStorageErrorsFromRepositories) {
    expense_repo_.throw_on_add = domain::StorageError("insert failed");
    EXPECT_THROW(static_cast<void>(service_.addExpense(1000, 1, "Test")),
                 domain::StorageError);

    expense_repo_.throw_on_remove = domain::StorageError("delete failed");
    EXPECT_THROW(service_.removeExpense(1), domain::StorageError);

    expense_repo_.throw_on_get_all = domain::StorageError("read failed");
    EXPECT_THROW(static_cast<void>(service_.getAllExpenses()),
                 domain::StorageError);
    EXPECT_THROW(static_cast<void>(service_.getExpensesSum()),
                 domain::StorageError);
    EXPECT_THROW(static_cast<void>(service_.getBudgetStatus()),
                 domain::StorageError);
    expense_repo_.throw_on_get_all.reset();

    expense_repo_.throw_on_get_by_category =
        domain::StorageError("filter failed");
    EXPECT_THROW(static_cast<void>(service_.getExpensesByCategory(1)),
                 domain::StorageError);
    EXPECT_THROW(static_cast<void>(service_.getExpensesSum(1)),
                 domain::StorageError);

    budget_repo_.throw_on_get = domain::StorageError("budget read failed");
    EXPECT_THROW(static_cast<void>(service_.getBudgetStatus()),
                 domain::StorageError);
}

}  // namespace