function(ue3_add_win32_import_library target definition)
    set(archive "${CMAKE_CURRENT_BINARY_DIR}/${target}.lib")
    add_custom_command(OUTPUT "${archive}"
        COMMAND "${CMAKE_AR}" /NOLOGO /MACHINE:X86 "/DEF:${definition}" "/OUT:${archive}"
        DEPENDS "${definition}"
        VERBATIM)
    add_custom_target(${target}Archive DEPENDS "${archive}")
    add_library(${target} STATIC IMPORTED)
    set_target_properties(${target} PROPERTIES IMPORTED_LOCATION "${archive}")
    add_dependencies(${target} ${target}Archive)
endfunction()
