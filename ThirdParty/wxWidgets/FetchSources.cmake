find_package(Git REQUIRED)
set(revision 237940e362d7efe42b93bc98325e5f34fac8562d)
file(MAKE_DIRECTORY "${UE3_EDITOR_OPEN_SOURCE}")
function(source_git)
    execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${UE3_EDITOR_OPEN_SOURCE}" ${ARGV}
        COMMAND_ERROR_IS_FATAL ANY)
endfunction()
if(NOT EXISTS "${UE3_EDITOR_OPEN_SOURCE}/.git")
    source_git(init --quiet)
    source_git(remote add origin https://github.com/YoungFine0825/UDK-Ultimate.git)
endif()
execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${UE3_EDITOR_OPEN_SOURCE}" rev-parse --verify HEAD
    OUTPUT_VARIABLE head OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(NOT head STREQUAL revision)
    source_git(config remote.origin.promisor true)
    source_git(config remote.origin.partialclonefilter blob:none)
    source_git(fetch --quiet --no-tags --depth=1 --filter=blob:none origin "${revision}")
endif()
set(wx /Development/External/wxWidgets)
source_git(sparse-checkout set --no-cone "${wx}/src/" "${wx}/include/" "${wx}/build/msw/"
    "${wx}/art/" "${wx}/docs/licence.txt" "/Development/External/ConvexDecomposition/ConvexDecomposition/"
    "/Development/External/ConvexDecomposition/readme.txt" "/Development/External/kiss_fft129/"
    "!*.lib" "!*.dll" "!*.exe" "!*.obj" "!*.pdb")
if(NOT head STREQUAL revision)
    source_git(checkout --quiet --detach "${revision}")
endif()
set(patch "${CMAKE_CURRENT_LIST_DIR}/ue3-win32.patch")
execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${UE3_EDITOR_OPEN_SOURCE}" apply --reverse --check "${patch}"
    RESULT_VARIABLE needs_patch ERROR_QUIET)
if(needs_patch)
    source_git(apply --whitespace=nowarn "${patch}")
endif()
