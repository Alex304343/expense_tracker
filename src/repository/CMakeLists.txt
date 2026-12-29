add_library(repository STATIC)
add_library(Project::repository ALIAS repository)

target_sources(repository
    PRIVATE
        window.cpp
        button.cpp
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/.. # чтобы писать #include "repository/example.hpp
        FILES
            window.hpp
            button.hpp
)

target_link_libraries(repository 
    PRIVATE 
        Project::warnings 
)
