set(editor_ufbx "${CMAKE_CURRENT_LIST_DIR}/../../Development/External/ufbx")
add_library(EditorUfbx STATIC "${editor_ufbx}/ufbx.c")
target_include_directories(EditorUfbx PUBLIC "${editor_ufbx}")

set(editor_ufbx_write "${CMAKE_CURRENT_LIST_DIR}/../../Development/External/ufbx-write")
add_library(EditorFbxWriter STATIC "${editor_ufbx_write}/ufbx_write.c")
target_compile_features(EditorFbxWriter PRIVATE c_std_11)
target_include_directories(EditorFbxWriter PUBLIC "${editor_ufbx_write}")
