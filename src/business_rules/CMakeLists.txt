add_library(business_rules STATIC)
add_library(Project::business_rules ALIAS business_rules)

target_sources(business_rules
    PRIVATE
        services/BudgetService.cpp
        services/CategoryService.cpp
        services/ExpenseService.cpp

    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/.. # чтобы писать #include "business_rules/example.hpp"
        FILES
            errors.hpp
            Models.hpp
            repositories/IBudgetRepository.hpp
            repositories/ICategoryRepository.hpp
            repositories/IExpenseRepository.hpp
            services/BudgetService.hpp
            services/CategoryService.hpp
            services/ExpenseService.hpp
)

target_link_libraries(business_rules
    PRIVATE
        Project::warnings
)
