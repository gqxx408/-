cmake_minimum_required(VERSION 3.10)
project(TerritoryWar3D LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Source files
set(SOURCES
    main.cpp
    game.cpp
    island.cpp
    player.cpp
    factory.cpp
    bridge.cpp
    renderer.cpp
)

set(HEADERS
    game_types.h
    game.h
    island.h
    player.h
    factory.h
    bridge.h
    renderer.h
)

add_executable(territory_war ${SOURCES} ${HEADERS})

# Find required packages
find_package(OpenGL REQUIRED)
find_package(glfw3 3.3 REQUIRED)
find_package(GLEW REQUIRED)

target_include_directories(territory_war PRIVATE ${GLEW_INCLUDE_DIRS})
target_link_libraries(territory_war PRIVATE
    ${OPENGL_LIBRARIES}
    glfw
    GLEW::GLEW
)

# Platform-specific settings
if(WIN32)
    target_link_libraries(territory_war PRIVATE ws2_32)
endif()

if(UNIX AND NOT APPLE)
    target_link_libraries(territory_war PRIVATE pthread)
endif()

# Install target
install(TARGETS territory_war DESTINATION bin)
