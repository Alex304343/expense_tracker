find_package(SQLiteCpp 3.3.1 REQUIRED)

add_library(repository STATIC)
add_library(Project::repository ALIAS repository)

target_sources(repository
    PRIVATE
        BudgetRepository.cpp
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/.. # чтобы писать #include "repository/example.hpp
        FILES
            BudgetRepository.hpp
            IBudgetRepository.hpp
            ICategoryRepository.hpp
            IExpenseRepository.hpp
            Models.hpp
)

target_link_libraries(repository 
    PRIVATE 
        Project::warnings 
    PUBLIC
        SQLiteCpp
)
