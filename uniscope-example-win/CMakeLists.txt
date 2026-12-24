cmake_minimum_required(VERSION 3.15)

project(uniscope-example-win LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(UNISCOPE2D_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../Uniscope"
    CACHE PATH "Path to the Uniscope source tree")

# The example only needs the runtime library, not the engine's self-checks or
# command-line tools.
set(UNISCOPE2D_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(CDLG_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
set(PV_BUILD_TOOLS OFF CACHE BOOL "" FORCE)

if(NOT EXISTS "${UNISCOPE2D_SOURCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR
        "Uniscope source tree not found at ${UNISCOPE2D_SOURCE_DIR}. "
        "Pass -DUNISCOPE2D_SOURCE_DIR=<path> to point at it.")
endif()

add_subdirectory("${UNISCOPE2D_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/uniscope")

set(SHARED_GAME_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/HomeMenu.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/game/CharacterRenderSystem.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/game/Game.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/game/LiveEntitySystem.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/game/MapPreset.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/game/Scene.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/game/Tile.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/game/TileRenderSystem.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/game/World.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/game/WorldInitializationSystem.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/game/live/Character.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/game/live/LiveEntity.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/game/live/LiveState.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/game/live/Player.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/game/model/CharacterModel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/game/model/GameAssetPack.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/game/model/Json.cpp"
)

add_executable(uniscope-example-win
    src/main.cpp
    ${SHARED_GAME_SOURCES}
)

target_include_directories(uniscope-example-win PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared"
    "${UNISCOPE2D_SOURCE_DIR}/src/gfx"
)

target_link_libraries(uniscope-example-win PRIVATE uniscope-2d complexui)

if(MSVC)
    target_compile_options(uniscope-example-win PRIVATE /utf-8 /W4)
else()
    target_compile_options(uniscope-example-win PRIVATE -Wall -Wextra)
endif()

# The example loads assets through PAL with the executable directory as the
# asset root, so data/example.txt, data/background.jpg, the shaders and the
# bundled fonts must all sit beside the executable.
add_custom_command(TARGET uniscope-example-win POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:uniscope-example-win>"
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:uniscope-example-win>/data"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/../background.jpg"
        "$<TARGET_FILE_DIR:uniscope-example-win>/data/background.jpg"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/../shared/assets"
        "$<TARGET_FILE_DIR:uniscope-example-win>"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${UNISCOPE2D_SOURCE_DIR}/shaders"
        "$<TARGET_FILE_DIR:uniscope-example-win>/shaders"
    COMMENT "Copying example assets, shaders and fonts next to uniscope-example-win"
)
