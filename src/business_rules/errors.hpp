#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>
namespace domain {

struct StorageError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct CategoryAlreadyExists : StorageError {
    explicit CategoryAlreadyExists(const std::string& name)
            : StorageError("Категория '" + name + "' уже существует") {}
};

struct InvalidCategoryName : StorageError {
    explicit InvalidCategoryName(const std::string& name)
            : StorageError("Некорректное имя категории: '" + name + "'") {}
};

struct CategoryNotFound : StorageError {
    explicit CategoryNotFound(const std::string& name)
            : StorageError("Категория '" + name + "' не существует") {}

    explicit CategoryNotFound(std::int64_t id)
            : StorageError("Категория с id " + std::to_string(id) +
                           " не существует") {}
};
}  // namespace domain
