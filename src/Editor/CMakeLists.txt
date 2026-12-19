# Collect all source and header files in this folder
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB_RECURSE HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.h")

# Add the Editor executable
add_executable (Editor ${SOURCES} ${HEADERS})
target_include_directories(Editor PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(Editor PRIVATE Engine)

# Copy Engine.lib into the Editor build folder
add_custom_command(TARGET Editor POST_BUILD COMMAND ${CMAKE_COMMAND} 
    -E copy_if_different
    $<TARGET_FILE:Engine>
    $<TARGET_FILE_DIR:Editor>
)

# Create a shortcut in the build root, with the project folder as working directory
if (WIN32)
    add_custom_command(TARGET Editor POST_BUILD
        COMMAND powershell -NoProfile -ExecutionPolicy Bypass -Command
            "$s=(New-Object -ComObject WScript.Shell).CreateShortcut('${CMAKE_BINARY_DIR}/SplitEngine.lnk'); $s.TargetPath='$<TARGET_FILE:Editor>'; $s.WorkingDirectory='${CMAKE_SOURCE_DIR}'; $s.Save()"
        VERBATIM
    )
endif()

# Release: not built by default. Build it manually when preparing a delivery.
add_custom_target(PrepareRelease
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/Assets" "$<TARGET_FILE_DIR:Editor>/Assets"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/Data"   "$<TARGET_FILE_DIR:Editor>/Data"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/fonts"  "$<TARGET_FILE_DIR:Editor>/fonts"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/imgui.ini" "$<TARGET_FILE_DIR:Editor>/imgui.ini"
    COMMENT "Copying runtime data next to Editor.exe"
    VERBATIM
)
add_dependencies(PrepareRelease Editor)