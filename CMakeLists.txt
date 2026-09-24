cmake_minimum_required(VERSION 3.16)
project(BroDuel LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Prefer a system Raylib (package managers). Otherwise fetch the 5.5 sources.
find_package(raylib 5 QUIET)

if(NOT raylib_FOUND)
    include(FetchContent)
    set(FETCHCONTENT_QUIET OFF)
    FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 5.5
        GIT_SHALLOW TRUE
    )
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(raylib)
endif()

add_executable(BroDuel
    src/main.cpp
    src/Game.cpp
    src/Player.cpp
    src/Projectile.cpp
    src/Arena.cpp
    src/ParticleSystem.cpp
    src/CameraController.cpp
    src/systems/Combat.cpp
    src/utils/AudioBank.cpp
)

target_include_directories(BroDuel PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(BroDuel PRIVATE raylib)

if(UNIX AND NOT APPLE)
    # Clock, threads, and libm are pulled in by raylib on most distros, but
    # linking them explicitly keeps static raylib builds happy.
    target_link_libraries(BroDuel PRIVATE m)
endif()

if(MSVC)
    target_compile_options(BroDuel PRIVATE /W4)
else()
    target_compile_options(BroDuel PRIVATE -Wall -Wextra)
endif()

# Keep the binary next to a copy of assets/ so future textures and sounds
# can be loaded with a stable relative path.
add_custom_command(TARGET BroDuel POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:BroDuel>/assets
    COMMENT "Copying assets next to BroDuel"
)

install(TARGETS BroDuel RUNTIME DESTINATION bin)
install(DIRECTORY assets/ DESTINATION bin/assets)
