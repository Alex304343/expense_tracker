#include "CategoryService.hpp"

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "business_rules/errors.hpp"
#include "business_rules/repositories/ICategoryRepository.hpp"

namespace domain {

Category CategoryService::addCategory(const std::string& name) {
    if (name.empty())
        throw InvalidCategoryName();

    static constexpr std::string_view whitespace = " \t\n\r\f\v";
    std::size_t start = name.find_first_not_of(whitespace);
    if (start == std::string::npos) {
        // Строка состоит только из пробелов
        throw InvalidCategoryName(
            "Имя категории не должно состоять только из пробелов");
    }

    std::size_t end = name.find_last_not_of(whitespace);
    std::string trimmed = name.substr(start, end - start + 1);

    std::int64_t id = category_rep_.addCategory(trimmed);

    return Category{id, std::move(trimmed)};
}
void CategoryService::removeCategory(std::int64_t category_id) {
    if (category_id <= 0)
        throw InvalidCategory(category_id);
    if (category_id == 1)
        throw ProtectedCategory();  // нельзя удалить категорию "Без категории"
    category_rep_.removeCategory(category_id);
}
std::vector<Category> CategoryService::getAllCategories() const {
    return category_rep_.getAllCategories();
}

}  // namespace domain
