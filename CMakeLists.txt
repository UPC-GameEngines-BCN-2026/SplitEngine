# CMakeList.txt : CMake project for GameEngineTemplate, include source and define
# project specific logic here.
#
cmake_minimum_required (VERSION 3.8)

set(CMAKE_CXX_STANDARD 17)          # request C++17
set(CMAKE_CXX_STANDARD_REQUIRED ON) # require it
set(CMAKE_CXX_EXTENSIONS OFF)       # optional: disable compiler-specific extensions

set(VCPKG_OVERLAY_PORTS "${CMAKE_CURRENT_SOURCE_DIR}/ports" CACHE STRING "")
project (SplitEngine)

option(ENGINE_DISABLE_RTTI "Disable RTTI" ON)
option(ENGINE_DISABLE_EXCEPTIONS "Disable C++ exceptions" ON)
option(ENGINE_ENABLE_SCRIPTING "Enable C# scripting" ON)
option(ENGINE_AS_OBJECT_LIB "Build Engine as an OBJECT library" ON)

find_package(glm CONFIG REQUIRED)
find_package(SDL3 CONFIG REQUIRED)
find_package(DevIL REQUIRED)
find_library(ILU_LIBRARY ILU)
find_library(ILUT_LIBRARY ILUT)
find_package(OpenGL REQUIRED)
find_package(glad CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(imguizmo CONFIG REQUIRED)
find_package(implot CONFIG REQUIRED)
find_package(assimp CONFIG REQUIRED)

find_path(MONO_INCLUDE_DIR NAMES mono/jit/jit.h PATHS "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/include" PATH_SUFFIXES mono-2.0 REQUIRED)
find_library(MONO_LIBRARY NAMES mono-2.0-sgen monosgen-2.0 libmonosgen-2.0 mono-2.0 libmono-static-sgen PATHS "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/lib" NO_DEFAULT_PATH)
if(NOT MONO_LIBRARY)
    file(GLOB MONO_LIBS_FOUND "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/lib/*mono*.lib")
    message(FATAL_ERROR "Not founded library mono. .lib with 'mono' in lib/: ${MONO_LIBS_FOUND}")
endif()

# Parallel compilation
if (MSVC)
    add_compile_options(/MP)
endif()

add_subdirectory(src/Engine)
add_subdirectory(src/Editor)

if (MSVC)
    if (ENGINE_DISABLE_RTTI)
        add_compile_options(/GR-)
    endif()

    if (ENGINE_DISABLE_EXCEPTIONS)
        add_compile_options(/EHs-c-)
    endif()
endif()

# Setting custom working directory within root's 'launch.vs.json and copying within .vs folder
configure_file(
    "${CMAKE_SOURCE_DIR}/launch.vs.json"
    "${CMAKE_SOURCE_DIR}/.vs/launch.vs.json"
    COPYONLY
)