# Find required packages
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

# Collect all .cpp files in this folder
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB_RECURSE HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.h")

# Create Engine library
add_library (Engine ${SOURCES} ${HEADERS})
target_include_directories(Engine PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(Engine PUBLIC glm::glm)
target_link_libraries(Engine PUBLIC SDL3::SDL3)
target_link_libraries(Engine PUBLIC ${IL_LIBRARIES} ${ILU_LIBRARY} ${ILUT_LIBRARY})

target_link_libraries(Engine PUBLIC ${OPENGL_LIBRARIES})
target_include_directories(Engine PUBLIC ${OPENGL_INCLUDE_DIR})

target_link_libraries(Engine PUBLIC glad::glad)
target_link_libraries(Engine PUBLIC imgui::imgui)
target_link_libraries(Engine PUBLIC imguizmo::imguizmo)
target_link_libraries(Engine PUBLIC implot::implot)
target_link_libraries(Engine PUBLIC assimp::assimp)

target_include_directories(Engine PUBLIC ${MONO_INCLUDE_DIR})
target_link_libraries(Engine PUBLIC ${MONO_LIBRARY})

target_link_libraries(Engine PUBLIC ${IL_LIBRARIES} ${ILU_LIBRARIES} ${ILUT_LIBRARIES})
target_include_directories(Engine PUBLIC ${IL_INCLUDE_DIR})

include_directories(${IL_INCLUDE_DIR})

if(ENGINE_ENABLE_SCRIPTING)
    target_compile_definitions(Engine PUBLIC ENGINE_ENABLE_SCRIPTING)
endif()