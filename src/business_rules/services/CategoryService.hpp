#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "business_rules/Models.hpp"
#include "business_rules/repositories/ICategoryRepository.hpp"

namespace domain {

class CategoryService {
   public:
    explicit CategoryService(ICategoryRepository& category_rep) noexcept
            : category_rep_(category_rep) {}
    ~CategoryService() = default;
    CategoryService(const CategoryService&) = delete;
    CategoryService& operator=(const CategoryService&) = delete;
    CategoryService(CategoryService&&) = delete;
    CategoryService& operator=(CategoryService&&) = delete;

    Category addCategory(const std::string& name);
    void removeCategory(std::int64_t category_id);
    std::vector<Category> getAllCategories() const;

   private:
    ICategoryRepository& category_rep_;
};
}  // namespace domain
