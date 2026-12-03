cmake_minimum_required(VERSION 3.25)

# Only data from the same UE3 revision as the in-place engine is staged.
set(seed 601d6a1f50a0a4a67e3ee0c352333783408d1ba7)
set(repository https://github.com/tyen901/UnrealEngine3.git)
set(cache "${OUTPUT_ROOT}/_deps/unrealed-stock-data")
set(data_dirs Engine/Content Engine/EditorResources Engine/Localization Engine/Splash)

function(stock_git)
    execute_process(COMMAND "${GIT}" -C "${cache}" ${ARGV}
        COMMAND_ERROR_IS_FATAL ANY)
endfunction()

file(MAKE_DIRECTORY "${cache}")
if(NOT EXISTS "${cache}/.git")
    stock_git(init --quiet)
endif()
execute_process(COMMAND "${GIT}" -C "${cache}" rev-parse --verify HEAD
    OUTPUT_VARIABLE head OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(NOT head STREQUAL seed)
    stock_git(config remote.origin.url "${repository}")
    stock_git(config remote.origin.promisor true)
    stock_git(config remote.origin.partialclonefilter blob:none)
    stock_git(fetch --quiet --no-tags --depth=1 --filter=blob:none origin "${seed}")
    stock_git(sparse-checkout set --no-cone
        "/Engine/Content/" "/Engine/EditorResources/" "/Engine/Localization/" "/Engine/Splash/")
    stock_git(checkout --quiet --detach "${seed}")
endif()

foreach(dir IN LISTS data_dirs)
    file(COPY "${cache}/${dir}" DESTINATION "${OUTPUT_ROOT}/Engine")
endforeach()
file(COPY "${ENGINE_ROOT}/Engine/Config" "${ENGINE_ROOT}/Engine/Shaders"
    DESTINATION "${OUTPUT_ROOT}/Engine")

# The editor resolves these paths relative to Binaries/Win32. An absent project
# Content directory selects seek-free loading, even when EDITOR was supplied.
set(project "${OUTPUT_ROOT}/UnrealEdGame")
file(MAKE_DIRECTORY "${project}/Content" "${project}/Config" "${project}/Script")
file(GLOB bases "${ENGINE_ROOT}/Engine/Config/Base*.ini")
foreach(base IN LISTS bases)
    get_filename_component(name "${base}" NAME)
    string(REGEX REPLACE "^Base" "Default" leaf "${name}")
    set(config "[Configuration]\nBasedOn=..\\Engine\\Config\\${name}\n")
    if(leaf STREQUAL "DefaultEngine.ini")
        string(APPEND config "\n[URL]\nMapExt=umap\nEXEName=UnrealEd.exe\n")
    endif()
    file(CONFIGURE OUTPUT "${project}/Config/${leaf}" CONTENT "${config}" @ONLY)
endforeach()

# UMakeCommandlet reads .uc classes and package-scoped .uci macros here.
file(GLOB class_dirs "${ENGINE_ROOT}/Development/Src/*/Classes")
foreach(classes IN LISTS class_dirs)
    get_filename_component(package_dir "${classes}" DIRECTORY)
    get_filename_component(package "${package_dir}" NAME)
    set(dest "${OUTPUT_ROOT}/Development/Src/${package}")
    file(COPY "${classes}" DESTINATION "${dest}" FILES_MATCHING PATTERN "*.uc" PATTERN "*.uci")
    file(GLOB includes "${package_dir}/*.uci")
    if(includes)
        file(COPY ${includes} DESTINATION "${dest}")
    endif()
endforeach()
