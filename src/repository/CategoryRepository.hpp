#pragma once

#include <SQLiteCpp/SQLiteCpp.h>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "business_rules/ICategoryRepository.hpp"
#include "business_rules/Models.hpp"

namespace repository {
class CategoryRepository : public domain::ICategoryRepository {
   public:
    CategoryRepository(SQLite::Database& db) : db_(db) {}
    ~CategoryRepository() override = default;
    CategoryRepository(const CategoryRepository&) = delete;
    CategoryRepository& operator=(const CategoryRepository&) = delete;
    CategoryRepository(CategoryRepository&&) = delete;
    CategoryRepository& operator=(CategoryRepository&&) = delete;

    // --- Категории ---
    std::int64_t addCategory(const std::string& name) override;
    bool removeCategory(std::int64_t category_id) override;
    std::vector<domain::Category> getAllCategories() const override;

   private:
    SQLite::Database& db_;
};
}  // namespace repository