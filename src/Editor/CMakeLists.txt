# Collect all source and header files in this folder
file(GLOB_RECURSE SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB_RECURSE HEADERS "${CMAKE_CURRENT_SOURCE_DIR}/*.h")

# Add the Editor executable
add_executable (Editor ${SOURCES} ${HEADERS})
target_include_directories(Editor PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(Editor PRIVATE Engine)

# C# scripts: build ScriptingCore before the Editor
set(SCRIPTING_PROJECT_DIR "${CMAKE_SOURCE_DIR}/ScriptingCore")
find_program(DOTNET_EXE dotnet)

if(DOTNET_EXE)
    # This target only builds the C# project. It must NOT reference the Editor target,
    # otherwise it creates a dependency cycle (Editor -> ScriptingCore -> Editor)
    add_custom_target(ScriptingCore ALL
        COMMAND ${DOTNET_EXE} build "${SCRIPTING_PROJECT_DIR}/ScriptingCore.csproj" -c $<CONFIG>
        COMMENT "Building ScriptingCore.dll"
        VERBATIM
    )
    add_dependencies(Editor ScriptingCore)

    # Copy ScriptingCore.dll next to the executable after the Editor is built
    add_custom_command(TARGET Editor POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:Editor>/Scripting"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${SCRIPTING_PROJECT_DIR}/bin/ScriptingCore.dll"
            "$<TARGET_FILE_DIR:Editor>/Scripting/ScriptingCore.dll"
    )
else()
    message(WARNING "dotnet not found: ScriptingCore.dll will not be built from CMake")
endif()

# Mono: runtime DLL next to the executable
set(MONO_BIN_DIR "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/bin")
add_custom_command(TARGET Editor POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${MONO_BIN_DIR}/mono-2.0-sgen.dll"
        "$<TARGET_FILE_DIR:Editor>"
)

# Mono: runtime assemblies and config next to the executable
add_custom_command(TARGET Editor POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/lib/mono"
        "$<TARGET_FILE_DIR:Editor>/mono/lib/mono"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/etc/mono"
        "$<TARGET_FILE_DIR:Editor>/mono/etc/mono"
)

# Copy Engine.lib into the Editor build folder
add_custom_command(TARGET Editor POST_BUILD COMMAND ${CMAKE_COMMAND} 
    -E copy_if_different
    $<TARGET_FILE:Engine>
    $<TARGET_FILE_DIR:Editor>
)

# Create a shortcut in the build root, with the build root as working directory
if (WIN32)
    add_custom_command(TARGET Editor POST_BUILD
        COMMAND powershell -NoProfile -ExecutionPolicy Bypass -Command
            "$s=(New-Object -ComObject WScript.Shell).CreateShortcut('${CMAKE_BINARY_DIR}/SplitEngine.lnk'); $s.TargetPath='$<TARGET_FILE:Editor>'; $s.WorkingDirectory='${CMAKE_BINARY_DIR}'; $s.Save()"
        VERBATIM
    )
endif()