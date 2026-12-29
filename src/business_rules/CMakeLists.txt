add_library(business_rules INTERFACE)
add_library(Project::business_rules ALIAS business_rules)

target_sources(business_rules
    INTERFACE
        FILE_SET HEADERS
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/.. # чтобы писать #include "business_rules/example.hpp"
        FILES
            errors.hpp
            IBudgetRepository.hpp
            ICategoryRepository.hpp
            IExpenseRepository.hpp
            Models.hpp
)

target_link_libraries(business_rules
    INTERFACE
        Project::warnings
)
