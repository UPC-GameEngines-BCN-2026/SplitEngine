set(VCPKG_BUILD_TYPE release)

vcpkg_download_distfile(ARCHIVE
    URLS "https://download.mono-project.com/archive/6.12.0/windows-installer/mono-6.12.0.206-x64-0.msi"
    FILENAME "mono-6.12.0.206-x64-0.msi"
    SKIP_SHA512
)

# Extract msi without installing it in the system
set(EXTRACT_DIR "${CURRENT_BUILDTREES_DIR}/${TARGET_TRIPLET}-extract")
file(REMOVE_RECURSE "${EXTRACT_DIR}")
file(MAKE_DIRECTORY "${EXTRACT_DIR}")
file(TO_NATIVE_PATH "${ARCHIVE}" ARCHIVE_NATIVE)
file(TO_NATIVE_PATH "${EXTRACT_DIR}" EXTRACT_NATIVE)
vcpkg_execute_required_process(
    COMMAND msiexec /a "${ARCHIVE_NATIVE}" /qn "TARGETDIR=${EXTRACT_NATIVE}"
    WORKING_DIRECTORY "${CURRENT_BUILDTREES_DIR}"
    LOGNAME "extract-${TARGET_TRIPLET}"
)

# Localizing Mono root searching jit.h
file(GLOB_RECURSE JIT_H "${EXTRACT_DIR}/*/jit.h")
list(GET JIT_H 0 JIT_H_FIRST)
if(NOT JIT_H_FIRST)
    message(FATAL_ERROR "Not founded mono/jit/jit.h en ${EXTRACT_DIR}")
endif()
get_filename_component(MONO_ROOT "${JIT_H_FIRST}/../../../../.." ABSOLUTE)

file(INSTALL "${MONO_ROOT}/include/" DESTINATION "${CURRENT_PACKAGES_DIR}/include")
file(INSTALL "${MONO_ROOT}/lib/"     DESTINATION "${CURRENT_PACKAGES_DIR}/lib")
file(INSTALL "${MONO_ROOT}/bin/"     DESTINATION "${CURRENT_PACKAGES_DIR}/bin")
file(INSTALL "${MONO_ROOT}/etc/"     DESTINATION "${CURRENT_PACKAGES_DIR}/etc")

file(WRITE "${CURRENT_PACKAGES_DIR}/share/mono/copyright" "Mono runtime, see https://www.mono-project.com/docs/about-mono/license/\n")

set(VCPKG_POLICY_EMPTY_INCLUDE_FOLDER enabled)
set(VCPKG_POLICY_DLLS_WITHOUT_LIBS enabled)