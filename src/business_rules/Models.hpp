#pragma once

#include <chrono>
#include <cstdint>
#include <string>

namespace domain {
struct Category {
    std::int64_t id = 0;
    std::string name;
};

struct Expense {
    std::int64_t id = 0;
    std::int64_t amount = 0;  // в копейках
    std::int64_t category_id = 1;
    std::string category_name;
    std::string description;
    std::chrono::system_clock::time_point created_at;
};
}  // namespace domain