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

struct InvalidCategory : ValidationError {
    explicit InvalidCategory(std::int64_t id)
            : ValidationError("Некорректный id категории: " +
                              std::to_string(id)) {}
};

struct InvalidCategoryName : ValidationError {
    explicit InvalidCategoryName()
            : ValidationError("Имя категории не должно быть пустым") {}

    explicit InvalidCategoryName(const std::string& reason)
            : ValidationError("Некорректное имя категории: " + reason) {}
};

struct ProtectedCategory : DomainError {
    ProtectedCategory()
            : DomainError("Категорию по умолчанию нельзя удалить") {}
};

struct InvalidExpenseAmount : ValidationError {
    explicit InvalidExpenseAmount(std::int64_t amount)
            : ValidationError(
                  "Сумма расхода должна быть больше 0, получено: " +
                  std::to_string(amount)) {}
};

struct InvalidExpenseDescription : ValidationError {
    explicit InvalidExpenseDescription()
            : ValidationError("Описание расхода не должно быть пустым") {}

    explicit InvalidExpenseDescription(const std::string& reason)
            : ValidationError("Некорректное описание расхода: " + reason) {}
};

struct InvalidExpenseId : ValidationError {
    explicit InvalidExpenseId(std::int64_t id)
            : ValidationError("Некорректный id расхода: " +
                              std::to_string(id)) {}
};

}  // namespace domain
