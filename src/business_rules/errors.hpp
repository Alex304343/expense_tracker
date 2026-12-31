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

struct InvalidExpenseData : StorageError {
    explicit InvalidExpenseData(const std::string& details)
            : StorageError("Некорректные данные расхода: " + details) {}
};

struct ExpenseNotFound : StorageError {
    explicit ExpenseNotFound(std::int64_t id)
            : StorageError("Расход с id " + std::to_string(id) +
                           " не существует") {}
};

struct BudgetLimitNotSet : StorageError {
    BudgetLimitNotSet() : StorageError("Лимит бюджета не установлен") {}
};

struct DomainError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct ValidationError : DomainError {
    using DomainError::DomainError;
};

struct InvalidBudgetAmount : ValidationError {
    explicit InvalidBudgetAmount(std::int64_t amount)
            : ValidationError("Лимит должен быть больше 0, получено: " +
                              std::to_string(amount)) {}
};


}  // namespace domain
