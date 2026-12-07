cmake_minimum_required(VERSION 3.25)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    project(UE3 LANGUAGES CXX)
endif()

option(UE3_BUILD_RETAIL_RUNTIME "Build the Win32 retail-format UE3 runtime" OFF)
option(UE3_EXPORT_WIN32_RUNTIME_SDK "Prepare the Win32 engine runtime for UnrealBuildTool" OFF)
if(UE3_EXPORT_WIN32_RUNTIME_SDK)
    if(NOT UE3_BUILD_RETAIL_RUNTIME OR NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4
            OR NOT MSVC OR NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang"
            OR NOT CMAKE_BUILD_TYPE STREQUAL "Release" OR CMAKE_CONFIGURATION_TYPES)
        message(FATAL_ERROR "The runtime SDK requires a single-configuration Win32 Release clang-cl build.")
    endif()
    enable_language(RC)
    set(CMAKE_FIND_PACKAGE_TARGETS_GLOBAL TRUE)
endif()
if(UE3_BUILD_RETAIL_RUNTIME AND WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 4)
    if(NOT MSVC OR NOT CMAKE_CXX_COMPILER_ARCHITECTURE_ID STREQUAL "X86")
        message(FATAL_ERROR "Retail PhysX requires the Microsoft x86 C++ ABI (MSVC or clang-cl Win32).")
    endif()
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
    add_compile_options(/arch:SSE2 "$<$<COMPILE_LANGUAGE:CXX>:/EHsc>"
        "$<$<COMPILE_LANG_AND_ID:CXX,Clang>:-Wno-deprecated-builtins>"
        "$<$<COMPILE_LANG_AND_ID:CXX,Clang>:/diagnostics:column>")
    include(Toolchains/Win32ImportLibrary.cmake)
    include(Toolchains/RetailPhysXWin32.cmake)
    ue3_find_retail_physx()
endif()

set(CMAKE_CXX_EXTENSIONS OFF)
set(runtime "${CMAKE_CURRENT_SOURCE_DIR}/Runtime")
set(lzokay "${CMAKE_CURRENT_SOURCE_DIR}/Development/External/lzokay")
set(ue3_source "${CMAKE_CURRENT_SOURCE_DIR}/Development/Src")
set(ue3_core "${ue3_source}/Core")
set(ue3_engine "${ue3_source}/Engine")

if((UE3_BUILD_RETAIL_RUNTIME AND WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 4) OR RETAIL_CHECK_TTS)
    enable_language(C)
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/Development/External/flite" Flite)
    add_library(RetailFliteSpeech STATIC "${ue3_engine}/Src/FliteSpeech.cpp")
    target_include_directories(RetailFliteSpeech PUBLIC "${ue3_engine}/Inc")
    target_compile_features(RetailFliteSpeech PRIVATE cxx_std_20)
    target_link_libraries(RetailFliteSpeech PRIVATE RetailFlite)
    add_library(UE3::FliteSpeech ALIAS RetailFliteSpeech)
endif()

add_library(RetailUE3BitCopy STATIC "${ue3_core}/Src/UE3BitCopy.cpp")
target_include_directories(RetailUE3BitCopy PUBLIC "${ue3_core}/Src/BitCopy")

add_library(RetailLzo STATIC "${lzokay}/lzokay.cpp")
target_include_directories(RetailLzo PUBLIC "${lzokay}")
target_compile_features(RetailLzo PRIVATE cxx_std_14)

set(config ${runtime}/Core/Config)
set(core ${runtime}/Core/Serialization)
set(script ${runtime}/Core/Script)
set(objects ${runtime}/Core/Object)
set(math ${runtime}/Core/Math)
add_library(UE3NativeCore STATIC
    "${ue3_core}/Src/UnArcMemory.cpp"
    "${ue3_core}/Src/UnName.cpp")
target_include_directories(UE3NativeCore PUBLIC "${ue3_core}/Inc")
target_compile_features(UE3NativeCore PUBLIC cxx_std_20)

add_library(RetailCore STATIC EXCLUDE_FROM_ALL
    ${config}/UnConfig.cpp
    ${core}/PackageArchive.cpp
    ${core}/PackageClassConfig.cpp
    ${core}/PackageClassDefaults.cpp
    ${core}/PackageExportCatalog.cpp
    ${core}/PackageExportObjects.cpp
    ${core}/PackageFileSummary.cpp
    ${core}/PackageLiveScalarInitializer.cpp
    ${core}/PackageObjectProperties.cpp
    ${core}/PackageObjectTables.cpp
    ${core}/PackagePropertyTags.cpp
    ${core}/PackagePropertyPath.cpp
    ${core}/PackageScalarProperty.cpp
    ${core}/PackageScriptDeclaration.cpp
    ${core}/PackageScriptIndex.cpp
    ${core}/PackageScriptMetadata.cpp
    ${core}/RetailLzoDecoder.cpp
    ${core}/RetailPackage.cpp
    ${math}/Interpolation.cpp
    ${math}/Transform.cpp
    ${objects}/LinkerNameMap.cpp
    ${objects}/NativeClassConstruction.cpp
    ${objects}/ObjectHash.cpp
    ${objects}/PackageClassObjects.cpp
    ${objects}/UnObj.cpp
    "${ue3_core}/Src/UnScriptScalar.cpp"
    ${script}/NativeFunctionBinding.cpp
    ${script}/ScriptFrame.cpp
    ${script}/ScriptScalarCast.cpp
    ${script}/ScriptScalarLocals.cpp
)
target_include_directories(RetailCore PUBLIC "${runtime}" "${ue3_core}/Inc" ${config} ${core} ${script} ${objects} ${math})
target_compile_features(RetailCore PUBLIC cxx_std_20)
target_link_libraries(RetailCore PUBLIC UE3NativeCore PRIVATE RetailLzo)
if(WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 4)
    set(retained_core_sources
        "${ue3_core}/Src/Core.cpp"
        "${ue3_core}/Src/ContainerAllocationPolicies.cpp"
        "${ue3_core}/Src/UnCoreNative.cpp"
        "${ue3_core}/Src/UnClass.cpp"
        "${ue3_core}/Src/UnCorSc.cpp"
        "${ue3_core}/Src/FCallbackDevice.cpp"
        "${ue3_core}/Src/FConfigCacheIni.cpp"
        "${ue3_core}/Src/FFileManagerGeneric.cpp"
        "${ue3_core}/Src/FFileManagerWindows.cpp"
        "${ue3_core}/Src/GameplayProfiler.cpp"
        "${ue3_core}/Src/ProfilingHelpers.cpp"
        "${ue3_core}/Src/UHelpCommandlet.cpp"
        "${ue3_core}/Src/UFactory.cpp"
        "${ue3_core}/Src/UExporter.cpp"
        "${ue3_core}/Src/UnAnsi.cpp"
        "${ue3_core}/Src/UnBulkData.cpp"
        "${ue3_core}/Src/ObjectThumbnail.cpp"
        "${ue3_core}/Src/ScopedDebugInfo.cpp"
        "${ue3_core}/Src/UnAsyncLoading.cpp"
        "${ue3_core}/Src/UnAsyncLoadingWindows.cpp"
        "${ue3_core}/Src/UnMath.cpp"
        "${ue3_core}/Src/UnMalloc.cpp"
        "${ue3_core}/Src/UnMem.cpp"
        "${ue3_core}/Src/UnMisc.cpp"
        "${ue3_core}/Src/UnObj.cpp"
        "${ue3_core}/Src/UnObjGC.cpp"
        "${ue3_core}/Src/UnObjectRedirector.cpp"
        "${ue3_core}/Src/UnOutputDevices.cpp"
        "${ue3_core}/Src/UnProp.cpp"
        "${ue3_core}/Src/UnStats.cpp"
        "${ue3_core}/Src/UnStatsNotifyProvidersBase.cpp"
        "${ue3_core}/Src/UnStatsNotifyProviders.cpp"
        "${ue3_core}/Src/StackWalkingWindows.cpp"
        "${ue3_core}/Src/UnVcWin32.cpp"
        "${ue3_core}/Src/UnVcWin32Compatibility.cpp"
        "${ue3_core}/Src/UnVcWin32Format.cpp"
        "${ue3_core}/Src/UnVcWin32NamedEvents.cpp"
        "${ue3_core}/Src/UnVcWin32Paths.cpp"
        "${ue3_core}/Src/UnVcWin32Time.cpp"
        "${ue3_core}/Src/UnThreadingBase.cpp"
        "${ue3_core}/Src/RingBuffer.cpp"
        "${ue3_core}/Src/Distributions.cpp"
        "${ue3_core}/Src/UnThreadingWindows.cpp"
        "${ue3_core}/Src/UnArchive.cpp"
        "${ue3_core}/Src/UnArchiveString.cpp"
        "${ue3_core}/Src/UnLinker.cpp"
        "${ue3_core}/Src/SavePackage.cpp"
    )
    enable_language(C)
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/Development/External/zlib-1.2.3" RetailZlib)
    set(retail_png "${CMAKE_CURRENT_SOURCE_DIR}/Development/External/libpng-1.2.8")
    add_library(RetailPNG STATIC
        "${retail_png}/png.c"
        "${retail_png}/pngerror.c"
        "${retail_png}/pngget.c"
        "${retail_png}/pngmem.c"
        "${retail_png}/pngpread.c"
        "${retail_png}/pngread.c"
        "${retail_png}/pngrio.c"
        "${retail_png}/pngrtran.c"
        "${retail_png}/pngrutil.c"
        "${retail_png}/pngset.c"
        "${retail_png}/pngtrans.c"
        "${retail_png}/pngwio.c"
        "${retail_png}/pngwrite.c"
        "${retail_png}/pngwtran.c"
        "${retail_png}/pngwutil.c"
    )
    target_include_directories(RetailPNG PUBLIC "${retail_png}")
    target_link_libraries(RetailPNG PUBLIC RetailZlib)
    add_library(RetailCoreCompression OBJECT "${ue3_core}/Src/UnCompression.cpp")
    set_target_properties(RetailCoreCompression PROPERTIES EXCLUDE_FROM_ALL TRUE)
    target_link_libraries(RetailCoreCompression PRIVATE UE3NativeCore PUBLIC RetailLzo RetailZlib)
    target_compile_definitions(RetailCoreCompression PRIVATE _WINDOWS WIN32 UNICODE _UNICODE WITH_APEX=0 WITH_GFx=0)
    target_include_directories(RetailCoreCompression PRIVATE
        "${ue3_core}/Inc/Licensee" "${ue3_engine}/Inc" "${ue3_source}/WinDrv/Inc")
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        target_compile_options(RetailCoreCompression PRIVATE -fms-extensions)
    endif()
    if(UE3_BUILD_RETAIL_RUNTIME)
        list(APPEND retained_core_sources "${ue3_core}/Src/UnScriptPatcher.cpp")
    endif()
    target_sources(UE3NativeCore PRIVATE ${retained_core_sources})
    target_link_libraries(UE3NativeCore PRIVATE crypt32 dbghelp iphlpapi ole32 oleaut32 psapi shell32 winmm)
    target_compile_definitions(UE3NativeCore PUBLIC UE3_RETAIL_OPEN_FACEFX=1)
    if(UE3_BUILD_RETAIL_RUNTIME)
        target_compile_definitions(UE3NativeCore PUBLIC UE3_RETAIL_TD=1)
        target_compile_options(UE3NativeCore PUBLIC "$<$<COMPILE_LANG_AND_ID:CXX,Clang>:-msse2>")
    endif()
    set_property(SOURCE "${ue3_core}/Src/UnCoreNative.cpp" "${ue3_core}/Src/UnClass.cpp" "${ue3_core}/Src/UnCorSc.cpp" "${ue3_core}/Src/UHelpCommandlet.cpp"
        APPEND PROPERTY COMPILE_DEFINITIONS FINAL_RELEASE=0)
    set_property(SOURCE ${retained_core_sources} APPEND PROPERTY INCLUDE_DIRECTORIES
        "${ue3_core}/Inc/Licensee" "${ue3_engine}/Inc" "${ue3_source}/WinDrv/Inc")
    set_property(SOURCE ${retained_core_sources} APPEND PROPERTY COMPILE_DEFINITIONS
        _WINDOWS WIN32 UNICODE _UNICODE WITH_APEX=0 WITH_GFx=0 UE3_RETAIL_NATIVE_LOOKUP=1)
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        set_property(SOURCE ${retained_core_sources} APPEND PROPERTY COMPILE_OPTIONS -fms-extensions)
    endif()
endif()
if(WIN32)
    target_sources(UE3NativeCore PRIVATE "${ue3_core}/Src/WindowsNameText.cpp")
    target_include_directories(UE3NativeCore
        PUBLIC "${runtime}/Platform/Windows"
        PRIVATE "${runtime}")
endif()
if(MSVC)
    set_source_files_properties(${math}/Interpolation.cpp ${math}/Transform.cpp PROPERTIES COMPILE_OPTIONS /fp:strict)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    set_source_files_properties(${math}/Interpolation.cpp ${math}/Transform.cpp PROPERTIES COMPILE_OPTIONS -ffp-contract=off)
endif()

set(sequence ${runtime}/Engine/Sequence)
add_library(RetailSequence STATIC EXCLUDE_FROM_ALL
    ${sequence}/CookedSequence.cpp
    ${sequence}/Sequence.cpp
    ${sequence}/SequenceEvent.cpp
    ${sequence}/SequenceOutputLink.cpp
    ${sequence}/SequenceRemoteEvents.cpp
    ${sequence}/WorldSequences.cpp
)
target_include_directories(RetailSequence PUBLIC ${sequence})
target_compile_features(RetailSequence PUBLIC cxx_std_20)
target_link_libraries(RetailSequence PUBLIC RetailCore)

set(matinee ${runtime}/Engine/Matinee)
add_library(RetailMatinee STATIC EXCLUDE_FROM_ALL
    ${matinee}/CookedMatinee.cpp
    ${matinee}/InterpGroup.cpp
    ${matinee}/InterpTrackEvent.cpp
    ${matinee}/MatineeAnimation.cpp
    ${matinee}/SeqActInterp.cpp
)
target_include_directories(RetailMatinee PUBLIC ${matinee})
target_link_libraries(RetailMatinee PUBLIC RetailSequence RetailCore)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(RetailMatinee PRIVATE -ffp-contract=off)
endif()

set(world ${runtime}/Engine/World)
add_library(RetailActorMovement STATIC EXCLUDE_FROM_ALL
    ${world}/ActorMovement.cpp
    "${ue3_engine}/Src/PrimitiveComponent.cpp"
    "${ue3_engine}/Src/UnOctree.cpp"
    "${ue3_engine}/Src/UnModel.cpp"
    "${ue3_engine}/Src/UnModelCollision.cpp"
    ${world}/WorldActorCollision.cpp
    ${world}/WorldActorMovement.cpp
    ${world}/WorldActorMove.cpp
    ${world}/WorldActorEncroachment.cpp
    ${world}/WorldActorOverlap.cpp
    ${world}/WorldLineCheck.cpp
    ${world}/WorldPlacement.cpp
)
if(MSVC)
    set_source_files_properties("${ue3_engine}/Src/UnModelCollision.cpp" "${ue3_engine}/Src/UnOctree.cpp" ${world}/WorldActorCollision.cpp ${world}/WorldLineCheck.cpp ${world}/WorldPlacement.cpp ${world}/WorldActorMove.cpp ${world}/WorldActorEncroachment.cpp ${world}/WorldActorOverlap.cpp "${ue3_engine}/Src/PrimitiveComponent.cpp" PROPERTIES COMPILE_OPTIONS /fp:strict)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    set_source_files_properties("${ue3_engine}/Src/UnModelCollision.cpp" "${ue3_engine}/Src/UnOctree.cpp" ${world}/WorldActorCollision.cpp ${world}/WorldLineCheck.cpp ${world}/WorldPlacement.cpp ${world}/WorldActorMove.cpp ${world}/WorldActorEncroachment.cpp ${world}/WorldActorOverlap.cpp "${ue3_engine}/Src/PrimitiveComponent.cpp" PROPERTIES COMPILE_OPTIONS -ffp-contract=off)
endif()
target_include_directories(RetailActorMovement PUBLIC ${world} "${ue3_engine}/Inc")
target_compile_definitions(RetailActorMovement PRIVATE UE3_RETAIL_RECONSTRUCTION=1)
target_link_libraries(RetailActorMovement PUBLIC RetailCore RetailLevel)

add_library(RetailTravel STATIC EXCLUDE_FROM_ALL "${ue3_engine}/Src/UnURL.cpp")
target_include_directories(RetailTravel PUBLIC "${ue3_engine}/Inc")
target_compile_features(RetailTravel PUBLIC cxx_std_20)
target_compile_definitions(RetailTravel PRIVATE UE3_RETAIL_RECONSTRUCTION=1)
target_link_libraries(RetailTravel PUBLIC RetailCore)

add_library(RetailLevel STATIC EXCLUDE_FROM_ALL "${ue3_engine}/Src/UnLevel.cpp")
target_include_directories(RetailLevel PUBLIC "${ue3_engine}/Inc")
target_compile_features(RetailLevel PUBLIC cxx_std_20)
target_compile_definitions(RetailLevel PRIVATE UE3_RETAIL_RECONSTRUCTION=1)
target_link_libraries(RetailLevel PUBLIC RetailCore RetailTravel)

if(BUILD_TESTING)
    set(launch ${runtime}/Launch)
    add_library(RetailLaunch STATIC
        ${launch}/EngineLaunch.cpp
        ${launch}/LaunchCommandLine.cpp
        ${launch}/LaunchEngineIni.cpp
        ${launch}/PackageEngineClassObjects.cpp
    )
    target_include_directories(RetailLaunch PUBLIC ${launch})
    target_compile_features(RetailLaunch PUBLIC cxx_std_20)
    target_link_libraries(RetailLaunch PUBLIC RetailCore)
    add_library(UE3::Launch ALIAS RetailLaunch)
endif()
if(WIN32)
    include("${runtime}/Platform/Windows/WindowsStructuredException.cmake")
    ue3_add_structured_exception_source(UE3NativeCore)
endif()

add_library(UE3::Core ALIAS RetailCore)
add_library(UE3::Travel ALIAS RetailTravel)
add_library(UE3::Level ALIAS RetailLevel)
add_library(UE3::Sequence ALIAS RetailSequence)
add_library(UE3::Matinee ALIAS RetailMatinee)
add_library(UE3::ActorMovement ALIAS RetailActorMovement)
add_library(UE3::BitCopy ALIAS RetailUE3BitCopy)

add_library(RetailEngine INTERFACE)
target_link_libraries(RetailEngine INTERFACE UE3NativeCore RetailUE3BitCopy)
add_library(UE3::Engine ALIAS RetailEngine)

if(UE3_BUILD_RETAIL_RUNTIME AND WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 4)
    set(stock_ue3 "${ue3_source}")
    enable_language(C)
    add_subdirectory(Development/External/MojoShader)
    add_subdirectory(Development/External/DirtySDK)
    include("${CMAKE_CURRENT_SOURCE_DIR}/Development/External/WindowsGraphicsHeaders.cmake")
    FetchContent_MakeAvailable(editor_nvapi EditorDXMath)
    set(retail_d3d9_runtime
        "${stock_ue3}/D3D9Drv/Src/BaseDevice.cpp"
        "${stock_ue3}/D3D9Drv/Src/CompatibilityEvaluator.cpp"
        "${stock_ue3}/D3D9Drv/Src/HardwareID.cpp"
        "${stock_ue3}/D3D9Drv/Src/VideoDevice.cpp"
        "${stock_ue3}/D3D9Drv/Src/D3D9Commands.cpp"
        "${stock_ue3}/D3D9Drv/Src/D3D9Device.cpp"
        "${stock_ue3}/D3D9Drv/Src/D3D9Drv.cpp"
        "${stock_ue3}/D3D9Drv/Src/D3D9IndexBuffer.cpp"
        "${stock_ue3}/D3D9Drv/Src/D3D9MeshUtils.cpp"
        "${stock_ue3}/D3D9Drv/Src/D3D9Query.cpp"
        "${stock_ue3}/D3D9Drv/Src/D3D9RenderTarget.cpp"
        "${stock_ue3}/D3D9Drv/Src/D3D9Shaders.cpp"
        "${stock_ue3}/D3D9Drv/Src/D3D9State.cpp"
        "${stock_ue3}/D3D9Drv/Src/D3D9Texture.cpp"
        "${stock_ue3}/D3D9Drv/Src/D3D9Util.cpp"
        "${stock_ue3}/D3D9Drv/Src/D3D9VertexBuffer.cpp"
        "${stock_ue3}/D3D9Drv/Src/D3D9VertexDeclaration.cpp"
        "${stock_ue3}/D3D9Drv/Src/D3D9Viewport.cpp"
    )
    add_library(UE3RetailRuntime OBJECT
        "${stock_ue3}/Core/Src/Color.cpp"
        "${stock_ue3}/Core/Src/ColorList.cpp"
        "${stock_ue3}/Core/Src/ConsoleManager.cpp"
        "${stock_ue3}/Engine/Debugger/UnDebuggerCore.cpp"
        "${stock_ue3}/Engine/Debugger/UnDelphiInterface.cpp"
        "${stock_ue3}/Engine/Debugger/UnWTInterface.cpp"
        "${stock_ue3}/Core/Src/CrossLevelReferences.cpp"
        "${stock_ue3}/Core/Src/FTableOfContents.cpp"
        "${stock_ue3}/Core/Src/UnAsyncWork.cpp"
        "${stock_ue3}/Core/Src/SHMath.cpp"
        "${stock_ue3}/Core/Src/UnBits.cpp"
        "${stock_ue3}/Core/Src/UnCoreNet.cpp"
        "${stock_ue3}/Core/Src/UnObjVer.cpp"
        "${stock_ue3}/ALAudio/Src/ALAudio.cpp"
        "${stock_ue3}/ALAudio/Src/ALAudioDevice.cpp"
        "${stock_ue3}/ALAudio/Src/ALEffectsManager.cpp"
        "${stock_ue3}/Editor/Src/Editor.cpp"
        "${stock_ue3}/Editor/Src/EditorNames.cpp"
        "${stock_ue3}/Editor/Src/TTFontImport.cpp"
        "${stock_ue3}/Editor/Src/UnEdTextureMovieFactory.cpp"
        "${stock_ue3}/Editor/Src/UnEdComponents.cpp"
        "${stock_ue3}/Editor/Src/PlayLevel.cpp"
        "${stock_ue3}/Editor/Src/RetailEditorEngine.cpp"
        "${stock_ue3}/Editor/Src/RetailEditorInit.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdTran.cpp"
        "${stock_ue3}/UnrealEd/Src/FEdObjectPropagator.cpp"
        "${stock_ue3}/Editor/Src/UnGeom.cpp"
        "${stock_ue3}/Editor/Src/UnGeomModifiers.cpp"
        "${stock_ue3}/Editor/Src/GeomModifierClip.cpp"
        "${stock_ue3}/Editor/Src/RetailGeometryMode.cpp"
        "${stock_ue3}/Engine/Src/UnClipMarker.cpp"
        "${stock_ue3}/Engine/Src/UnJuicePerformancePoint.cpp"
        "${stock_ue3}/Engine/Src/UnJuiceSubsystem.cpp"
        "${stock_ue3}/Engine/Src/UnMemoryBudgetSubsystem.cpp"
        "${stock_ue3}/Engine/Src/WorldActors.cpp"
        "${stock_ue3}/UnrealEd/Src/UnBsp.cpp"
        "${stock_ue3}/UnrealEd/Src/UnVisi.cpp"
        "${stock_ue3}/Editor/Src/RetailEditorObjectPropagation.cpp"
        "${stock_ue3}/Editor/Src/EditorViewportInput.cpp"
        "${stock_ue3}/UnrealEd/Src/ViewportInputReferences.cpp"
        "${stock_ue3}/Editor/Src/AnimationFactories.cpp"
        "${stock_ue3}/Editor/Src/SkeletalMeshFactory.cpp"
        "${stock_ue3}/Editor/Src/SpeedTreeFactory.cpp"
        "${stock_ue3}/Editor/Src/SkeletalMeshPSK.cpp"
        "${stock_ue3}/Editor/Src/SkeletalMeshReimport.cpp"
        "${stock_ue3}/Editor/Src/CubeBuilder.cpp"
        "${stock_ue3}/Editor/Src/CookerTextureFileCache.cpp"
        "${stock_ue3}/Editor/Src/CookJobs.cpp"
        "${stock_ue3}/Editor/Src/CookPackageInputs.cpp"
        "${stock_ue3}/Editor/Src/CookPackageIO.cpp"
        "${stock_ue3}/Editor/Src/CookPackagePlan.cpp"
        "${stock_ue3}/Editor/Src/CookPackageSelection.cpp"
        "${stock_ue3}/Editor/Src/CookPackagesMain.cpp"
        "${stock_ue3}/Editor/Src/CookPackageAssets.cpp"
        "${stock_ue3}/UnrealEd/Src/UnAudioCompress.cpp"
        "${stock_ue3}/Editor/Src/CookPackagesOptions.cpp"
        "${stock_ue3}/Editor/Src/CookPackagesCommandlet.cpp"
        "${stock_ue3}/Editor/Src/PersistentCookerData.cpp"
        "${stock_ue3}/Editor/Src/ScriptExporters.cpp"
        "${stock_ue3}/Editor/Src/UConformCommandlet.cpp"
        "${stock_ue3}/Editor/Src/UCreateDefaultStyleCommandlet.cpp"
        "${stock_ue3}/Editor/Src/AssetCreationFactories.cpp"
        "${stock_ue3}/Editor/Src/SoundFactories.cpp"
        "${stock_ue3}/Editor/Src/SoundExporters.cpp"
        "${stock_ue3}/UnrealEd/Src/AnalyzeCookedContentCommandlet.cpp"
        "${stock_ue3}/UnrealEd/Src/AnalyzeCookedPackagesCommandlet.cpp"
        "${stock_ue3}/UnrealEd/Src/AnalyzeFallbackMaterialsCommandlet.cpp"
        "${stock_ue3}/UnrealEd/Src/AnalyzeReferencedContentRetail.cpp"
        "${stock_ue3}/UnrealEd/Src/AnalyzeReferencedContentStats.cpp"
        "${stock_ue3}/UnrealEd/Src/AnalyzeReferencedContentReport.cpp"
        "${stock_ue3}/UnrealEd/Src/ScopedTransaction.cpp"
        "${stock_ue3}/UnrealEd/Src/SavePackageHelper.cpp"
        "${stock_ue3}/UnrealEd/Src/PackageHelperFunctions.cpp"
        "${stock_ue3}/UnrealEd/Src/PackageLoadingCommandlets.cpp"
        "${stock_ue3}/UnrealEd/Src/UAnalyzeScriptCommandlet.cpp"
        "${stock_ue3}/UnrealEd/Src/UBatchExportCommandlet.cpp"
        "${stock_ue3}/UnrealEd/Src/UBatchImportCommandlet.cpp"
        "${stock_ue3}/UnrealEd/Src/UExamineOutersCommandlet.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailEditorUtilityCommandlets.cpp"
        "${stock_ue3}/UnrealEd/Src/UStripSourceCommandlet.cpp"
        "${stock_ue3}/UnrealEd/Src/CutDownContentCommandlet.cpp"
        "${stock_ue3}/UnrealEd/Src/DiffPackagesCommandlet.cpp"
        "${stock_ue3}/UnrealEd/Src/DumpEmittersCommandlet.cpp"
        "${stock_ue3}/UnrealEd/Src/DumpLightmapInfoCommandlet.cpp"
        "${stock_ue3}/UnrealEd/Src/ExportLocCommandlet.cpp"
        "${stock_ue3}/UnrealEd/Src/FindDuplicateKismetObjectsCommandlet.cpp"
        "${stock_ue3}/UnrealEd/Src/ParticleLODAuditCommandlets.cpp"
        "${stock_ue3}/UnrealEd/Src/FixupEmittersCommandlet.cpp"
        "${stock_ue3}/UnrealEd/Src/FixupSourceUVsCommandlet.cpp"
        "${stock_ue3}/UnrealEd/Src/UFixAmbiguousMaterialParameters.cpp"
        "${stock_ue3}/UnrealEd/Src/UnFixupRedirectsCommandlet.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailPackageAuditCommandlets.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailStyleInspectionCommandlets.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailContentWrangleCommandlet.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailMaterialUsageCommandlet.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailPrecompileShadersCommandlet.cpp"
        "${stock_ue3}/Engine/Src/UnPatchCommandlets.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailResavePackagesCommandlet.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailWorldBuildCommandlets.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailMapInspectionCommandlets.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailAudioInspectionCommandlets.cpp"
        "${stock_ue3}/UnrealEd/Src/UBrushBuilder.cpp"
        "${stock_ue3}/UnrealEd/Src/UClassFactoryUC.cpp"
        "${stock_ue3}/UnrealEd/Src/UMakeCommandlet.cpp"
        "${stock_ue3}/UnrealEd/Src/UnScrCom.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdObject.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdBrushFactories.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdFonixFactory.cpp"
        "${stock_ue3}/UnrealEd/Src/UnStaticMeshCreate.cpp"
        "${stock_ue3}/UnrealEd/Src/UnStaticMeshEdit.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdLevelFactory.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdCsgSurface.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdExp.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdExpTerrain.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdFactTerrain.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdTextureFactories.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdTextureImport.cpp"
        "${stock_ue3}/UnrealEd/Src/UnParams.cpp"
        "${stock_ue3}/UnrealEd/Src/UnScrPrecom.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdSequenceFactory.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdCnst.cpp"
        "${stock_ue3}/UnrealEd/Src/UnAnalyzeContent.cpp"
        "${stock_ue3}/UnrealEd/Src/UnrealEd.cpp"
        "${stock_ue3}/UnrealEd/Src/UnrealEdNames.cpp"
        "${stock_ue3}/Launch/Src/LaunchMisc.cpp"
        "${stock_ue3}/Engine/Src/BatchedElements.cpp"
        "${stock_ue3}/Engine/Src/BoundShaderStateCache.cpp"
        "${stock_ue3}/Engine/Src/DrawingPolicy.cpp"
        "${stock_ue3}/Engine/Src/DynamicMeshBuilder.cpp"
        "${stock_ue3}/Engine/Src/FluidSurfaceActor.cpp"
        "${stock_ue3}/Engine/Src/FluidSurfaceComponent.cpp"
        "${stock_ue3}/Engine/Src/RetailFoliage.cpp"
        "${stock_ue3}/Engine/Src/ChartCreation.cpp"
        "${stock_ue3}/Engine/Src/DecalMaterial.cpp"
        "${stock_ue3}/Engine/Src/UnCurveEdPresetCurve.cpp"
        "${stock_ue3}/Engine/Src/DynamicRHI.cpp"
        "${stock_ue3}/Engine/Src/NullRHI.cpp"
        "${stock_ue3}/Engine/Src/NvApiWindows.cpp"
        "${stock_ue3}/Engine/Src/RHI.cpp"
        "${stock_ue3}/Engine/Src/SceneFilterRendering.cpp"
        "${stock_ue3}/Engine/Src/ScenePostProcessing.cpp"
        "${stock_ue3}/Engine/Src/AmbientOcclusionRendering.cpp"
        "${stock_ue3}/Engine/Src/LensFlare.cpp"
        "${stock_ue3}/Engine/Src/LensFlareRendering.cpp"
        "${stock_ue3}/Engine/Src/LensFlareVertexFactory.cpp"
        "${stock_ue3}/Engine/Src/ShaderComplexityRendering.cpp"
        "${stock_ue3}/Engine/Src/SceneRenderTargets.cpp"
        "${stock_ue3}/Engine/Src/ScreenRendering.cpp"
        "${stock_ue3}/Engine/Src/ue3stereo.cpp"
        "${stock_ue3}/Engine/Src/UnRenderUtils.cpp"
        "${stock_ue3}/Engine/Src/UnSceneCapture.cpp"
        ${retail_d3d9_runtime}
        "${stock_ue3}/D3D9Drv/Src/D3D9ShaderCompiler.cpp"
        "${stock_ue3}/Engine/Src/CoverGroupRenderingComponent.cpp"
        "${stock_ue3}/Engine/Src/DebugRenderSceneProxy.cpp"
        "${stock_ue3}/Engine/Src/PathRenderingComponent.cpp"
        "${stock_ue3}/Engine/Src/ShaderCompiler.cpp"
        "${stock_ue3}/D3D10Drv/Src/D3D10ShaderCompiler.cpp"
        "${stock_ue3}/Engine/Src/UnConsoleTools.cpp"
        "${stock_ue3}/Engine/Src/ShaderManager.cpp"
        "${stock_ue3}/Engine/Src/LocalizationExport.cpp"
        "${stock_ue3}/Engine/Src/ShaderCache.cpp"
        "${stock_ue3}/Engine/Src/GlobalShader.cpp"
        "${stock_ue3}/Engine/Src/MaterialShader.cpp"
        "${stock_ue3}/Engine/Src/MeshMaterialShader.cpp"
        "${stock_ue3}/Engine/Src/VertexFactory.cpp"
        "${stock_ue3}/Engine/Src/BasePassRendering.cpp"
        "${stock_ue3}/Engine/Src/BasePassShaderTypes.cpp"
        "${stock_ue3}/Engine/Src/FogRendering.cpp"
        "${stock_ue3}/Engine/Src/HeightFogComponent.cpp"
        "${stock_ue3}/Engine/Src/HeightFogShaderParameters.cpp"
        "${stock_ue3}/Engine/Src/FogVolumeShaderParameters.cpp"
        "${stock_ue3}/Engine/Src/FogVolumeDensityComponents.cpp"
        "${stock_ue3}/Engine/Src/FogVolumeRendering.cpp"
        "${stock_ue3}/Engine/Src/LocalVertexFactory.cpp"
        "${stock_ue3}/Engine/Src/LocalDecalVertexFactory.cpp"
        "${stock_ue3}/Engine/Src/LocalShadowVertexFactory.cpp"
        "${stock_ue3}/Engine/Src/RawIndexBuffer.cpp"
        "${stock_ue3}/../External/nvTriStrip/Src/NvTriStrip.cpp"
        "${stock_ue3}/../External/nvTriStrip/Src/NvTriStripObjects.cpp"
        "${stock_ue3}/Engine/Src/LocalVertexFactoryShaderParms.cpp"
        "${stock_ue3}/Engine/Src/FullScreenMovie.cpp"
        "${stock_ue3}/Engine/Src/SubtitleStorage.cpp"
        "${stock_ue3}/Engine/Src/Surface.cpp"
        "${stock_ue3}/Engine/Src/SystemSettings.cpp"
        "${stock_ue3}/Engine/Src/TileRendering.cpp"
        "${stock_ue3}/Engine/Src/TextureMovie.cpp"
        "${stock_ue3}/Engine/Src/TextureFlipbook.cpp"
        "${stock_ue3}/Engine/Src/TextureRenderTarget.cpp"
        "${stock_ue3}/Engine/Src/TextureRenderTarget2D.cpp"
        "${stock_ue3}/Engine/Src/TextureRenderTargetCube.cpp"
        "${stock_ue3}/Engine/Src/UnClient.cpp"
        "${stock_ue3}/Engine/Src/UnCodecs.cpp"
        "${stock_ue3}/Engine/Bink/Src/BinkMovieDecoder.cpp"
        "${stock_ue3}/Engine/Bink/Src/BinkMoviePlayback.cpp"
        "${stock_ue3}/Engine/Bink/Src/BinkDirectSound.cpp"
        "${stock_ue3}/Engine/Src/ParticleEmitter.cpp"
        "${stock_ue3}/Engine/Src/ParticleEmitterPool.cpp"
        "${stock_ue3}/Engine/Src/ParticleDataManager.cpp"
        "${stock_ue3}/Engine/Src/UnParticleComponents.cpp"
        "${stock_ue3}/Engine/Src/UnInterpCurveEdSetup.cpp"
        "${stock_ue3}/Engine/Src/UnInterpTrack.cpp"
        "${stock_ue3}/Engine/Src/ParticleBeamTrailVertexFactory.cpp"
        "${stock_ue3}/Engine/Src/ParticleInstancedMeshVertexFactory.cpp"
        "${stock_ue3}/Engine/Src/ParticleSubUVVertexFactory.cpp"
        "${stock_ue3}/Engine/Src/ParticleVertexFactory.cpp"
        "${stock_ue3}/Engine/Src/UnParticleSystemRender.cpp"
        "${stock_ue3}/Engine/Src/ParticleEmitterInstances.cpp"
        "${stock_ue3}/Engine/Src/ParticleBeam2EmitterInstance.cpp"
        "${stock_ue3}/Engine/Src/ParticleTrail2EmitterInstance.cpp"
        "${stock_ue3}/Engine/Src/ParticleLODLevel.cpp"
        "${stock_ue3}/Engine/Src/ParticleModule.cpp"
        "${stock_ue3}/Engine/Src/PhysicalMaterial.cpp"
        "${stock_ue3}/Engine/Src/ParticleModuleRequired.cpp"
        "${stock_ue3}/Engine/Src/ParticleModuleTypeDataMesh.cpp"
        "${stock_ue3}/Engine/Src/ParticleParameterDistributions.cpp"
        "${stock_ue3}/Engine/Src/UnDistributions.cpp"
        "${stock_ue3}/Engine/Src/ParticleModules_Collision.cpp"
        "${stock_ue3}/Engine/Src/ParticleModules_Color.cpp"
        "${stock_ue3}/Engine/Src/ParticleModules_Kinematics.cpp"
        "${stock_ue3}/Engine/Src/ParticleModules_Location.cpp"
        "${stock_ue3}/Engine/Src/ParticleModules_Material.cpp"
        "${stock_ue3}/Engine/Src/ParticleModules_Orbit.cpp"
        "${stock_ue3}/Engine/Src/ParticleModules_Size.cpp"
        "${stock_ue3}/Engine/Src/ParticleModules_Spawn.cpp"
        "${stock_ue3}/Engine/Src/ParticleModules_SubUV.cpp"
        "${stock_ue3}/Engine/Src/ParticleModules_Velocity.cpp"
        "${stock_ue3}/Engine/Src/UnParticleBeamModules.cpp"
        "${stock_ue3}/Engine/Src/UnParticleTrailModules.cpp"
        "${stock_ue3}/Engine/Src/PrimitiveComponent.cpp"
        "${stock_ue3}/Engine/Src/DepthRendering.cpp"
        "${stock_ue3}/Engine/Src/DistortionRendering.cpp"
        "${stock_ue3}/Engine/Src/DecalActor.cpp"
        "${stock_ue3}/Engine/Src/DecalManager.cpp"
        "${stock_ue3}/Engine/Src/DecalRendering.cpp"
        "${stock_ue3}/Engine/Src/DecalRenderData.cpp"
        "${stock_ue3}/Engine/Src/DecalComponentState.cpp"
        "${stock_ue3}/Engine/Src/DecalComponentAttachment.cpp"
        "${stock_ue3}/Engine/Src/DecalComponentLifecycle.cpp"
        "${stock_ue3}/Engine/Src/DecalComponentQuery.cpp"
        "${stock_ue3}/Engine/Src/DOFAndBloomEffect.cpp"
        "${stock_ue3}/Engine/Src/UberPostProcessEffect.cpp"
        "${stock_ue3}/Engine/Src/TranslucentRendering.cpp"
        "${stock_ue3}/Engine/Src/PrimitiveComponentScene.cpp"
        "${stock_ue3}/Engine/Src/PrimitiveSceneInfo.cpp"
        "${stock_ue3}/Engine/Src/Scene.cpp"
        "${stock_ue3}/Engine/Src/ConvexVolume.cpp"
        "${stock_ue3}/Engine/Src/UnCanvas.cpp"
        "${stock_ue3}/Engine/Src/UnFont.cpp"
        "${stock_ue3}/Engine/Src/HitProxies.cpp"
        "${stock_ue3}/Engine/Src/CanvasScene.cpp"
        "${stock_ue3}/Engine/Src/UnViewportGeometry.cpp"
        "${stock_ue3}/Engine/Src/UnLocalPlayerView.cpp"
        "${stock_ue3}/Engine/Src/UnPlayerExec.cpp"
        "${stock_ue3}/Engine/Src/UnGameViewport.cpp"
        "${stock_ue3}/Engine/Src/UnGameViewportInput.cpp"
        "${stock_ue3}/Engine/Src/UnGameViewportExec.cpp"
        "${stock_ue3}/Engine/Src/UnGameConsole.cpp"
        "${stock_ue3}/Engine/Src/UIConsoleEntry.cpp"
        "${stock_ue3}/Engine/Src/UnPlayerManagerInteraction.cpp"
        "${stock_ue3}/Engine/Src/UnStatChart.cpp"
        "${stock_ue3}/Engine/Src/UnSubtitleManager.cpp"
        "${stock_ue3}/Engine/Src/UnInterpolation.cpp"
        "${stock_ue3}/Engine/Src/UnInterpolationCurveEd.cpp"
        "${stock_ue3}/Engine/Src/UnInterpolationDraw.cpp"
        "${stock_ue3}/Engine/Src/SceneCore.cpp"
        "${stock_ue3}/Engine/Src/SceneHitProxyRendering.cpp"
        "${stock_ue3}/Engine/Src/SceneOcclusion.cpp"
        "${stock_ue3}/Engine/Src/SceneRendering.cpp"
        "${stock_ue3}/Engine/Src/VelocityRendering.cpp"
        "${stock_ue3}/Engine/Src/SpriteComponent.cpp"
        "${stock_ue3}/Engine/Src/RenderingThread.cpp"
        "${stock_ue3}/Engine/Src/RenderResource.cpp"
        "${stock_ue3}/Engine/Src/StaticBoundShaderState.cpp"
        "${stock_ue3}/Engine/Src/Material.cpp"
        "${stock_ue3}/Engine/Src/MaterialExpressionCore.cpp"
        "${stock_ue3}/Engine/Src/MaterialExpressionLighting.cpp"
        "${stock_ue3}/Engine/Src/MaterialExpressionMath.cpp"
        "${stock_ue3}/Engine/Src/MaterialExpressionSampling.cpp"
        "${stock_ue3}/Engine/Src/MaterialExpressionScene.cpp"
        "${stock_ue3}/Engine/Src/MaterialInstance.cpp"
        "${stock_ue3}/Engine/Src/MaterialInstanceConstant.cpp"
        "${stock_ue3}/Engine/Src/MaterialInstanceTimeVarying.cpp"
        "${stock_ue3}/Engine/Src/MaterialShared.cpp"
        "${stock_ue3}/Engine/Src/LightMeshRendering.cpp"
        "${stock_ue3}/Engine/Src/LightFunctionRendering.cpp"
        "${stock_ue3}/Engine/Src/ShadowProjection.cpp"
        "${stock_ue3}/Engine/Src/BranchingPCFShadowRendering.cpp"
        "${stock_ue3}/Engine/Src/ShadowSetup.cpp"
        "${stock_ue3}/Engine/Src/ShadowDepthRendering.cpp"
        "${stock_ue3}/Engine/Src/LightRendering.cpp"
        "${stock_ue3}/Engine/Src/Texture.cpp"
        "${stock_ue3}/Engine/Src/Texture2D.cpp"
        "${stock_ue3}/Engine/Src/ImageUtils.cpp"
        "${stock_ue3}/Engine/Src/Texture2DComposite.cpp"
        "${stock_ue3}/Engine/Src/UnContentStreaming.cpp"
        "${stock_ue3}/Engine/Src/UIDataStoreBase.cpp"
        "${stock_ue3}/Engine/Src/UIDataStoreStringAliasMap.cpp"
        "${stock_ue3}/Engine/Src/UIResourceDataStores.cpp"
        "${stock_ue3}/Engine/Src/UISettingsStores.cpp"
        "${stock_ue3}/Engine/Src/PlayerOwnerDataStore.cpp"
        "${stock_ue3}/Engine/Src/CurrentGameDataStore.cpp"
        "${stock_ue3}/Engine/Src/UIDataStoreGameResource.cpp"
        "${stock_ue3}/Engine/Src/UIResourceDataProvider.cpp"
        "${stock_ue3}/Engine/Src/UISkin.cpp"
        "${stock_ue3}/Engine/Src/UIStyle.cpp"
        "${stock_ue3}/Engine/Src/UIStyleCombo.cpp"
        "${stock_ue3}/Engine/Src/UIStyleData.cpp"
        "${stock_ue3}/Engine/Src/UITexture.cpp"
        "${stock_ue3}/Engine/Src/UICompDrawString.cpp"
        "${stock_ue3}/Engine/Src/UICompDrawStringEditbox.cpp"
        "${stock_ue3}/Engine/Src/UIEditBox.cpp"
        "${stock_ue3}/Engine/Src/UISlider.cpp"
        "${stock_ue3}/Engine/Src/UIProgressBar.cpp"
        "${stock_ue3}/Engine/Src/UIOptionList.cpp"
        "${stock_ue3}/Engine/Src/UIEditboxString.cpp"
        "${stock_ue3}/Engine/Src/UILabel.cpp"
        "${stock_ue3}/Engine/Src/UIToolTip.cpp"
        "${stock_ue3}/Engine/Src/UIString.cpp"
        "${stock_ue3}/Engine/Src/UITextureRender.cpp"
        "${stock_ue3}/Engine/Src/TextureCube.cpp"
        "${stock_ue3}/Engine/Src/UnTexCompress.cpp"
        "${stock_ue3}/Engine/Src/RetailDxt.cpp"
        "${stock_ue3}/Engine/Src/USettings.cpp"
        "${stock_ue3}/Engine/Src/UOnlineProfileSettings.cpp"
        "${stock_ue3}/Engine/Src/UOnlinePlayerStorage.cpp"
        "${stock_ue3}/Engine/Src/UnOnlineStats.cpp"
        "${stock_ue3}/Engine/Src/UIDataStoreOnlineStats.cpp"
        "${stock_ue3}/Engine/Src/UIDataStoreOnlineGameSearch.cpp"
        "${stock_ue3}/Engine/Src/UIOnlineSettingsDataProvider.cpp"
        "${stock_ue3}/Engine/Src/UIOnlineProfileDataProvider.cpp"
        "${stock_ue3}/Engine/Src/UIOnlinePlayerDataStore.cpp"
        "${stock_ue3}/Engine/Src/UIOnlineSocialDataProvider.cpp"
        "${stock_ue3}/Engine/Src/UnActor.cpp"
        "${stock_ue3}/Engine/Src/UnErrorChecking.cpp"
        "${stock_ue3}/Engine/Src/AFileLog.cpp"
        "${stock_ue3}/Engine/Src/Localization.cpp"
        "${stock_ue3}/Engine/Src/UnLinkedObjDrawUtils.cpp"
        "${stock_ue3}/Engine/Src/UnActorLifecycle.cpp"
        "${stock_ue3}/Engine/Src/UnSelection.cpp"
        "${stock_ue3}/Engine/Src/UnActorPhysics.cpp"
        "${stock_ue3}/Engine/Src/UnActorRigidBodyState.cpp"
        "${stock_ue3}/Engine/Src/UnActorRigidBodyLifecycle.cpp"
        "${stock_ue3}/Engine/Src/UnLOI.cpp"
        "${stock_ue3}/Engine/Src/UnActorNative.cpp"
        "${stock_ue3}/Engine/Src/UnActorTimers.cpp"
        "${stock_ue3}/Engine/Src/UnActorComponent.cpp"
        "${stock_ue3}/Engine/Src/UnAudio.cpp"
        "${stock_ue3}/Engine/Src/PortalVolume.cpp"
        "${stock_ue3}/Engine/Src/UnAudioSoundGroups.cpp"
        "${stock_ue3}/Engine/Src/UnAudioMixGroups.cpp"
        "${stock_ue3}/Engine/Src/UnAudioDecompress.cpp"
        "${stock_ue3}/Engine/Src/UnAudioEffect.cpp"
        "${stock_ue3}/Engine/Src/ReverbVolume.cpp"
        "${stock_ue3}/Engine/Src/UnAudioNodes.cpp"
        "${stock_ue3}/Engine/Src/UnAudioNodesDraw.cpp"
        "${stock_ue3}/Engine/Src/UnAudioTextToSpeech.cpp"
        "${stock_ue3}/Engine/Src/UnAnimLifecycle.cpp"
        "${stock_ue3}/Engine/Src/UnAnimNodeBlend.cpp"
        "${stock_ue3}/Engine/Src/UnAnimAimOffset.cpp"
        "${stock_ue3}/Engine/Src/UnAnimBlendList.cpp"
        "${stock_ue3}/Engine/Src/UnAnimBlendSpecializationsRetail.cpp"
        "${stock_ue3}/Engine/Src/UnAnimLegacyProfile.cpp"
        "${stock_ue3}/Engine/Src/UnAnimNodeBlendPerBoneRetail.cpp"
        "${stock_ue3}/Engine/Src/UnAnimationActionsRetail.cpp"
        "${stock_ue3}/Engine/Src/UnAnimNotify.cpp"
        "${stock_ue3}/Engine/Src/UnAnimPose.cpp"
        "${stock_ue3}/Engine/Src/UnAnimPlay.cpp"
        "${stock_ue3}/Engine/Src/UnAnimTreeDraw.cpp"
        "${stock_ue3}/Engine/Src/UnAnimTreeRuntime.cpp"
        "${stock_ue3}/Engine/Src/UnAnimSequence.cpp"
        "${stock_ue3}/Engine/Src/AnimationCompressionRetail.cpp"
        "${stock_ue3}/Engine/Src/UnAnimSet.cpp"
        "${stock_ue3}/Engine/Src/UnAnimatedCamera.cpp"
        "${stock_ue3}/Engine/Src/DemoRecording.cpp"
        "${stock_ue3}/Engine/Src/UnBunch.cpp"
        "${stock_ue3}/Engine/Src/UnCamera.cpp"
        "${stock_ue3}/Engine/Src/UnCameraAnimInst.cpp"
        "${stock_ue3}/Engine/Src/UnChan.cpp"
        "${stock_ue3}/Engine/Src/UnConn.cpp"
        "${stock_ue3}/Engine/Src/UnNetDrv.cpp"
        "${stock_ue3}/Engine/Src/UnPenLev.cpp"
        "${stock_ue3}/Engine/Src/UnCheckpoint.cpp"
        "${stock_ue3}/Engine/Src/UnConsoleSupportContainer.cpp"
        "${stock_ue3}/Engine/Src/UnController.cpp"
        "${stock_ue3}/Engine/Src/UnVehicle.cpp"
        "${stock_ue3}/Engine/Src/UnSVehicle.cpp"
        "${stock_ue3}/Engine/Src/UnCar.cpp"
        "${stock_ue3}/Engine/Src/UnTank.cpp"
        "${stock_ue3}/Engine/Src/UnDOFEffect.cpp"
        "${stock_ue3}/Engine/Src/UnMotionBlurEffect.cpp"
        "${stock_ue3}/Engine/Src/UnCover.cpp"
        "${stock_ue3}/Engine/Src/CoverMeshComponent.cpp"
        "${stock_ue3}/Engine/Src/UnCoverGroup.cpp"
        "${stock_ue3}/Engine/Src/UnEngine.cpp"
        "${stock_ue3}/Engine/Src/InputInteraction.cpp"
        "${stock_ue3}/Engine/Src/UILayerBase.cpp"
        "${stock_ue3}/Engine/Src/UIState.cpp"
        "${stock_ue3}/Engine/Src/UISequence.cpp"
        "${stock_ue3}/Engine/Src/UIEvent.cpp"
        "${stock_ue3}/Engine/Src/UIAction.cpp"
        "${stock_ue3}/Engine/Src/UIActionDataStoreField.cpp"
        "${stock_ue3}/Engine/Src/UIScreenObject.cpp"
        "${stock_ue3}/Engine/Src/UIObject.cpp"
        "${stock_ue3}/Engine/Src/UIPrefab.cpp"
        "${stock_ue3}/Engine/Src/UIWidgetAnimation.cpp"
        "${stock_ue3}/Engine/Src/UIScrollbar.cpp"
        "${stock_ue3}/Engine/Src/UIScrollFrame.cpp"
        "${stock_ue3}/Engine/Src/UIWidgetGeometry.cpp"
        "${stock_ue3}/Engine/Src/UIMeshWidget.cpp"
        "${stock_ue3}/Engine/Src/UIDataStoreInterfaces.cpp"
        "${stock_ue3}/Engine/Src/UIDataStoreClient.cpp"
        "${stock_ue3}/Engine/Src/UIDynamicFieldProvider.cpp"
        "${stock_ue3}/Engine/Src/UIDynamicFieldCollections.cpp"
        "${stock_ue3}/Engine/Src/UIDynamicFieldProviderNative.cpp"
        "${stock_ue3}/Engine/Src/UIComponent.cpp"
        "${stock_ue3}/Engine/Src/UICompDrawImage.cpp"
        "${stock_ue3}/Engine/Src/UIImage.cpp"
        "${stock_ue3}/Engine/Src/UIPanel.cpp"
        "${stock_ue3}/Engine/Src/UIFrameBox.cpp"
        "${stock_ue3}/Engine/Src/UISafeRegionPanel.cpp"
        "${stock_ue3}/Engine/Src/UICustomSkin.cpp"
        "${stock_ue3}/Engine/Src/UIButton.cpp"
        "${stock_ue3}/Engine/Src/UIChoiceWidgets.cpp"
        "${stock_ue3}/Engine/Src/UITabControl.cpp"
        "${stock_ue3}/Engine/Src/ScopedObjectStateChange.cpp"
        "${stock_ue3}/Engine/Src/SceneDataStore.cpp"
        "${stock_ue3}/Engine/Src/UIScene.cpp"
        "${stock_ue3}/Engine/Src/UISceneLifecycle.cpp"
        "${stock_ue3}/Engine/Src/UIContextMenu.cpp"
        "${stock_ue3}/Engine/Src/UIList.cpp"
        "${stock_ue3}/Engine/Src/UIListPresenter.cpp"
        "${stock_ue3}/Engine/Src/UnIn.cpp"
        "${stock_ue3}/Engine/Src/UnEngineNames.cpp"
        "${stock_ue3}/Engine/Src/UnFaceFXAnimSet.cpp"
        "${stock_ue3}/Engine/Src/UnFaceFXAsset.cpp"
        "${stock_ue3}/Engine/FaceFX/RetailFaceFXArchive.cpp"
        "${stock_ue3}/Engine/FaceFX/RetailFaceFXPlayer.cpp"
        "${stock_ue3}/Engine/Src/UnForceFeedbackWaveform.cpp"
        "${stock_ue3}/Engine/Src/UnFPoly.cpp"
        "${stock_ue3}/Engine/Src/UnGame.cpp"
        "${stock_ue3}/Engine/Src/UnGuidCache.cpp"
        "${stock_ue3}/Engine/Src/UnLevel.cpp"
        "${stock_ue3}/Engine/Src/UnLevelStreamingVolumes.cpp"
        "${stock_ue3}/Engine/Src/UnLightMap.cpp"
        "${stock_ue3}/Engine/Src/SpeedTree.cpp"
        "${stock_ue3}/Engine/Src/SpeedTreeActorFactory.cpp"
        "${stock_ue3}/Engine/Src/SpeedTreeComponent.cpp"
        "${stock_ue3}/Engine/Src/SpeedTreeComponentFactory.cpp"
        "${stock_ue3}/Engine/Src/UnShadowMap.cpp"
        "${stock_ue3}/Engine/Src/UnTerrain.cpp"
        "${stock_ue3}/Engine/Src/UnTerrainBVTree.cpp"
        "${stock_ue3}/Engine/Src/UnTerrainCollision.cpp"
        "${stock_ue3}/Engine/Src/UnTerrainRender.cpp"
        "${stock_ue3}/Engine/Src/TerrainVertexFactory.cpp"
        "${stock_ue3}/Engine/Src/TerrainLight.cpp"
        "${stock_ue3}/Engine/Src/UnMaterialEffect.cpp"
        "${stock_ue3}/Engine/Src/UnModel.cpp"
        "${stock_ue3}/Engine/Src/UnModelComponent.cpp"
        "${stock_ue3}/Engine/Src/UnModelDecalQueries.cpp"
        "${stock_ue3}/Engine/Src/UnModelFastLineCheck.cpp"
        "${stock_ue3}/Engine/Src/UnModelQueries.cpp"
        "${stock_ue3}/Engine/Src/HModel.cpp"
        "${stock_ue3}/Engine/Src/UnModelResources.cpp"
        "${stock_ue3}/Engine/Src/BSPOps.cpp"
        "${stock_ue3}/Engine/Src/UnModelRender.cpp"
        "${stock_ue3}/Engine/Src/UnNavigationPoint.cpp"
        "${stock_ue3}/Engine/Src/UnOctree.cpp"
        "${stock_ue3}/Engine/Src/UnOctreeQueries.cpp"
        "${stock_ue3}/Engine/Src/UnPath.cpp"
        "${stock_ue3}/Engine/Src/UnPawn.cpp"
        "${stock_ue3}/Engine/Src/UnPawnPhysics.cpp"
        "${stock_ue3}/Engine/Src/UnPawnGroundPhysics.cpp"
        "${stock_ue3}/Engine/Src/UnPNG.cpp"
        "${stock_ue3}/Engine/Src/UnPostProcess.cpp"
        "${stock_ue3}/Engine/Src/UnPhysActorRetailProps.cpp"
        "${stock_ue3}/Engine/Src/UnPhysConstraintFrames.cpp"
        "${stock_ue3}/Engine/Src/UnPhysShapeDrawing.cpp"
        "${stock_ue3}/Engine/Src/UnPhysShapeCollision.cpp"
        "${stock_ue3}/Engine/Src/UnPhysMesh.cpp"
        "${stock_ue3}/Engine/Src/UnPrefabOwnership.cpp"
        "${stock_ue3}/Engine/Src/UnPrefab.cpp"
        "${stock_ue3}/Engine/Src/LevelUtils.cpp"
        "${stock_ue3}/Engine/Src/EngineUtils.cpp"
        "${stock_ue3}/Engine/Src/StreamingPauseRendering.cpp"
        "${stock_ue3}/Engine/Src/UnPhysDrawing.cpp"
        "${stock_ue3}/Engine/Src/UnReach.cpp"
        "${stock_ue3}/Engine/Src/UnRetailCrowd.cpp"
        "${stock_ue3}/Engine/Src/UnRoute.cpp"
        "${stock_ue3}/Engine/Src/UnScript.cpp"
        "${stock_ue3}/Engine/Src/UnSequenceAction.cpp"
        "${stock_ue3}/Engine/Src/UnSequenceConditions.cpp"
        "${stock_ue3}/Engine/Src/UnSequenceTiming.cpp"
        "${stock_ue3}/Engine/Src/UnSequenceActorFactory.cpp"
        "${stock_ue3}/Engine/Src/UnSequenceOp.cpp"
        "${stock_ue3}/Engine/Src/UnActorFactory.cpp"
        "${stock_ue3}/Engine/Src/UnSequenceScheduler.cpp"
        "${stock_ue3}/Engine/Src/UnSequenceFrame.cpp"
        "${stock_ue3}/Engine/Src/UnSequenceObjectList.cpp"
        "${stock_ue3}/Engine/Src/UnSequenceEvent.cpp"
        "${stock_ue3}/Engine/Src/UnSequenceObjectVariables.cpp"
        "${stock_ue3}/Engine/Src/UnSequenceMusic.cpp"
        "${stock_ue3}/Engine/Src/UnSequenceVariables.cpp"
        "${stock_ue3}/Engine/Src/UnSequenceStreaming.cpp"
        "${stock_ue3}/Engine/Src/UnSkelControlBase.cpp"
        "${stock_ue3}/Engine/Src/UnSkelControlLimbRetail.cpp"
        "${stock_ue3}/Engine/Src/UnSkelControlLookAtRetail.cpp"
        "${stock_ue3}/Engine/Src/UnSkelControlSingleBone.cpp"
        "${stock_ue3}/Engine/Src/UnSkelControlCurvesRetail.cpp"
        "${stock_ue3}/Engine/Src/UnSkeletalComponent.cpp"
        "${stock_ue3}/Engine/Src/UnSkeletalComponentCollision.cpp"
        "${stock_ue3}/Engine/Src/UnSkeletalComponentPose.cpp"
        "${stock_ue3}/Engine/Src/UnAnimNodeSlot.cpp"
        "${stock_ue3}/Engine/Src/UnAnimNodeSynch.cpp"
        "${stock_ue3}/Engine/Src/UnStaticMesh.cpp"
        "${stock_ue3}/Engine/Src/UnStaticMeshArchive.cpp"
        "${stock_ue3}/Engine/Src/UnStaticMeshBuild.cpp"
        "${stock_ue3}/Engine/Src/UnStaticMeshComponent.cpp"
        "${stock_ue3}/Engine/Src/UnStaticMeshLight.cpp"
        "${stock_ue3}/Engine/Src/DrawFrustumComponent.cpp"
        "${stock_ue3}/Engine/Src/DrawLightRadiusComponent.cpp"
        "${stock_ue3}/Engine/Src/RouteRenderingComponent.cpp"
        "${stock_ue3}/Engine/Src/UnBrushComponent.cpp"
        "${stock_ue3}/Engine/Src/UnStaticMeshCollision.cpp"
        "${stock_ue3}/Engine/Src/UnStaticMeshRender.cpp"
        "${stock_ue3}/Engine/Src/UnStaticMeshResources.cpp"
        "${stock_ue3}/Engine/Src/UnFracturedStaticMesh.cpp"
        "${stock_ue3}/Engine/Src/UnMorphMesh.cpp"
        "${stock_ue3}/Engine/Src/UnMorphRetail.cpp"
        "${stock_ue3}/Engine/Src/UnSkeletalMeshActorRetail.cpp"
        "${stock_ue3}/Engine/Src/UnSkeletalMeshArchive.cpp"
        "${stock_ue3}/Engine/Src/UnSkeletalTools.cpp"
        "${stock_ue3}/Engine/Src/UnPhysAnim.cpp"
        "${stock_ue3}/Engine/Src/UnSkeletalMeshSocket.cpp"
        "${stock_ue3}/Engine/Src/UnSkeletalMeshCollision.cpp"
        "${stock_ue3}/Engine/Src/UnSkeletalMeshSceneProxy.cpp"
        "${stock_ue3}/Engine/Src/ShadowVolumeRendering.cpp"
        "${stock_ue3}/Engine/Src/LightComponent.cpp"
        "${stock_ue3}/Engine/Src/UnLight.cpp"
        "${stock_ue3}/Engine/Src/LightEnvironmentComponent.cpp"
        "${stock_ue3}/Engine/Src/DynamicLightEnvironmentComponent.cpp"
        "${stock_ue3}/Engine/Src/DirectionalLightComponent.cpp"
        "${stock_ue3}/Engine/Src/PointLightComponent.cpp"
        "${stock_ue3}/Engine/Src/SpotLightComponent.cpp"
        "${stock_ue3}/Engine/Src/SkyLightComponent.cpp"
        "${stock_ue3}/Engine/Src/SphericalHarmonicLightComponent.cpp"
        "${stock_ue3}/Engine/Src/LightSceneInfo.cpp"
        "${stock_ue3}/Engine/Src/UnSkeletalRender.cpp"
        "${stock_ue3}/Engine/Src/UnSkeletalRenderCPUSkin.cpp"
        "${stock_ue3}/Engine/Src/UnSkeletalRenderGPUSkin.cpp"
        "${stock_ue3}/Engine/Src/GPUSkinVertexFactory.cpp"
        "${stock_ue3}/Engine/Src/UnkDOP.cpp"
        "${stock_ue3}/Engine/Src/UnCollision.cpp"
        "${stock_ue3}/Engine/Src/UnURL.cpp"
        "${stock_ue3}/Engine/Src/UnWorld.cpp"
        "${stock_ue3}/Engine/Src/UnWorldMoveActor.cpp"
        "${stock_ue3}/Engine/Src/UnWorldTick.cpp"
        "${stock_ue3}/Engine/Src/UnWorldPlayerSpawn.cpp"
        "${stock_ue3}/Engine/Src/UnWorldInfo.cpp"
        "${stock_ue3}/Engine/Src/UnVolume.cpp"
        "${stock_ue3}/Engine/Src/UnPortalTeleporter.cpp"
        "${stock_ue3}/Engine/Src/Fonix.cpp"
        "${stock_ue3}/Engine/Src/VoiceInterfaceCommon.cpp"
        "${stock_ue3}/GameFramework/Src/GameBreakableActor.cpp"
        "${stock_ue3}/GameFramework/Src/GameController.cpp"
        "${stock_ue3}/GameFramework/Src/GameFramework.cpp"
        "${stock_ue3}/GameFramework/Src/GameSkelControls.cpp"
        "${stock_ue3}/IpDrv/Src/IpDrv.cpp"
        "${stock_ue3}/IpDrv/Src/HTTPDownload.cpp"
        "${stock_ue3}/IpDrv/Src/OnlineGameInterfaceImpl.cpp"
        "${stock_ue3}/IpDrv/Src/OnlineSubsystemCommonImpl.cpp"
        "${stock_ue3}/IpDrv/Src/TcpNetDriver.cpp"
        "${stock_ue3}/IpDrv/Src/UnSocket.cpp"
        "${stock_ue3}/IpDrv/Src/UnSocketWin.cpp"
        "${stock_ue3}/IpDrv/Src/FRemotePropagator.cpp"
        "${stock_ue3}/IpDrv/Src/FRemotePropagatorNet.cpp"
        "${stock_ue3}/IpDrv/Src/InternetLink.cpp"
        "${stock_ue3}/Engine/Src/UnStandardObjectPropagator.cpp"
        "${stock_ue3}/OnlineSubsystemPC/Src/OnlineSubsystemPC.cpp"
        "${stock_ue3}/Engine/Src/UOnlineSubsystem.cpp"
        "${stock_ue3}/Engine/Src/UnDownload.cpp"
        "${stock_ue3}/OnlineSubsystemPC/Src/OnlineSubsystemPCPackage.cpp"
        "${stock_ue3}/OnlineSubsystemPC/Src/VoiceInterfacePC.cpp"
        "${stock_ue3}/WinDrv/Src/WinClient.cpp"
        "${stock_ue3}/WinDrv/Src/WinDisplayAdapters.cpp"
        "${stock_ue3}/WinDrv/Src/WinDrv.cpp"
        "${stock_ue3}/WinDrv/Src/WinViewport.cpp"
        "${stock_ue3}/WinDrv/Src/XnaForceFeedbackManager.cpp"
    )
    set(saved_retail_source_date_epoch "$ENV{SOURCE_DATE_EPOCH}")
    set(ENV{SOURCE_DATE_EPOCH} 1231421425)
    string(TIMESTAMP retail_build_date "%b %d %Y" UTC)
    string(REGEX REPLACE "^([A-Za-z][A-Za-z][A-Za-z]) 0" "\\1  " retail_build_date "${retail_build_date}")
    if(saved_retail_source_date_epoch STREQUAL "")
        unset(ENV{SOURCE_DATE_EPOCH})
    else()
        set(ENV{SOURCE_DATE_EPOCH} "${saved_retail_source_date_epoch}")
    endif()
    set_property(SOURCE "${stock_ue3}/Engine/Src/UnEngine.cpp"
        APPEND PROPERTY COMPILE_DEFINITIONS "UE3_RETAIL_BUILD_DATE=\"${retail_build_date}\"")
    target_include_directories(UE3RetailRuntime BEFORE PUBLIC
        "${stock_ue3}/../Retail/Src/Engine/Inc/Materials")
    target_include_directories(UE3RetailRuntime PUBLIC
        "${stock_ue3}/Launch/Inc"
        "${stock_ue3}/Core/Inc"
        "${stock_ue3}/Core/Inc/Licensee"
        "${stock_ue3}/Engine/Inc"
        "${stock_ue3}/GameFramework/Inc"
        "${stock_ue3}/IpDrv/Inc"
        "${stock_ue3}/WinDrv/Inc"
    )
    set_property(SOURCE
        "${stock_ue3}/Engine/Src/VoiceInterfaceCommon.cpp"
        "${stock_ue3}/OnlineSubsystemPC/Src/OnlineSubsystemPC.cpp"
        "${stock_ue3}/OnlineSubsystemPC/Src/OnlineSubsystemPCPackage.cpp"
        "${stock_ue3}/OnlineSubsystemPC/Src/VoiceInterfacePC.cpp"
        APPEND PROPERTY INCLUDE_DIRECTORIES "${stock_ue3}/Engine/Inc" "${stock_ue3}/OnlineSubsystemPC/Inc")
    set_property(SOURCE
        ${retail_d3d9_runtime}
        "${stock_ue3}/Engine/Src/NvApiWindows.cpp"
        "${stock_ue3}/Engine/Src/SceneRenderTargets.cpp"
        "${stock_ue3}/Engine/Src/ue3stereo.cpp"
        APPEND PROPERTY INCLUDE_DIRECTORIES
            "${stock_ue3}/D3D9Drv/Inc" "${editor_nvapi_SOURCE_DIR}" "${editordxmath_SOURCE_DIR}/Inc")
    set_property(SOURCE
        "${stock_ue3}/D3D9Drv/Src/D3D9ShaderCompiler.cpp"
        APPEND PROPERTY INCLUDE_DIRECTORIES "${stock_ue3}/D3D9Drv/Inc" "${CMAKE_BINARY_DIR}/include")
    set_property(SOURCE
        "${stock_ue3}/UnrealEd/Src/UMakeCommandlet.cpp"
        "${stock_ue3}/UnrealEd/Src/UnScrCom.cpp"
        "${stock_ue3}/UnrealEd/Src/UBatchImportCommandlet.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdObject.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdBrushFactories.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdFonixFactory.cpp"
        "${stock_ue3}/UnrealEd/Src/UnStaticMeshCreate.cpp"
        "${stock_ue3}/UnrealEd/Src/UnStaticMeshEdit.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdLevelFactory.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdCsgSurface.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdExp.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdExpTerrain.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdFactTerrain.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdTextureFactories.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdTextureImport.cpp"
        "${stock_ue3}/UnrealEd/Src/UnParams.cpp"
        "${stock_ue3}/Editor/Src/RetailEditorInit.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdTran.cpp"
        "${stock_ue3}/UnrealEd/Src/FEdObjectPropagator.cpp"
        APPEND PROPERTY INCLUDE_DIRECTORIES "${stock_ue3}/UnrealEd/Inc")
    set(retail_squish "${CMAKE_CURRENT_SOURCE_DIR}/Development/External/nvtt/src/src/nvtt/squish")
    set_property(SOURCE "${stock_ue3}/Engine/Src/Texture2D.cpp" "${retail_squish}/alpha.cpp"
        APPEND PROPERTY INCLUDE_DIRECTORIES "${retail_squish}")
    target_sources(UE3RetailRuntime PRIVATE
        "${retail_squish}/alpha.cpp"
        "${retail_squish}/colourblock.cpp"
        "${stock_ue3}/Engine/Src/UnNovodexGeomUtils.cpp"
        "${stock_ue3}/Engine/Src/UnNovodexLibs.cpp"
        "${stock_ue3}/Engine/Src/UnNovodexSupport.cpp"
        "${stock_ue3}/Engine/Src/UnPhysCollision.cpp"
        "${stock_ue3}/Engine/Src/UnPhysUtils.cpp"
        "${stock_ue3}/Engine/Src/PhysXVerticalEmitter.cpp"
        "${stock_ue3}/Engine/Src/PhysXParticleSystem.cpp"
        "${stock_ue3}/Engine/Src/ParticlePhysXMeshEmitterInstance.cpp"
        "${stock_ue3}/Engine/Src/ParticlePhysXSpriteEmitterInstance.cpp"
        "${stock_ue3}/Engine/Src/ParticleModules_PhysX.cpp"
        "${stock_ue3}/Engine/Src/PhysXParticleQueue.cpp"
        "${stock_ue3}/Engine/Src/PhysXParticleSet.cpp"
        "${stock_ue3}/Engine/Src/PhysXParticleSetMesh.cpp"
        "${stock_ue3}/Engine/Src/PhysXParticleSetSprite.cpp"
        "${stock_ue3}/Engine/Src/UnPhysAsset.cpp"
        "${stock_ue3}/Engine/Src/UnPhysAssetTools.cpp"
        "${stock_ue3}/Engine/Src/UnPhysComponent.cpp"
        "${stock_ue3}/Engine/Src/UnPhysForceActors.cpp"
        "${stock_ue3}/Engine/Src/UnPhysConstraint.cpp"
        "${stock_ue3}/Engine/Src/UnPhysLevel.cpp")
    ue3_link_retail_physx(UE3RetailRuntime)
    ue3_add_win32_import_library(RetailXInput "${ue3_source}/WinDrv/Src/XInput1_3.def")
    ue3_add_win32_import_library(RetailD3DXMath
        "${CMAKE_CURRENT_SOURCE_DIR}/Development/External/DirectX9/d3dx10_35.def")
    target_compile_definitions(UE3RetailRuntime PUBLIC _WINDOWS WIN32 UNICODE _UNICODE WITH_APEX=0 WITH_GFx=0 WITH_WINTAB=0 UE3_RETAIL_NATIVE_LOOKUP=1 UE3_RETAIL_BINK_MOVIES=1 UE3_WITH_DESKTOP_EDITOR=1)
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        target_compile_options(UE3RetailRuntime PUBLIC -fms-extensions)
        set_property(SOURCE "${stock_ue3}/Engine/Src/PrimitiveComponent.cpp" "${stock_ue3}/Engine/Src/UnAnimatedCamera.cpp" "${stock_ue3}/Engine/Src/UnCameraAnimInst.cpp" "${stock_ue3}/Engine/Src/UnModelFastLineCheck.cpp" "${stock_ue3}/Engine/Src/UnModelRender.cpp" "${stock_ue3}/Engine/Src/UnLOI.cpp"
            APPEND PROPERTY COMPILE_OPTIONS -ffp-contract=off)
    elseif(MSVC)
        set_property(SOURCE "${stock_ue3}/Engine/Src/PrimitiveComponent.cpp" "${stock_ue3}/Engine/Src/UnAnimatedCamera.cpp" "${stock_ue3}/Engine/Src/UnCameraAnimInst.cpp" "${stock_ue3}/Engine/Src/UnModelFastLineCheck.cpp" "${stock_ue3}/Engine/Src/UnModelRender.cpp" "${stock_ue3}/Engine/Src/UnLOI.cpp"
            APPEND PROPERTY COMPILE_OPTIONS /fp:strict)
    endif()
    add_subdirectory(Development/External/Ogg)
    add_subdirectory(Development/External/Vorbis)
    add_subdirectory(Development/External/OpenAL)
    add_dependencies(UE3RetailRuntime OpenAL)
    set_property(TARGET UE3RetailRuntime APPEND PROPERTY UE3_RUNTIME_DLLS "$<TARGET_FILE:OpenAL>")
    set_property(SOURCE
        "${stock_ue3}/ALAudio/Src/ALAudio.cpp"
        "${stock_ue3}/ALAudio/Src/ALAudioDevice.cpp"
        "${stock_ue3}/ALAudio/Src/ALEffectsManager.cpp"
        APPEND PROPERTY INCLUDE_DIRECTORIES "${stock_ue3}/ALAudio/Inc")
    add_subdirectory(Development/External/FFmpeg)
    set_property(TARGET UE3RetailRuntime APPEND PROPERTY UE3_RUNTIME_DLLS ${ue3_ffmpeg_runtime_dlls})
    target_link_libraries(UE3RetailRuntime PUBLIC
        UE3::avformat UE3::avcodec UE3::avutil UE3::swresample dsound
        vorbisfile vorbisenc vorbis Ogg::ogg UE3OpenALHeaders
        UE3::Engine RetailCoreCompression RetailPNG
        RetailFliteSpeech
        advapi32 d3d9 dbghelp dinput8 dxguid faultrep gdi32 imm32 powrprof psapi user32 wer ws2_32 RetailXInput RetailD3DXMath
    )
    add_subdirectory(Development/External/FCollada EXCLUDE_FROM_ALL)
    set(collada_editor "${stock_ue3}/UnrealEd")
    add_library(RetailColladaGeometry STATIC
        "${collada_editor}/Src/UnColladaMeshDocument.cpp"
        "${collada_editor}/Src/UnColladaStaticGeometry.cpp"
        "${collada_editor}/Src/UnColladaSmoothing.cpp"
        "${collada_editor}/Src/UnColladaSkeletalGeometry.cpp")
    target_include_directories(RetailColladaGeometry PUBLIC "${collada_editor}/Inc")
    target_compile_features(RetailColladaGeometry PRIVATE cxx_std_17)
    target_compile_definitions(RetailColladaGeometry PRIVATE NOMINMAX)
    target_link_libraries(RetailColladaGeometry PRIVATE UE3::FCollada)
    add_library(RetailColladaSkeletalMesh STATIC
        "${stock_ue3}/UnrealEd/Src/UnColladaSkeletalMesh.cpp"
        "${stock_ue3}/UnrealEd/Src/UnSkeletalMeshImport.cpp"
        "${stock_ue3}/Engine/Src/UnSkeletalRequiredBones.cpp"
        "${stock_ue3}/Engine/Src/UnSkeletalMeshSkinningBuild.cpp")
    target_compile_features(RetailColladaSkeletalMesh PRIVATE cxx_std_20)
    target_include_directories(RetailColladaSkeletalMesh PRIVATE $<TARGET_PROPERTY:UE3RetailRuntime,INCLUDE_DIRECTORIES>)
    target_compile_definitions(RetailColladaSkeletalMesh PRIVATE $<TARGET_PROPERTY:UE3RetailRuntime,COMPILE_DEFINITIONS>)
    target_compile_options(RetailColladaSkeletalMesh PRIVATE $<TARGET_PROPERTY:UE3RetailRuntime,COMPILE_OPTIONS>)
    target_link_libraries(RetailColladaSkeletalMesh PRIVATE RetailColladaGeometry)

    add_library(RetailColladaStaticMesh STATIC
        "${stock_ue3}/UnrealEd/Src/UnColladaStaticMesh.cpp")
    target_compile_features(RetailColladaStaticMesh PRIVATE cxx_std_20)
    target_include_directories(RetailColladaStaticMesh PRIVATE $<TARGET_PROPERTY:UE3RetailRuntime,INCLUDE_DIRECTORIES>)
    target_compile_definitions(RetailColladaStaticMesh PRIVATE $<TARGET_PROPERTY:UE3RetailRuntime,COMPILE_DEFINITIONS>)
    target_compile_options(RetailColladaStaticMesh PRIVATE $<TARGET_PROPERTY:UE3RetailRuntime,COMPILE_OPTIONS>)
    target_link_libraries(RetailColladaStaticMesh PRIVATE RetailColladaGeometry)

    add_subdirectory(Development/External/wxWidgets)
    add_subdirectory(Development/External/ConvexDecomposition)
    add_library(RetailUnrealEdDesktop STATIC
        "${stock_ue3}/Engine/Src/SplashScreen.cpp"
        "${stock_ue3}/Launch/Src/WxLaunchApp.cpp"
        "${stock_ue3}/UnrealEd/Src/FCallbackDeviceEditor.cpp"
        "${stock_ue3}/UnrealEd/Src/EditorBitmap.cpp"
        "${stock_ue3}/UnrealEd/Src/CurveEdPresets.cpp"
        "${stock_ue3}/UnrealEd/Src/WindowPlacement.cpp"
        "${stock_ue3}/UnrealEd/Src/UnrealEdAppFrame.cpp"
        "${stock_ue3}/UnrealEd/Src/ButtonBar.cpp"
        "${stock_ue3}/UnrealEd/Src/Bitmaps.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailUnrealEdApp.cpp"
        "${stock_ue3}/UnrealEd/Src/PropertyWindowManager.cpp"
        "${stock_ue3}/UnrealEd/Src/Controls.cpp"
        "${stock_ue3}/UnrealEd/Src/Utils.cpp"
        "${stock_ue3}/UnrealEd/Src/ConvexDecompTool.cpp"
        "${stock_ue3}/UnrealEd/Src/EdHook.cpp"
        "${stock_ue3}/UnrealEd/Src/Properties.cpp"
        "${stock_ue3}/UnrealEd/Src/UnUIEditorProperties.cpp"
        "${stock_ue3}/UnrealEd/Src/PropertyItemBindings.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailPropertyUtils.cpp"
        "${stock_ue3}/UnrealEd/Src/PropertyCurveEditor.cpp"
        "${stock_ue3}/UnrealEd/Src/ViewportsContainer.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailViewportTemplates.cpp"
        "${stock_ue3}/UnrealEd/Src/ViewportSplitterLayout.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailUnrealEdEngine.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailEditorPivot.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailEditorModes.cpp"
        "${stock_ue3}/UnrealEd/Src/New/Modes.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailEditorFrameMenus.cpp"
        "${stock_ue3}/UnrealEd/Src/UnShadow.cpp"
        "${stock_ue3}/UnrealEd/Src/StaticLightingAggregateMesh.cpp"
        "${stock_ue3}/UnrealEd/Src/StaticLightingLegacyCode.cpp"
        "${stock_ue3}/UnrealEd/Src/StaticLightingDebug.cpp"
        "${stock_ue3}/Engine/Src/UnModelLight.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailEditorMainMenu.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailEditorMainToolbar.cpp"
        "${stock_ue3}/UnrealEd/Src/DlgTransform.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailEditorActorTransform.cpp"
        "${stock_ue3}/UnrealEd/Src/EditorViewportActorTransform.cpp"
        "${stock_ue3}/UnrealEd/Src/EditorViewportClient.cpp"
        "${stock_ue3}/UnrealEd/Src/EditorViewportWidget.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailEditorMenuButton.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailEditorStatusBars.cpp"
        "${stock_ue3}/UnrealEd/Src/EditorFrameCommands.cpp"
        "${stock_ue3}/UnrealEd/Src/BusyCursor.cpp"
        "${stock_ue3}/UnrealEd/Src/FileDialog.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailEditorPackageSave.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailEditorObjectExec.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailEditorExec.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdGeometryExec.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdBspExec.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdActorExec.cpp"
        "${stock_ue3}/UnrealEd/Src/UnTurtleImport.cpp"
        "${stock_ue3}/UnrealEd/Src/InterpEditor.cpp"
        "${stock_ue3}/UnrealEd/Src/CameraAnimEditor.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailLensFlareEditor.cpp"
        "${stock_ue3}/UnrealEd/Src/DlgUISkinEditor.cpp"
        "${stock_ue3}/UnrealEd/Src/InterpEditorTools.cpp"
        "${stock_ue3}/UnrealEd/Src/DlgGenericComboEntry.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailDlgGenericStringEntry.cpp"
        "${stock_ue3}/UnrealEd/Src/Buttons.cpp"
        "${stock_ue3}/UnrealEd/Src/Dialogs.cpp"
        "${stock_ue3}/UnrealEd/Src/DlgNewGeneric.cpp"
        "${stock_ue3}/UnrealEd/Src/DlgSelectGroup.cpp"
        "${stock_ue3}/UnrealEd/Src/DlgActorFactory.cpp"
        "${stock_ue3}/UnrealEd/Src/DlgActorSearch.cpp"
        "${stock_ue3}/UnrealEd/Src/StartupTipDialog.cpp"
        "${stock_ue3}/UnrealEd/Src/UnrealEdApp.cpp"
        "${stock_ue3}/UnrealEd/Src/UnTexAlignTools.cpp"
        "${stock_ue3}/UnrealEd/Src/FileHelpers.cpp"
        "${stock_ue3}/UnrealEd/Src/DlgBuildProgress.cpp"
        "${stock_ue3}/UnrealEd/Src/DlgMapCheck.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailWindowLocalization.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailEditorPlayLevel.cpp"
        "${stock_ue3}/UnrealEd/Src/LevelViewportToolBar.cpp"
        "${stock_ue3}/UnrealEd/Src/Viewports.cpp"
        "${stock_ue3}/UnrealEd/Src/EditorLevelDocument.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailEditorMapSave.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailEditorFrameSetup.cpp"
        "${stock_ue3}/UnrealEd/Src/GenericDlgOptions.cpp"
        "${stock_ue3}/UnrealEd/Src/MRUList.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailBrowserManager.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailBrowserDataStore.cpp"
        "${stock_ue3}/UnrealEd/Src/UnUIEditor.cpp"
        "${stock_ue3}/UnrealEd/Src/UnUIKismet.cpp"
        "${stock_ue3}/UnrealEd/Src/UnUIKismetWindow.cpp"
        "${stock_ue3}/UnrealEd/Src/UnUIExporter.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailGenericBrowserTypes.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailGenericBrowserAssetTypes.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailMaterialEditorInstances.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailMaterialEditors.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailTextureBrowserTypes.cpp"
        "${stock_ue3}/UnrealEd/Src/FontPropertiesDlg.cpp"
        "${stock_ue3}/UnrealEd/Src/StaticMeshEditor.cpp"
        "${stock_ue3}/UnrealEd/Src/GeomTools.cpp"
        "${stock_ue3}/UnrealEd/Src/GeomFitUtils.cpp"
        "${stock_ue3}/UnrealEd/Src/PhATMain.cpp"
        "${stock_ue3}/UnrealEd/Src/PhATRender.cpp"
        "${stock_ue3}/UnrealEd/Src/PhATTools.cpp"
        "${stock_ue3}/UnrealEd/Src/PhATDialogs.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdComponents.cpp"
        "${stock_ue3}/UnrealEd/Src/AnimSetViewerPreview.cpp"
        "${stock_ue3}/UnrealEd/Src/FaceFXStudioSkeletalComponent.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailFaceFXStudio.cpp"
        "${stock_ue3}/UnrealEd/Src/AnimTreeEditor.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdAnimSets.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdSkeletalExec.cpp"
        "${stock_ue3}/UnrealEd/Src/AnimTreeEditorPreview.cpp"
        "${stock_ue3}/UnrealEd/Src/AnimAimOffsetEditor.cpp"
        "${stock_ue3}/Engine/Src/PreviewScene.cpp"
        "${stock_ue3}/Editor/Src/UnSkelMeshEdit.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Development/Retail/Src/UnrealEd/Src/AnimSetViewerMain.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Development/Retail/Src/UnrealEd/Src/AnimSetViewerMenus.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Development/Retail/Src/UnrealEd/Src/AnimSetViewerTools.cpp"
        "${stock_ue3}/UnrealEd/Src/Cascade.cpp"
        "${stock_ue3}/UnrealEd/Src/CascadePreview.cpp"
        "${stock_ue3}/UnrealEd/Src/CascadeEmitterEd.cpp"
        "${stock_ue3}/UnrealEd/Src/PostProcessEditor.cpp"
        "${stock_ue3}/UnrealEd/Src/UnLinkedObjEditor.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailSoundCueEditor.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailSoundBrowserTypes.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailSoundWavePreview.cpp"
        "${stock_ue3}/UnrealEd/Src/UnSequenceDraw.cpp"
        "${stock_ue3}/UnrealEd/Src/UnSequenceFrameDraw.cpp"
        "${stock_ue3}/UnrealEd/Src/DockingParent.cpp"
        "${stock_ue3}/UnrealEd/Src/MouseDeltaTracker.cpp"
        "${stock_ue3}/UnrealEd/Src/UnEdDragTools.cpp"
        "${stock_ue3}/UnrealEd/Src/DragTool_Measure.cpp"
        "${stock_ue3}/UnrealEd/Src/DragTool_BoxSelect.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailDockingFrames.cpp"
        "${stock_ue3}/UnrealEd/Src/WxBrowser.cpp"
        "${stock_ue3}/UnrealEd/Src/TrackableWindow.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailThumbnailManager.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailLensFlarePreviewComponent.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailThumbnailRenderers.cpp"
        "${stock_ue3}/UnrealEd/Src/RetailEditorOptions.cpp"
        "${stock_ue3}/UnrealEd/Src/StaticMeshStatsBrowser.cpp"
        "${stock_ue3}/UnrealEd/Src/UILayer.cpp")
    function(ue3_configure_retail_editor_library target)
        target_compile_features(${target} PRIVATE cxx_std_20)
        target_include_directories(${target} PRIVATE
            "${stock_ue3}/UnrealEd/Inc"
            $<TARGET_PROPERTY:UE3RetailRuntime,INCLUDE_DIRECTORIES>)
        target_compile_definitions(${target} PRIVATE
            $<TARGET_PROPERTY:UE3RetailRuntime,COMPILE_DEFINITIONS>)
        target_compile_options(${target} PRIVATE
            $<TARGET_PROPERTY:UE3RetailRuntime,COMPILE_OPTIONS>)
    endfunction()
    ue3_configure_retail_editor_library(RetailUnrealEdDesktop)
    set_property(SOURCE "${stock_ue3}/UnrealEd/Src/RetailEditorExec.cpp"
        APPEND PROPERTY INCLUDE_DIRECTORIES "${stock_ue3}/Editor/Inc")
    target_link_libraries(RetailUnrealEdDesktop
        PUBLIC UE3::WxWidgets
        PRIVATE UE3ConvexDecomposition)
    target_link_libraries(UE3RetailRuntime INTERFACE RetailUnrealEdDesktop)
    add_library(RetailFbxExport STATIC
        Development/External/ufbx-write/ufbx_write.c
        Development/External/ufbx/ufbx.c
        "${stock_ue3}/UnrealEd/Src/UnFbxSource.cpp"
        "${stock_ue3}/UnrealEd/Src/UnFbxStaticGeometry.cpp"
        "${stock_ue3}/UnrealEd/Src/UnFbxStaticMeshImport.cpp"
        "${stock_ue3}/UnrealEd/Src/UnFbxStaticMeshExport.cpp"
        "${stock_ue3}/UnrealEd/Src/UnFbxRetailLevelScene.cpp")
    ue3_configure_retail_editor_library(RetailFbxExport)
    target_include_directories(RetailFbxExport PUBLIC Development/External/ufbx-write
        PRIVATE Development/External/ufbx)
    set_property(SOURCE Development/External/ufbx/ufbx.c APPEND PROPERTY COMPILE_OPTIONS "/Zp8")
    add_library(UE3::RetailFbxExport ALIAS RetailFbxExport)

    get_target_property(retail_wx_runtime_dlls UE3::WxWidgets UE3_RUNTIME_DLLS)
    set_property(TARGET UE3RetailRuntime APPEND PROPERTY UE3_RUNTIME_DLLS ${retail_wx_runtime_dlls})

    add_library(RetailColladaFactory STATIC
        "${stock_ue3}/UnrealEd/Src/UnColladaFactory.cpp"
        "${stock_ue3}/UnrealEd/Src/DlgColladaResource.cpp")
    ue3_configure_retail_editor_library(RetailColladaFactory)
    target_link_libraries(RetailColladaFactory PRIVATE
        RetailColladaStaticMesh RetailColladaSkeletalMesh UE3::WxWidgets)
    target_link_libraries(UE3RetailRuntime INTERFACE RetailColladaFactory)
    add_library(UE3::RetailColladaFactory ALIAS RetailColladaFactory)
    target_link_libraries(UE3RetailRuntime INTERFACE $<TARGET_OBJECTS:RetailCoreCompression>)
    add_library(UE3::RetailRuntime ALIAS UE3RetailRuntime)
    if(UE3_EXPORT_WIN32_RUNTIME_SDK)
        include(Toolchains/Win32RuntimeSDK.cmake)
        ue3_export_win32_runtime_sdk(UE3RetailRuntime RetailCoreCompression
            UE3::DirtySDK UE3::RetailFbxExport)
    endif()
endif()
