#pragma once

#include <cstdint>
#include <optional>


class IRepository {
   public:
    IRepository() = default;
    virtual ~IRepository() = default;
    IRepository(const IRepository&) = delete;
    IRepository& operator=(const IRepository&) = delete;
    IRepository(IRepository&&) = delete;
    IRepository& operator=(IRepository&&) = delete;

    // --- Бюджет ---
    virtual void setBudgetLimit(std::int64_t limit_amount) = 0;
    virtual std::optional<std::int64_t> getBudgetLimit() const = 0;
};
