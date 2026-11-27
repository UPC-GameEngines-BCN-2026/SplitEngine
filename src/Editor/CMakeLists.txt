# Collect all .cpp files in this folder
file(GLOB_RECURSE SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB_RECURSE HEADERS "${CMAKE_CURRENT_SOURCE_DIR}/*.h")

# Add source to this project's executable.
add_executable (Editor ${SOURCES} ${HEADERS})
target_include_directories(Editor PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(Editor PRIVATE Engine)

# Add mono runtime with the executable
add_custom_command(TARGET Editor POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/lib/mono"
        "$<TARGET_FILE_DIR:Editor>/mono/lib/mono"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/etc/mono"
        "$<TARGET_FILE_DIR:Editor>/mono/etc/mono"
)

# Copy Engine.lib within Editor build folder
add_custom_command(TARGET Editor POST_BUILD COMMAND ${CMAKE_COMMAND} 
	-E copy_if_different
	$<TARGET_FILE:Engine>
	$<TARGET_FILE_DIR:Editor>
)

# Shortcut in the build root, starting in the build root (where Assets/Data/fonts are)
if (WIN32)
    add_custom_command(TARGET Editor POST_BUILD
        COMMAND powershell -NoProfile -ExecutionPolicy Bypass -Command
            "$s=(New-Object -ComObject WScript.Shell).CreateShortcut('${CMAKE_BINARY_DIR}/SplitEngine.lnk'); $s.TargetPath='$<TARGET_FILE:Editor>'; $s.WorkingDirectory='${CMAKE_BINARY_DIR}'; $s.Save()"
        VERBATIM
    )
endif()