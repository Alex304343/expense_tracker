#include "repository/CategoryRepository.hpp"

#include <SQLiteCpp/SQLiteCpp.h>
#include <gtest/gtest.h>

#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "business_rules/repositories/ICategoryRepository.hpp"
#include "business_rules/Models.hpp"
#include "business_rules/errors.hpp"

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

class CategoryRepositoryTest : public ::testing::Test {
   protected:
    CategoryRepositoryTest()
            : db_(":memory:", SQLite::OPEN_READWRITE | SQLite::OPEN_CREATE),
              repo_(db_) {}

    void SetUp() override {
        const std::string init_sql = loadInitSql();
        ASSERT_FALSE(init_sql.empty())
            << "Failed to read init.sql from: " << INIT_SQL_PATH;
        db_.exec(init_sql);
    }

    std::int64_t countCategories() const {
        SQLite::Statement query(db_, "SELECT COUNT(*) FROM categories;");
        EXPECT_TRUE(query.executeStep());
        return query.getColumn(0).getInt64();
    }

    SQLite::Database db_;
    repository::CategoryRepository repo_;
};

TEST_F(CategoryRepositoryTest,
       GetAllCategoriesContainsDefaultCategoryInitially) {
    const std::vector<domain::Category> categories = repo_.getAllCategories();

    ASSERT_EQ(categories.size(), std::size_t{1});
    EXPECT_EQ(categories[0].id, std::int64_t{1});
    EXPECT_EQ(categories[0].name, "Без категории");
}

TEST_F(CategoryRepositoryTest, AddCategoryPersistsRowAndReturnsId) {
    const std::int64_t id = repo_.addCategory("Food");
    EXPECT_GT(id, std::int64_t{1});

    SQLite::Statement query(db_,
                            "SELECT id, name FROM categories WHERE id = ?;");
    query.bind(1, id);
    ASSERT_TRUE(query.executeStep());
    EXPECT_EQ(query.getColumn(0).getInt64(), id);
    EXPECT_EQ(query.getColumn(1).getString(), "Food");
    EXPECT_FALSE(query.executeStep());
}

TEST_F(CategoryRepositoryTest,
       AddMultipleCategoriesAssignsUniqueIdsAndOrdersById) {
    const std::int64_t food_id = repo_.addCategory("Food");
    const std::int64_t transport_id = repo_.addCategory("Transport");
    const std::int64_t other_id = repo_.addCategory("Other");

    EXPECT_LT(std::int64_t{1}, food_id);
    EXPECT_LT(food_id, transport_id);
    EXPECT_LT(transport_id, other_id);

    const std::vector<domain::Category> categories = repo_.getAllCategories();
    ASSERT_EQ(categories.size(), std::size_t{4});
    EXPECT_EQ(categories[0].id, std::int64_t{1});
    EXPECT_EQ(categories[1].id, food_id);
    EXPECT_EQ(categories[1].name, "Food");
    EXPECT_EQ(categories[2].id, transport_id);
    EXPECT_EQ(categories[2].name, "Transport");
    EXPECT_EQ(categories[3].id, other_id);
    EXPECT_EQ(categories[3].name, "Other");
}

TEST_F(CategoryRepositoryTest, AddCategorySupportsUtf8Names) {
    const std::int64_t food_id = repo_.addCategory("Еда");
    const std::int64_t transport_id = repo_.addCategory("Транспорт");

    const std::vector<domain::Category> categories = repo_.getAllCategories();
    ASSERT_EQ(categories.size(), std::size_t{3});
    EXPECT_EQ(categories[1].id, food_id);
    EXPECT_EQ(categories[1].name, "Еда");
    EXPECT_EQ(categories[2].id, transport_id);
    EXPECT_EQ(categories[2].name, "Транспорт");
}

TEST_F(CategoryRepositoryTest, AddCategoryThrowsAlreadyExistsOnDuplicate) {
    repo_.addCategory("Food");
    EXPECT_EQ(countCategories(), std::int64_t{2});

    try {
        repo_.addCategory("Food");
        FAIL() << "Expected domain::CategoryAlreadyExists";
    } catch (const domain::CategoryAlreadyExists& e) {
        const std::string message = e.what();
        EXPECT_NE(message.find("уже существует"), std::string::npos)
            << "Unexpected error message: " << message;
    }

    EXPECT_THROW(repo_.addCategory("Без категории"),
                 domain::CategoryAlreadyExists);
    EXPECT_EQ(countCategories(), std::int64_t{2});
}

TEST_F(CategoryRepositoryTest,
       AddCategoryThrowsInvalidCategoryNameOnEmptyOrSpaces) {
    EXPECT_THROW(repo_.addCategory(""), domain::InvalidCategoryName);
    EXPECT_THROW(repo_.addCategory(" "), domain::InvalidCategoryName);
    EXPECT_THROW(repo_.addCategory("   "), domain::InvalidCategoryName);
    EXPECT_EQ(countCategories(), std::int64_t{1});
}

TEST_F(CategoryRepositoryTest, RemoveCategoryDeletesExistingCategory) {
    const std::int64_t food_id = repo_.addCategory("Food");
    const std::int64_t transport_id = repo_.addCategory("Transport");

    repo_.removeCategory(food_id);

    const std::vector<domain::Category> categories = repo_.getAllCategories();
    ASSERT_EQ(categories.size(), std::size_t{2});
    EXPECT_EQ(categories[0].id, std::int64_t{1});
    EXPECT_EQ(categories[1].id, transport_id);
    EXPECT_EQ(categories[1].name, "Transport");
}

TEST_F(CategoryRepositoryTest, RemoveCategoryThrowsNotFoundForMissingId) {
    EXPECT_THROW(repo_.removeCategory(999), domain::CategoryNotFound);

    const std::int64_t food_id = repo_.addCategory("Food");
    repo_.removeCategory(food_id);
    EXPECT_THROW(repo_.removeCategory(food_id), domain::CategoryNotFound);
}

TEST_F(CategoryRepositoryTest,
       RemoveCategoryResetsLinkedExpensesToDefaultCategory) {
    const std::int64_t food_id = repo_.addCategory("Food");

    SQLite::Statement insert_expense(
        db_,
        "INSERT INTO expenses (amount, category_id, description) "
        "VALUES (?, ?, ?);");
    insert_expense.bind(1, std::int64_t{25000});
    insert_expense.bind(2, food_id);
    insert_expense.bind(3, "Обед");
    insert_expense.exec();
    const std::int64_t expense_id = db_.getLastInsertRowid();

    repo_.removeCategory(food_id);

    SQLite::Statement check_expense(
        db_, "SELECT category_id FROM expenses WHERE id = ?;");
    check_expense.bind(1, expense_id);
    ASSERT_TRUE(check_expense.executeStep());
    EXPECT_EQ(check_expense.getColumn(0).getInt64(), std::int64_t{1});
}

TEST_F(CategoryRepositoryTest, CategoriesPersistAcrossRepositoryInstances) {
    std::int64_t created_id = 0;
    {
        repository::CategoryRepository writer(db_);
        created_id = writer.addCategory("Subscriptions");
    }

    repository::CategoryRepository reader(db_);
    const std::vector<domain::Category> categories = reader.getAllCategories();
    ASSERT_EQ(categories.size(), std::size_t{2});
    EXPECT_EQ(categories[1].id, created_id);
    EXPECT_EQ(categories[1].name, "Subscriptions");
}

TEST_F(CategoryRepositoryTest, WorksThroughICategoryRepositoryInterface) {
    domain::ICategoryRepository& interface_ref = repo_;

    const std::int64_t id = interface_ref.addCategory("Health");
    const std::vector<domain::Category> after_add =
        interface_ref.getAllCategories();
    ASSERT_EQ(after_add.size(), std::size_t{2});
    EXPECT_EQ(after_add[1].id, id);
    EXPECT_EQ(after_add[1].name, "Health");

    interface_ref.removeCategory(id);
    const std::vector<domain::Category> after_remove =
        interface_ref.getAllCategories();
    EXPECT_EQ(after_remove.size(), std::size_t{1});
}

TEST(CategoryRepositoryWithoutSchemaTest,
     ThrowsStorageErrorWhenCategoriesTableMissing) {
    SQLite::Database db(":memory:",
                        SQLite::OPEN_READWRITE | SQLite::OPEN_CREATE);
    repository::CategoryRepository repo(db);

    EXPECT_THROW(static_cast<void>(repo.addCategory("Food")),
                 domain::StorageError);
    EXPECT_THROW(repo.removeCategory(1), domain::StorageError);
    EXPECT_THROW(static_cast<void>(repo.getAllCategories()),
                 domain::StorageError);
}

}  // namespace