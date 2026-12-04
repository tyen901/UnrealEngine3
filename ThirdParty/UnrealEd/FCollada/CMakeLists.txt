add_subdirectory("../../Packages/FCollada" UE3FCollada)

set(collada_editor "${CMAKE_CURRENT_SOURCE_DIR}/../../../Development/Src/UnrealEd")
add_library(RetailColladaGeometry STATIC
    "${collada_editor}/Src/UnColladaMeshDocument.cpp"
    "${collada_editor}/Src/UnColladaStaticGeometry.cpp"
    "${collada_editor}/Src/UnColladaSmoothing.cpp"
    "${collada_editor}/Src/UnColladaSkeletalGeometry.cpp")
target_include_directories(RetailColladaGeometry PUBLIC "${collada_editor}/Inc")
target_compile_features(RetailColladaGeometry PRIVATE cxx_std_17)
target_compile_definitions(RetailColladaGeometry PRIVATE NOMINMAX)
target_link_libraries(RetailColladaGeometry PRIVATE UE3::FCollada)
