include(FetchContent)

FetchContent_Declare(editor_nvapi
    SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/NVAPI/Source")
FetchContent_Declare(EditorDXMath
    SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/DirectXMath/Source" SOURCE_SUBDIR Inc)
