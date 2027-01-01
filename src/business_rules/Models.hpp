#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>

namespace domain {
struct Category {
    std::int64_t id = 0;
    std::string name;
};

struct Expense {
    std::int64_t id = 0;
    std::int64_t amount = 1;  // в копейках
    std::int64_t category_id = 0;
    std::string category_name;
    std::string description;
    std::chrono::system_clock::time_point created_at;

    Expense() = default;

    Expense(std::int64_t id, std::int64_t amount, std::int64_t category_id,
            std::string category_name, std::string description,
            std::chrono::system_clock::time_point created_at =
                std::chrono::floor<std::chrono::minutes>(
                    std::chrono::system_clock::now()))
            : id(id),
              amount(amount),
              category_id(category_id),
              category_name(std::move(category_name)),
              description(std::move(description)),
              created_at(std::chrono::floor<std::chrono::minutes>(created_at)) {
    }
};
struct BudgetStatus {
    std::optional<std::int64_t> limit;  // nullopt, если лимит не задан
    std::int64_t spent = 0;
    std::optional<std::int64_t>
        difference;            // Разница между лимитом и потраченным
    bool is_exceeded = false;  // spent > limit
};
}  // namespace domain