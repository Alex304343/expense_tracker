add_library(ui STATIC)
add_library(Project::ui ALIAS ui)

target_sources(ui
    PRIVATE
        window.cpp
        button.cpp
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/.. # чтобы писать #include "ui/example.hpp
        FILES
            window.hpp
            button.hpp
)

target_link_libraries(ui 
    PRIVATE 
        Project::warnings 
        Project::business_rules
)
