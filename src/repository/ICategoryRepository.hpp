#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "Models.hpp"

namespace repository {
class ICategoryRepository {
   public:
    ICategoryRepository() = default;
    virtual ~ICategoryRepository() = default;
    ICategoryRepository(const ICategoryRepository&) = delete;
    ICategoryRepository& operator=(const ICategoryRepository&) = delete;
    ICategoryRepository(ICategoryRepository&&) = delete;
    ICategoryRepository& operator=(ICategoryRepository&&) = delete;

    // --- Категории ---
    virtual std::int64_t addCategory(const std::string& name) = 0;
    virtual bool removeCategory(std::int64_t category_id) = 0;
    virtual std::vector<Category> getAllCategories() const = 0;
};
}  // namespace repository