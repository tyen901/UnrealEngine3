cmake_minimum_required(VERSION 3.25)
project(UE3PhysX4 LANGUAGES C CXX)
if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "The UE3 physics bridge requires a Win32 MSVC build")
endif()

find_package(Git REQUIRED)
include("${CMAKE_CURRENT_LIST_DIR}/SourceRevision.cmake")
execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${PHYSX_SOURCE}" rev-parse HEAD
    OUTPUT_VARIABLE physx_head OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
if(NOT physx_head STREQUAL revision)
    message(FATAL_ERROR "PhysX4 source revision ${physx_head} does not match ${revision}")
endif()
set(terrain_patch "${CMAKE_CURRENT_LIST_DIR}/PhysX4TerrainContacts.patch")
set(landscape_patch "${CMAKE_CURRENT_LIST_DIR}/PhysX4LandscapeDepth.patch")
set(contact_patches
    "${CMAKE_CURRENT_LIST_DIR}/PhysX4ContactFriction.patch"
    "${terrain_patch}"
    "${landscape_patch}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${contact_patches})

# Terrain added files that Landscape modifies. Validate that sequence on a copy
# so checking an already patched SDK does not dirty any compiler inputs.
execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${PHYSX_SOURCE}"
    apply --unidiff-zero --reverse --check "${landscape_patch}" RESULT_VARIABLE landscape_present ERROR_QUIET)
if(landscape_present EQUAL 0)
    set(patch_check "${CMAKE_CURRENT_BINARY_DIR}/heightfield-patch-check")
    file(REMOVE_RECURSE "${patch_check}")
    file(MAKE_DIRECTORY "${patch_check}")
    execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${patch_check}" init -q COMMAND_ERROR_IS_FATAL ANY)
    execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${PHYSX_SOURCE}"
        apply --numstat "${terrain_patch}" "${landscape_patch}"
        OUTPUT_VARIABLE affected_rows OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
    string(REPLACE "\n" ";" affected_rows "${affected_rows}")
    set(affected_files)
    foreach(row IN LISTS affected_rows)
        string(REGEX REPLACE "^[^\t]+\t[^\t]+\t" "" source "${row}")
        list(APPEND affected_files "${source}")
    endforeach()
    list(REMOVE_DUPLICATES affected_files)
    foreach(source IN LISTS affected_files)
        get_filename_component(directory "${source}" DIRECTORY)
        file(COPY "${PHYSX_SOURCE}/${source}" DESTINATION "${patch_check}/${directory}")
    endforeach()
    execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${patch_check}"
        apply --unidiff-zero --reverse "${landscape_patch}" COMMAND_ERROR_IS_FATAL ANY)
    execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${patch_check}"
        apply --unidiff-zero --reverse "${terrain_patch}" COMMAND_ERROR_IS_FATAL ANY)
    foreach(source IN LISTS affected_files)
        execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${PHYSX_SOURCE}"
            rev-parse --verify "${revision}:${source}" RESULT_VARIABLE source_missing
            OUTPUT_VARIABLE expected_blob OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
        if(source_missing EQUAL 0)
            execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${patch_check}"
                hash-object "${source}" OUTPUT_VARIABLE actual_blob
                OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
            if(NOT actual_blob STREQUAL expected_blob)
                message(FATAL_ERROR "PhysX heightfield source has unexpected edits: ${source}")
            endif()
        elseif(EXISTS "${patch_check}/${source}")
            message(FATAL_ERROR "PhysX heightfield source is not from the pinned revision: ${source}")
        endif()
    endforeach()
    file(REMOVE_RECURSE "${patch_check}")
    list(REMOVE_ITEM contact_patches "${terrain_patch}" "${landscape_patch}")
endif()
foreach(contact_patch IN LISTS contact_patches)
    execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${PHYSX_SOURCE}"
        apply --unidiff-zero --reverse --check "${contact_patch}" RESULT_VARIABLE contact_patch_present ERROR_QUIET)
    if(NOT contact_patch_present EQUAL 0)
        execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${PHYSX_SOURCE}"
            apply --unidiff-zero --whitespace=error "${contact_patch}" COMMAND_ERROR_IS_FATAL ANY)
    endif()
endforeach()

set(PHYSX_ROOT_DIR "${PHYSX_SOURCE}/physx")
set(PXSHARED_PATH "${PHYSX_SOURCE}/pxshared")
set(CMAKEMODULES_PATH "${PHYSX_SOURCE}/externals/cmakemodules")
set(CMAKEMODULES_VERSION 1.27)
set(TARGET_BUILD_PLATFORM windows)
set(PX_OUTPUT_LIB_DIR "${CMAKE_BINARY_DIR}")
set(PX_OUTPUT_BIN_DIR "${CMAKE_BINARY_DIR}")
set(PX_GENERATE_STATIC_LIBRARIES ON CACHE BOOL "")
# The upstream public-release wrapper copies precompiled GPU binaries. Build
# the source targets directly for the CPU scenes used by the Win32 editor.
add_subdirectory("${PHYSX_ROOT_DIR}/source/compiler/cmake" sdk)

# PhysX exposes these configurations, but defines their flags in the SDK subdirectory.
set(CMAKE_SHARED_LINKER_FLAGS_CHECKED "/DEBUG /INCREMENTAL:NO /OPT:REF")
set(CMAKE_SHARED_LINKER_FLAGS_PROFILE "/DEBUG /INCREMENTAL:NO /OPT:REF")

set(tetra "${CMAKE_CURRENT_LIST_DIR}/../../../../ThirdParty/APEXTetra")
add_library(UE3PhysX4 SHARED UE3PhysX4.cpp UE3PhysX4Constraints.cpp UE3PhysX4Pulley.cpp UE3Tetrahedralize.cpp
    "${tetra}/ApexCollision.cpp" "${tetra}/ApexIsoMesh.cpp" "${tetra}/ApexMeshHash.cpp"
    "${tetra}/ApexQuadricSimplifier.cpp" "${tetra}/ApexTetrahedralizer.cpp")
target_include_directories(UE3PhysX4 PRIVATE "${tetra}" "${PHYSX_ROOT_DIR}/source/foundation/include"
    "${PXSHARED_PATH}/include/foundation")
target_compile_definitions(UE3PhysX4 PRIVATE PX_PHYSX_STATIC_LIB)
target_include_directories(UE3PhysX4 PRIVATE "${PHYSX_ROOT_DIR}/include" "${PXSHARED_PATH}/include")
target_compile_definitions(UE3PhysX4 PRIVATE UE3_PHYSX4_EXPORTS)
target_link_libraries(UE3PhysX4 PRIVATE PhysXExtensions PhysXCooking PhysX PhysXCommon PhysXFoundation
    PhysXPvdSDK LowLevel LowLevelAABB LowLevelDynamics PhysXTask SceneQuery SimulationController)
set_target_properties(UE3PhysX4 PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/bridge"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/bridge")
file(READ "${PHYSX_SOURCE}/LICENSE.md" physx_license)
string(REPLACE "Copyright (c) 2021 NVIDIA Corporation. All rights reserved."
    "Copyright (c) 2021 NVIDIA Corporation. All rights reserved.\nCopyright (c) 2008-2018 NVIDIA Corporation. All rights reserved.\nCopyright (c) 2004-2008 AGEIA Technologies, Inc. All rights reserved.\nCopyright (c) 2001-2004 NovodeX AG. All rights reserved." physx_license "${physx_license}")
file(READ "${tetra}/LICENSE.txt" authoring_license)
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/PhysX-Notices.txt" CONTENT "${physx_license}\n\n${authoring_license}" @ONLY)
add_custom_command(TARGET UE3PhysX4 POST_BUILD COMMAND "${CMAKE_COMMAND}" -E copy_if_different
    "${CMAKE_CURRENT_BINARY_DIR}/PhysX-Notices.txt" "$<TARGET_FILE_DIR:UE3PhysX4>/PhysX-LICENSE.txt")
