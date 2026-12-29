add_library(ui STATIC)
add_library(Project::ui ALIAS ui)

target_sources(ui
    PRIVATE
        ConsoleUI.cpp
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/.. # чтобы писать #include "ui/example.hpp"
        FILES
            ConsoleUI.hpp
)

target_link_libraries(ui 
    PRIVATE 
        Project::warnings 
        Project::business_rules
)
