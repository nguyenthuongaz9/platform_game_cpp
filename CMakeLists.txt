cmake_minimum_required(VERSION 3.10)
project(GamePlatformer CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB_RECURSE SOURCES "src/*.cpp")
file(GLOB_RECURSE HEADERS "include/*.h")

# ---------------------------------------------------------------------------
# SDL2 discovery
#
# This project links against the SDL2 family. CMake ships no built-in
# FindSDL2 module, and the scoop (MSVC) dev packages used on the dev machine
# ship no *Config.cmake files, so we locate the headers and the runtime DLLs
# by hand. MinGW links directly against the .dll (SDL2 exposes a pure C ABI),
# which sidesteps the MSVC import/static libs that MinGW cannot consume.
#
# Point CMake at a non-default install by passing, e.g.:
#   -DSDL2_ROOT=/path/to/sdl2  (also SDL2_IMAGE_ROOT / SDL2_TTF_ROOT / SDL2_MIXER_ROOT)
# ---------------------------------------------------------------------------
set(_scoop_apps "$ENV{USERPROFILE}/scoop/apps")

set(SDL2_ROOT       "${_scoop_apps}/sdl2/current"       CACHE PATH "SDL2 install root")
set(SDL2_IMAGE_ROOT "${_scoop_apps}/sdl2-image/current" CACHE PATH "SDL2_image install root")
set(SDL2_TTF_ROOT   "${_scoop_apps}/sdl2-ttf/current"   CACHE PATH "SDL2_ttf install root")
set(SDL2_MIXER_ROOT "${_scoop_apps}/sdl2-mixer/current" CACHE PATH "SDL2_mixer install root")

# Headers: each component installs its own <root>/include/SDL2/ tree, so we
# locate (and add to the include path) every component separately.
find_path(SDL2_INCLUDE_DIR       NAMES SDL.h       HINTS "${SDL2_ROOT}"       PATH_SUFFIXES include/SDL2 include)
find_path(SDL2_IMAGE_INCLUDE_DIR NAMES SDL_image.h HINTS "${SDL2_IMAGE_ROOT}" PATH_SUFFIXES include/SDL2_image include/SDL2 include)
find_path(SDL2_TTF_INCLUDE_DIR   NAMES SDL_ttf.h   HINTS "${SDL2_TTF_ROOT}"   PATH_SUFFIXES include/SDL2_ttf include/SDL2 include)
find_path(SDL2_MIXER_INCLUDE_DIR NAMES SDL_mixer.h HINTS "${SDL2_MIXER_ROOT}" PATH_SUFFIXES include/SDL2_mixer include/SDL2 include)

# Runtime DLLs (linked directly, copied next to the exe at build time).
find_file(SDL2_DLL       NAMES SDL2.dll       HINTS "${SDL2_ROOT}"       PATH_SUFFIXES lib bin)
find_file(SDL2_IMAGE_DLL NAMES SDL2_image.dll HINTS "${SDL2_IMAGE_ROOT}" PATH_SUFFIXES lib bin)
find_file(SDL2_TTF_DLL   NAMES SDL2_ttf.dll   HINTS "${SDL2_TTF_ROOT}"   PATH_SUFFIXES lib bin)
find_file(SDL2_MIXER_DLL NAMES SDL2_mixer.dll HINTS "${SDL2_MIXER_ROOT}" PATH_SUFFIXES lib bin)

foreach(_v SDL2_INCLUDE_DIR SDL2_IMAGE_INCLUDE_DIR SDL2_TTF_INCLUDE_DIR SDL2_MIXER_INCLUDE_DIR
           SDL2_DLL SDL2_IMAGE_DLL SDL2_TTF_DLL SDL2_MIXER_DLL)
    if(NOT ${_v})
        message(FATAL_ERROR
            "Could not locate ${_v}. Install the SDL2 dev packages or set the matching *_ROOT cache variable.")
    endif()
endforeach()

add_executable(GamePlatformer ${SOURCES} ${HEADERS})

# Keep a plain int main() and skip the MSVC SDL2main static lib (unlinkable
# from MinGW). main() calls SDL_SetMainReady() to satisfy this contract.
target_compile_definitions(GamePlatformer PRIVATE SDL_MAIN_HANDLED)

target_include_directories(GamePlatformer PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${SDL2_INCLUDE_DIR}
    ${SDL2_IMAGE_INCLUDE_DIR}
    ${SDL2_TTF_INCLUDE_DIR}
    ${SDL2_MIXER_INCLUDE_DIR}
)

target_link_libraries(GamePlatformer
    ${SDL2_DLL}
    ${SDL2_IMAGE_DLL}
    ${SDL2_TTF_DLL}
    ${SDL2_MIXER_DLL}
)

# Copy assets next to the executable for relative-path loading.
add_custom_command(TARGET GamePlatformer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:GamePlatformer>/assets)

# Copy runtime DLLs next to the executable so it runs in-place.
foreach(_dll ${SDL2_DLL} ${SDL2_IMAGE_DLL} ${SDL2_TTF_DLL} ${SDL2_MIXER_DLL})
    add_custom_command(TARGET GamePlatformer POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${_dll} $<TARGET_FILE_DIR:GamePlatformer>)
endforeach()
