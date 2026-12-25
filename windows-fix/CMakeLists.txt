cmake_minimum_required(VERSION 3.16)
project(ViceGrid3D LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(WIN32)
    add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

if(MSVC)
    add_compile_options(/W4 /O2)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -O3)
endif()

find_package(OpenGL REQUIRED)
find_package(glfw3 3.3 QUIET)

if(NOT glfw3_FOUND)
    message(STATUS "System glfw3 not found; attempting FetchContent (requires internet).")
    include(FetchContent)
    FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG 3.3.9
    )
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(glfw)
endif()

# Include the OpenGL 3.3 function loader in the actual executable.
set(GAME_SOURCES
    src/main.cpp
    src/Engine.cpp
    src/Shader.cpp
    src/Texture.cpp
    src/Mesh.cpp
    src/City.cpp
    src/Entities.cpp
    src/DayNight.cpp
    src/HUD.cpp
    src/Audio.cpp
    src/gl_loader.cpp
)

# Embed all GLSL sources so downloading only ViceGrid.exe is enough to launch it.
file(READ "${CMAKE_SOURCE_DIR}/shaders/world.vert" WORLD_VERT)
file(READ "${CMAKE_SOURCE_DIR}/shaders/world.frag" WORLD_FRAG)
file(READ "${CMAKE_SOURCE_DIR}/shaders/sky.vert" SKY_VERT)
file(READ "${CMAKE_SOURCE_DIR}/shaders/sky.frag" SKY_FRAG)
file(READ "${CMAKE_SOURCE_DIR}/shaders/hud.vert" HUD_VERT)
file(READ "${CMAKE_SOURCE_DIR}/shaders/hud.frag" HUD_FRAG)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generated")
configure_file(src/EmbeddedShaders.hpp.in "${CMAKE_CURRENT_BINARY_DIR}/generated/EmbeddedShaders.hpp" @ONLY)

add_executable(vice_grid_3d ${GAME_SOURCES})
target_include_directories(vice_grid_3d PRIVATE src "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_link_libraries(vice_grid_3d PRIVATE OpenGL::GL glfw)

if(UNIX AND NOT APPLE)
    target_link_libraries(vice_grid_3d PRIVATE dl m pthread)
endif()

# Keep the loose shader files in the portable ZIP as well.
add_custom_command(TARGET vice_grid_3d POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/shaders $<TARGET_FILE_DIR:vice_grid_3d>/shaders
)
