include(FetchContent)

FetchContent_Declare(editor_nvapi
    URL https://codeload.github.com/NVIDIA/nvapi/tar.gz/51e5aae4bc40c3ccd3fb7d4dfd94256e7bfc496e
    URL_HASH SHA256=8231f0c4ddd2473e34d891bc4a627f02cb7d01a43c5e69ed8670c85e00a89cdc
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_Declare(EditorDXMath
    URL https://codeload.github.com/microsoft/DirectXMath/tar.gz/refs/tags/jun2026
    URL_HASH SHA256=cb46002679b16a25fd11d0a2a13f6a7c7bf9c51bf04258fb5485e5b839da8474
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE SOURCE_SUBDIR Inc)
