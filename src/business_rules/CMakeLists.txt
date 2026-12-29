add_library(business_rules STATIC)
add_library(Project::business_rules ALIAS business_rules)

target_sources(business_rules
    PRIVATE
        window.cpp
        button.cpp
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/.. # чтобы писать #include "business_rules/example.hpp
        FILES
            window.hpp
            button.hpp
)

target_link_libraries(business_rules 
    PRIVATE 
        Project::warnings
        Project::repository 
)
