add_library(business_rules INTERFACE)
add_library(Project::business_rules ALIAS business_rules)

target_sources(business_rules
    INTERFACE
        FILE_SET HEADERS
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/.. # чтобы писать #include "business_rules/example.hpp"
        FILES
            errors.hpp
            Models.hpp
            repositories/IBudgetRepository.hpp
            repositories/ICategoryRepository.hpp
            repositories/IExpenseRepository.hpp
)

target_link_libraries(business_rules
    INTERFACE
        Project::warnings
)
