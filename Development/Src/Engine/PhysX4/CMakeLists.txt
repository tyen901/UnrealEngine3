cmake_minimum_required(VERSION 3.25)
project(UE3PhysX4 LANGUAGES C CXX)
if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "The UE3 physics bridge requires a Win32 MSVC build")
endif()

set(physx_vendor "${CMAKE_CURRENT_LIST_DIR}/../../../../ThirdParty/PhysX4")
set(PHYSX_ROOT_DIR "${physx_vendor}/Source/physx")
set(PXSHARED_PATH "${physx_vendor}/Source/pxshared")
set(CMAKEMODULES_PATH "${physx_vendor}/Source/externals/cmakemodules")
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
file(READ "${physx_vendor}/Source/LICENSE.md" physx_license)
file(READ "${physx_vendor}/NOTICE.txt" physx_notices)
file(READ "${tetra}/LICENSE.txt" authoring_license)
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/PhysX-Notices.txt"
    CONTENT "${physx_license}\n\n${physx_notices}\n\n${authoring_license}" @ONLY)
add_custom_command(TARGET UE3PhysX4 POST_BUILD COMMAND "${CMAKE_COMMAND}" -E copy_if_different
    "${CMAKE_CURRENT_BINARY_DIR}/PhysX-Notices.txt" "$<TARGET_FILE_DIR:UE3PhysX4>/PhysX-LICENSE.txt")
