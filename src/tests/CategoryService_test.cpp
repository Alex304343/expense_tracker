#include "business_rules/services/CategoryService.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <vector>

#include "business_rules/Models.hpp"
#include "business_rules/errors.hpp"
#include "business_rules/repositories/ICategoryRepository.hpp"

namespace {

class CategoryRepositoryFake : public domain::ICategoryRepository {
   public:
    CategoryRepositoryFake() : categories{{1, "Без категории"}} {}

    std::int64_t addCategory(const std::string& name) override {
        ++add_calls;
        last_added_name = name;
        if (throw_on_add.has_value())
            throw *throw_on_add;
        for (const domain::Category& category : categories) {
            if (category.name == name)
                throw domain::CategoryAlreadyExists(name);
        }
        const std::int64_t id = next_id++;
        categories.push_back(domain::Category{id, name});
        return id;
    }

    void removeCategory(std::int64_t category_id) override {
        ++remove_calls;
        last_removed_id = category_id;
        if (throw_on_remove.has_value())
            throw *throw_on_remove;
        const auto it = std::find_if(
            categories.begin(), categories.end(),
            [category_id](const domain::Category& category) {
                return category.id == category_id;
            });
        if (it == categories.end())
            throw domain::CategoryNotFound(category_id);
        categories.erase(it);
    }

    std::vector<domain::Category> getAllCategories() const override {
        ++get_all_calls;
        if (throw_on_get_all.has_value())
            throw *throw_on_get_all;
        return categories;
    }

    std::vector<domain::Category> categories;
    std::int64_t next_id = 2;
    int add_calls = 0;
    int remove_calls = 0;
    mutable int get_all_calls = 0;
    std::optional<std::string> last_added_name;
    std::optional<std::int64_t> last_removed_id;
    std::optional<domain::StorageError> throw_on_add;
    std::optional<domain::StorageError> throw_on_remove;
    std::optional<domain::StorageError> throw_on_get_all;
};

class CategoryServiceTest : public ::testing::Test {
   protected:
    CategoryServiceTest() : service_(repo_) {}

    CategoryRepositoryFake repo_;
    domain::CategoryService service_;
};

TEST_F(CategoryServiceTest, GetAllCategoriesReturnsCategoriesFromRepository) {
    const std::vector<domain::Category> result = service_.getAllCategories();

    EXPECT_EQ(repo_.get_all_calls, 1);
    ASSERT_EQ(result.size(), std::size_t{1});
    EXPECT_EQ(result[0].id, std::int64_t{1});
    EXPECT_EQ(result[0].name, "Без категории");
}

TEST_F(CategoryServiceTest, AddCategoryStoresAndReturnsCreatedCategory) {
    const domain::Category created = service_.addCategory("Food");

    EXPECT_EQ(repo_.add_calls, 1);
    EXPECT_EQ(repo_.last_added_name, std::optional<std::string>{"Food"});
    EXPECT_EQ(created.id, std::int64_t{2});
    EXPECT_EQ(created.name, "Food");

    const std::vector<domain::Category> all = service_.getAllCategories();
    ASSERT_EQ(all.size(), std::size_t{2});
    EXPECT_EQ(all[1].id, created.id);
    EXPECT_EQ(all[1].name, "Food");
}

TEST_F(CategoryServiceTest, AddCategoryTrimsLeadingAndTrailingWhitespace) {
    const domain::Category created =
        service_.addCategory(" \t\n\r\f\vFood \t\n\r\f\v");

    EXPECT_EQ(repo_.add_calls, 1);
    EXPECT_EQ(repo_.last_added_name, std::optional<std::string>{"Food"});
    EXPECT_EQ(created.name, "Food");

    const domain::Category with_inner_space =
        service_.addCategory("  Fast Food  ");
    EXPECT_EQ(repo_.last_added_name, std::optional<std::string>{"Fast Food"});
    EXPECT_EQ(with_inner_space.name, "Fast Food");
}

TEST_F(CategoryServiceTest, AddCategorySupportsUtf8Names) {
    const domain::Category created = service_.addCategory("  Еда и напитки  ");

    EXPECT_EQ(repo_.add_calls, 1);
    EXPECT_EQ(repo_.last_added_name,
              std::optional<std::string>{"Еда и напитки"});
    EXPECT_EQ(created.name, "Еда и напитки");
}

TEST_F(CategoryServiceTest,
       AddCategoryThrowsInvalidCategoryNameForEmptyStringWithoutCallingRepo) {
    EXPECT_THROW(static_cast<void>(service_.addCategory("")),
                 domain::InvalidCategoryName);
    EXPECT_EQ(repo_.add_calls, 0);
    EXPECT_EQ(repo_.categories.size(), std::size_t{1});
}

TEST_F(CategoryServiceTest,
       AddCategoryThrowsInvalidCategoryNameForWhitespaceOnlyWithoutCallingRepo) {
    EXPECT_THROW(static_cast<void>(service_.addCategory(" ")),
                 domain::InvalidCategoryName);
    EXPECT_THROW(static_cast<void>(service_.addCategory("   ")),
                 domain::InvalidCategoryName);
    EXPECT_THROW(static_cast<void>(service_.addCategory("\t\n\r\f\v")),
                 domain::InvalidCategoryName);
    EXPECT_EQ(repo_.add_calls, 0);
    EXPECT_EQ(repo_.categories.size(), std::size_t{1});
}

TEST_F(CategoryServiceTest,
       AddCategoryPropagatesCategoryAlreadyExistsAfterTrimming) {
    static_cast<void>(service_.addCategory("Food"));

    EXPECT_THROW(static_cast<void>(service_.addCategory("  Food  ")),
                 domain::CategoryAlreadyExists);
    EXPECT_EQ(repo_.add_calls, 2);
    EXPECT_EQ(repo_.last_added_name, std::optional<std::string>{"Food"});
    EXPECT_EQ(repo_.categories.size(), std::size_t{2});
}

TEST_F(CategoryServiceTest, RemoveCategoryDeletesExistingCategory) {
    const domain::Category created = service_.addCategory("Food");

    service_.removeCategory(created.id);

    EXPECT_EQ(repo_.remove_calls, 1);
    EXPECT_EQ(repo_.last_removed_id, std::optional<std::int64_t>{created.id});
    EXPECT_EQ(service_.getAllCategories().size(), std::size_t{1});
}

TEST_F(CategoryServiceTest,
       RemoveCategoryThrowsInvalidCategoryForNonPositiveIdWithoutCallingRepo) {
    EXPECT_THROW(service_.removeCategory(0), domain::InvalidCategory);
    EXPECT_THROW(service_.removeCategory(-1), domain::InvalidCategory);
    EXPECT_THROW(
        service_.removeCategory(std::numeric_limits<std::int64_t>::min()),
        domain::InvalidCategory);
    EXPECT_EQ(repo_.remove_calls, 0);
}

TEST_F(CategoryServiceTest,
       RemoveCategoryThrowsProtectedCategoryForDefaultIdWithoutCallingRepo) {
    EXPECT_THROW(service_.removeCategory(1), domain::ProtectedCategory);
    EXPECT_EQ(repo_.remove_calls, 0);
    ASSERT_EQ(repo_.categories.size(), std::size_t{1});
    EXPECT_EQ(repo_.categories[0].id, std::int64_t{1});
}

TEST_F(CategoryServiceTest, RemoveCategoryPropagatesCategoryNotFound) {
    EXPECT_THROW(service_.removeCategory(999), domain::CategoryNotFound);
    EXPECT_EQ(repo_.remove_calls, 1);
    EXPECT_EQ(repo_.last_removed_id, std::optional<std::int64_t>{999});
}

TEST_F(CategoryServiceTest, PropagatesStorageErrorsFromRepository) {
    repo_.throw_on_add = domain::StorageError("insert failed");
    EXPECT_THROW(static_cast<void>(service_.addCategory("Food")),
                 domain::StorageError);
    EXPECT_EQ(repo_.add_calls, 1);

    repo_.throw_on_get_all = domain::StorageError("read failed");
    EXPECT_THROW(static_cast<void>(service_.getAllCategories()),
                 domain::StorageError);
    EXPECT_EQ(repo_.get_all_calls, 1);

    repo_.throw_on_remove = domain::StorageError("delete failed");
    EXPECT_THROW(service_.removeCategory(2), domain::StorageError);
    EXPECT_EQ(repo_.remove_calls, 1);
}

}  // namespace