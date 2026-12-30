find_package(SQLiteCpp 3.3.1 REQUIRED)

add_library(repository STATIC)
add_library(Project::repository ALIAS repository)

target_sources(repository
    PRIVATE
        BudgetRepository.cpp
        CategoryRepository.cpp
        ExpenseRepository.cpp
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/.. # чтобы писать #include "repository/example.hpp"
        FILES
            BudgetRepository.hpp
            CategoryRepository.hpp
            ExpenseRepository.hpp
)

target_link_libraries(repository 
    PRIVATE 
        Project::warnings 
    PUBLIC
        Project::business_rules
        SQLiteCpp
)
