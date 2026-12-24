cmake_minimum_required(VERSION 3.15)

project(uniscope-example-android LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(UNISCOPE2D_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../Uniscope"
    CACHE PATH "Path to the Uniscope source tree")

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

add_library(uniscope_example_android SHARED
    app/src/main/cpp/main.cpp
    ${SHARED_GAME_SOURCES}
    "${CMAKE_ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c"
)

target_include_directories(uniscope_example_android PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared"
    "${UNISCOPE2D_SOURCE_DIR}/src/gfx"
    "${CMAKE_ANDROID_NDK}/sources/android/native_app_glue"
)

target_link_libraries(uniscope_example_android PRIVATE
    uniscope-2d
    complexui
    EGL
    GLESv3
    android
    log
)
