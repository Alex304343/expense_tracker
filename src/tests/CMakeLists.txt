find_package(GTest 1.14.0 REQUIRED)

add_executable(tests 
    test.cpp
)

target_link_libraries(tests PRIVATE
    Project::repository
    Project::warnings
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(tests)
