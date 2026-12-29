add_subdirectory(business_rules)
#add_subdirectory(repository)
#add_subdirectory(ui)

add_executable(app main.cpp)
target_link_libraries(app PRIVATE Project::warnings)


if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()