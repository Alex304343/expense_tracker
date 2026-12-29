#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "Models.hpp"

class IRepository {
   public:
    IRepository() = default;
    virtual ~IRepository() = default;
    IRepository(const IRepository&) = delete;
    IRepository& operator=(const IRepository&) = delete;
    IRepository(IRepository&&) = delete;
    IRepository& operator=(IRepository&&) = delete;

    // --- Категории ---
    virtual std::int64_t addCategory(const std::string& name) = 0;
    virtual bool removeCategory(std::int64_t category_id) = 0;
    virtual std::vector<Category> getAllCategories() const = 0;
};
