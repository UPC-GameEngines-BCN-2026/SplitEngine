# Collect all source and header files in this folder
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB_RECURSE HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.h")

# Add the Editor executable
add_executable (Editor ${SOURCES} ${HEADERS})
target_include_directories(Editor PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_include_directories(Editor PRIVATE ${IL_INCLUDE_DIR})
target_link_libraries(Editor PRIVATE Engine assimp::assimp ${IL_LIBRARIES} ${ILU_LIBRARY})

# Mono: runtime DLL next to the executable
set(MONO_BIN_DIR "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/bin")
add_custom_command(TARGET Editor POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${MONO_BIN_DIR}/mono-2.0-sgen.dll"
        "$<TARGET_FILE_DIR:Editor>"
    VERBATIM
)

if(ENGINE_ENABLE_SCRIPTING)
    # Build ScriptingCore before the Editor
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

        # Copy ScriptingCore.dll and the GameScripts project next to the executable, after the Editor is built
        add_custom_command(TARGET Editor POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:Editor>/Scripting"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${SCRIPTING_PROJECT_DIR}/bin/ScriptingCore.dll"
                "$<TARGET_FILE_DIR:Editor>/Scripting/ScriptingCore.dll"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_SOURCE_DIR}/GameScripts/GameScripts.csproj"
                "$<TARGET_FILE_DIR:Editor>/Scripting/GameScripts.csproj"
            VERBATIM
        )
    else()
        message(WARNING "dotnet not found: ScriptingCore.dll will not be built from CMake")
    endif()

    # Mono assemblies and config: only copy what changed
    if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.26)
        set(COPY_DIR copy_directory_if_different)
    else()
        set(COPY_DIR copy_directory)
    endif()

    add_custom_command(TARGET Editor POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E ${COPY_DIR}
            "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/lib/mono"
            "$<TARGET_FILE_DIR:Editor>/mono/lib/mono"
        COMMAND ${CMAKE_COMMAND} -E ${COPY_DIR}
            "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/etc/mono"
            "$<TARGET_FILE_DIR:Editor>/mono/etc/mono"
        VERBATIM
    )
endif()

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