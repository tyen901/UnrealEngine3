include_guard(GLOBAL)

# Keep the matching FC7 Win32 redistributables together; the base SDK also
# contains newer 2.8.0.10 builds of three DLLs.
function(ue3_physx_runtime_files out)
    if(NOT DEFINED UE3_DEPENDENCIES_DIR)
        set(UE3_DEPENDENCIES_DIR "${CMAKE_SOURCE_DIR}/out/dependencies")
    endif()
    set(bin "${UE3_DEPENDENCIES_DIR}/PhysX-2.8.0-FC7/bin")
    set(base "https://flatspace.deltasync.io/dev/mirrors%20edge/Binaries")
    set(files)
    foreach(pin IN ITEMS
            "PhysXLocal/PhysXLoader.dll;2f8bc8adaabe6deec84cf374b96bbb47823de3d9a870bd8ffa41e4a939023e27"
            "PhysXExtensions.dll;b5725e7ccd4d1406eb74e7701a64dc5d6a6d68c4e518594cdc55f59c6a1bda2b"
            "PhysXCore.dll;d10126c3cfc9232f34ce94e708dee6462ce493685100e6bbd900c02c2993bae9"
            "PhysXDevice.dll;7daa1ccbbaa71150bdb1e367bf0496de63862ee6f46eb7b2947b788e03d143b9"
            "NxCooking.dll;af773528d56b87f10f9e5f00c167cb211650d233d690cd8e8fcd9e68532c234c"
            "NxCharacter.dll;f3f6e3b925cf2cafd42c11483b0e8a8dd87e5be206025d2fd1380b3c35bb39cb")
        list(GET pin 0 remote)
        list(GET pin 1 sha256)
        cmake_path(GET remote FILENAME name)
        set(path "${bin}/${name}")
        if(ARGN STREQUAL "DOWNLOAD")
            ue3_download_pinned("${base}/${remote}" "${path}" "${sha256}")
        elseif(NOT EXISTS "${path}" OR IS_DIRECTORY "${path}")
            message(FATAL_ERROR "Missing Win32 PhysX FC7 runtime: ${path}. Run dependency setup before configuring.")
        endif()
        list(APPEND files "${path}")
    endforeach()
    set(${out} "${files}" PARENT_SCOPE)
endfunction()
