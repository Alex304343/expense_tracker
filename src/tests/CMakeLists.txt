find_package(GTest 1.14.0 REQUIRED)
find_package(SQLiteCpp 3.3.1 REQUIRED)

add_executable(tests
    BudgetRepository_test.cpp
    BudgetService_test.cpp
    CategoryRepository_test.cpp
    CategoryService_test.cpp
    ExpenseRepository_test.cpp
    ExpenseService_test.cpp
)

target_compile_definitions(tests PRIVATE
    INIT_SQL_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../repository/sql/init.sql"
)

target_link_libraries(tests PRIVATE
    Project::business_rules
    Project::repository
    Project::warnings
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(tests)
