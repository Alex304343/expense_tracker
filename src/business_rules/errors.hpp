#pragma once

#include <stdexcept>
namespace domain {

struct CategoryNotFound : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct CategoryAlreadyExists : std::runtime_error {
    using std::runtime_error::runtime_error;
};
}  // namespace domain
