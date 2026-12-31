add_subdirectory(business_rules)
add_subdirectory(repository)
#add_subdirectory(ui)

add_executable(app main.cpp)
target_link_libraries(app PRIVATE Project::warnings Project::business_rules)


if(BUILD_TESTS)
    add_subdirectory(tests)
endif()