cmake_minimum_required(VERSION 3.10)
project(blurz_native_football)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Source directories
set(ENGINE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/engine)
set(GAME_DIR ${CMAKE_CURRENT_SOURCE_DIR}/game)
set(PLATFORM_DIR ${CMAKE_CURRENT_SOURCE_DIR}/platform)

# Game & Engine sources
file(GLOB_RECURSE ALL_SOURCES CONFIGURE_DEPENDS
    "${ENGINE_DIR}/*.cpp"
    "${ENGINE_DIR}/*.hpp"
    "${ENGINE_DIR}/*.c"
    "${ENGINE_DIR}/*.h"
    "${GAME_DIR}/*.cpp"
    "${GAME_DIR}/*.hpp"
    "${GAME_DIR}/*.c"
    "${GAME_DIR}/*.h"
    "${PLATFORM_DIR}/android/android_assets.cpp"
    "${PLATFORM_DIR}/android/android_assets.hpp"
    "${ENGINE_DIR}/base/profiler.cpp"
    "${ENGINE_DIR}/base/profiler.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/ufbx/ufbx.c"
)

# Third party libraries
if(ANDROID)
add_subdirectory(third_party)
endif()

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${ENGINE_DIR}
    ${GAME_DIR}
    ${PLATFORM_DIR}
    ${ENGINE_DIR}/fake_boost
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/ufbx
)

if(ANDROID)
    include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL_android/include
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/gl4es/include
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/ode/include
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/sqlite/sqlite-amalgamation-3450300
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/openal-soft/include
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL2_image_android
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL2_ttf
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL2_gfx
    )
    # Android specific libraries
    find_library(log-lib log)
    find_library(android-lib android)
    find_library(GLESv3-lib GLESv3)
    find_library(GLESv2-lib GLESv2)
    find_library(EGL-lib EGL)
    
    # Normally we would build SDL2 via CMake too, but for now we assume 
    # Gradle/Android.mk handles SDL2 shared library building, or we link against the prebuilt.
    # We will build the main game as a shared library for Android
    add_library(main SHARED ${ALL_SOURCES})
    
    target_compile_definitions(main PRIVATE GPFB_ANDROID)
    target_link_libraries(main
        ${log-lib}
        ${android-lib}
        GL
        ${GLESv2-lib}
        ${GLESv3-lib}
        ${EGL-lib}
        dl
        SDL2
        SDL2_image
        SDL2_ttf
        SDL2_gfx
        ODE
        sqlite3
        OpenAL
    )
elseif(WIN32)
    # Versao de PC, compilada com MinGW (platform/pc/LEIA-ME.md). DEPS_PC: pasta com SDL2, SDL2_image, SDL2_ttf e OpenAL prontos
    set(ODE_WITH_DEMOS OFF CACHE BOOL "" FORCE)
    set(ODE_WITH_TESTS OFF CACHE BOOL "" FORCE)
    set(ODE_DOUBLE_PRECISION OFF CACHE BOOL "" FORCE)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    add_subdirectory(third_party/ode)
    set(GFX ${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL2_gfx)
    add_executable(gameplayfootball WIN32 ${ALL_SOURCES} ${GFX}/SDL2_gfxPrimitives.c ${GFX}/SDL2_rotozoom.c ${GFX}/SDL2_framerate.c ${GFX}/SDL2_imageFilter.c ${CMAKE_CURRENT_SOURCE_DIR}/third_party/sqlite/sqlite-amalgamation-3450300/sqlite3.c)
    target_include_directories(gameplayfootball PRIVATE ${DEPS_PC}/include ${DEPS_PC}/include/SDL2 ${GFX} ${CMAKE_CURRENT_SOURCE_DIR}/third_party/sqlite/sqlite-amalgamation-3450300)
    target_compile_definitions(gameplayfootball PRIVATE _USE_MATH_DEFINES NOMINMAX SDL_MAIN_HANDLED)
    target_compile_options(gameplayfootball PRIVATE -UWIN32) # os trechos WIN32 do motor antigo nao valem mais; o que e do Windows usa _WIN32
    target_link_directories(gameplayfootball PRIVATE ${DEPS_PC}/lib)
    target_link_libraries(gameplayfootball SDL2_image SDL2_ttf SDL2 OpenAL32 ODE opengl32 -Wl,--stack,8388608 -static-libgcc -static-libstdc++ -Wl,-Bstatic -lstdc++ -lpthread -Wl,-Bdynamic)
else()
    # Teste no Linux: usa as bibliotecas do sistema (nao gera o jogo final)
    find_package(PkgConfig REQUIRED)
    find_package(OpenGL REQUIRED)
    find_package(Threads REQUIRED)
    pkg_check_modules(DEPS REQUIRED sdl2 SDL2_image SDL2_ttf SDL2_gfx openal sqlite3)
    set(ODE_WITH_DEMOS OFF CACHE BOOL "" FORCE)
    set(ODE_WITH_TESTS OFF CACHE BOOL "" FORCE)
    set(ODE_DOUBLE_PRECISION OFF CACHE BOOL "" FORCE)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    add_subdirectory(third_party/ode)
    add_executable(gameplayfootball ${ALL_SOURCES})
    target_include_directories(gameplayfootball PRIVATE ${DEPS_INCLUDE_DIRS})
    target_link_libraries(gameplayfootball ${DEPS_LINK_LIBRARIES} ODE OpenGL::GL Threads::Threads dl)
endif()

# Tests disabled - test files reference the old engine directory layout
# and are incompatible with the ported old-project engine structure.
