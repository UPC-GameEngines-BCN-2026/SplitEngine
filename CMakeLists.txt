# CMakeList.txt : CMake project for GameEngineTemplate, include source and define
# project specific logic here.
#
cmake_minimum_required (VERSION 3.8)

set(CMAKE_CXX_STANDARD 17)          # request C++17
set(CMAKE_CXX_STANDARD_REQUIRED ON) # require it
set(CMAKE_CXX_EXTENSIONS OFF)       # optional: disable compiler-specific extensions

project (GameEngineTemplate)

option(ENGINE_DISABLE_RTTI "Disable RTTI" ON)
option(ENGINE_DISABLE_EXCEPTIONS "Disable C++ exceptions" ON)

find_package(glm CONFIG REQUIRED)
find_package(SDL3 CONFIG REQUIRED)
find_package(OpenGL REQUIRED)
find_package(glad CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(imguizmo CONFIG REQUIRED)
find_package(implot CONFIG REQUIRED)

# Find all source & header files
file(GLOB_RECURSE SOURCES "${CMAKE_SOURCE_DIR}/src/*.cpp")
file(GLOB_RECURSE HEADERS "${CMAKE_SOURCE_DIR}/src/*.h")

# Add source to this project's executable.
add_executable (${PROJECT_NAME} ${SOURCES} ${HEADERS} "src/PrintLog/Log.h" "src/PrintLog/Log.cpp" "src/Utility/Timer.cpp" "src/Utility/Timer.h" "src/Utility/PerfTimer.cpp" "src/Utility/PerfTimer.h"  "src/Windows/Config.h" "src/GameObjects/Cube.cpp" "src/GameObjects/Cube.h" "src/GameObjects/GameObject.h" "src/GameObjects/GameObjectManager.h" "src/GameObjects/GameObjectManager.cpp" "src/GameObjects/Plane.cpp" "src/GameObjects/Plane.h" "src/GameObjects/Capsule.cpp" "src/GameObjects/Capsule.h" "src/Components/Render.cpp" "src/Vectors/Vector2.h" "src/Vectors/Vector2.cpp" "src/Vectors/Vector3.h" "src/Vectors/Vector3.cpp" "src/Utility/Color.h" "src/Utility/Color.cpp" "src/Components/SpriteRenderer.cpp" "src/Components/SubComponents/Sprite.h" "src/Components/SubComponents/Sprite.cpp" "src/Windows/Inspector.h" "src/Windows/Inspector.cpp")

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/src)

if (MSVC)
    if (ENGINE_DISABLE_RTTI)
        target_compile_options(${PROJECT_NAME} PRIVATE /GR-)
    endif()

    if (ENGINE_DISABLE_EXCEPTIONS)
        target_compile_options(${PROJECT_NAME} PRIVATE /EHs-c-)
    endif()
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE glm::glm)
target_link_libraries(${PROJECT_NAME} PRIVATE SDL3::SDL3)

target_link_libraries(${PROJECT_NAME} PRIVATE ${OPENGL_LIBRARIES})
target_include_directories(${PROJECT_NAME} PRIVATE ${OPENGL_INCLUDE_DIR})

target_link_libraries(${PROJECT_NAME} PRIVATE glad::glad)
target_link_libraries(${PROJECT_NAME} PRIVATE imgui::imgui)
target_link_libraries(${PROJECT_NAME} PRIVATE imguizmo::imguizmo)
target_link_libraries(${PROJECT_NAME} PRIVATE implot::implot)

# For generating the release, we need to copy assets folder to build folder
file(COPY ${CMAKE_SOURCE_DIR}/Data DESTINATION ${CMAKE_BINARY_DIR})
file(COPY ${CMAKE_SOURCE_DIR}/Assets DESTINATION ${CMAKE_BINARY_DIR})

# Setting custom working directory within root's 'launch.vs.json and copying within .vs folder
configure_file(
    "${CMAKE_SOURCE_DIR}/launch.vs.json"
    "${CMAKE_SOURCE_DIR}/.vs/launch.vs.json"
    COPYONLY
)