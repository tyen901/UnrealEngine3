include(FetchContent)

# FCollada FREE 3.05B, Feeling Software, MIT; portable source release maintained by rdb.
FetchContent_Declare(RetailFColladaSource
    URL https://codeload.github.com/rdb/fcollada/tar.gz/343096d926113ad94aebf1a58d3327bcc5ca631c
    URL_HASH SHA256=c8ba8243646376a9aed2edf6b526e89f60bc29cfca3774833cad213aa7377e65
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SOURCE_SUBDIR NoCMake)
FetchContent_MakeAvailable(RetailFColladaSource)

FetchContent_Declare(RetailColladaXml
    URL https://download.gnome.org/sources/libxml2/2.15/libxml2-2.15.4.tar.xz
    URL_HASH SHA256=98087fd181d9070724f3fbc65c7377db03038eb92bd882374daff44940138821
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
set(BUILD_SHARED_LIBS OFF)
set(LIBXML2_WITH_ICONV OFF)
set(LIBXML2_WITH_PROGRAMS OFF)
set(LIBXML2_WITH_TESTS OFF)
FetchContent_MakeAvailable(RetailColladaXml)
if(WIN32)
    # The static XML archive does not need DLL version resources.
    get_target_property(xml_sources LibXml2 SOURCES)
    list(FILTER xml_sources EXCLUDE REGEX "/?libxml2[.]rc$")
    set_property(TARGET LibXml2 PROPERTY SOURCES "${xml_sources}")
endif()

set(fcollada "${retailfcolladasource_SOURCE_DIR}/FCollada")
set(farchive "${retailfcolladasource_SOURCE_DIR}/FColladaPlugins/FArchiveXML")
file(GLOB fcollada_sources
    "${fcollada}/*.cpp" "${fcollada}/FCDocument/*.cpp" "${fcollada}/FMath/*.cpp"
    "${fcollada}/FUtils/*.cpp" "${farchive}/*.cpp")
list(REMOVE_ITEM fcollada_sources "${fcollada}/FUtils/FUTestBed.cpp")

# Keep XML parsing in the pinned libxml2 and disallow reading external entities.
set(xml_document "${fcollada}/FUtils/FUXmlDocument.cpp")
file(READ "${xml_document}" xml_source)
string(REPLACE "xmlParseMemory((const char*) fileData, fileLength)"
    "fileLength <= INT_MAX ? xmlReadMemory((const char*) fileData, (int)fileLength, NULL, NULL, XML_PARSE_NONET | XML_PARSE_NO_XXE) : NULL" xml_source "${xml_source}")
string(REPLACE "xmlParseMemory(data, length)"
    "length <= INT_MAX ? xmlReadMemory(data, (int)length, NULL, NULL, XML_PARSE_NONET | XML_PARSE_NO_XXE) : NULL" xml_source "${xml_source}")
string(REPLACE "\txmlCleanupParser();" "" xml_source "${xml_source}")
set(safe_xml_document "${CMAKE_CURRENT_BINARY_DIR}/FUXmlDocument.cpp")
file(CONFIGURE OUTPUT "${safe_xml_document}" CONTENT "#include <limits.h>\n${xml_source}" @ONLY)
list(REMOVE_ITEM fcollada_sources "${xml_document}")
list(APPEND fcollada_sources "${safe_xml_document}")

set(xml_archive "${farchive}/FArchiveXML.cpp")
file(READ "${xml_archive}" archive_source)
string(REPLACE "#include \"StdAfx.h\"" "#include \"${farchive}/StdAfx.h\"" archive_source "${archive_source}")
string(REPLACE "buf->buffer->use" "xmlOutputBufferGetSize(buf)" archive_source "${archive_source}")
string(REPLACE "buf->buffer->content" "xmlOutputBufferGetContent(buf)" archive_source "${archive_source}")
string(REPLACE "\txmlCleanupParser();" "" archive_source "${archive_source}")
set(safe_xml_archive "${CMAKE_CURRENT_BINARY_DIR}/FArchiveXML.cpp")
file(CONFIGURE OUTPUT "${safe_xml_archive}" CONTENT "${archive_source}" @ONLY)
list(REMOVE_ITEM fcollada_sources "${xml_archive}")
list(APPEND fcollada_sources "${safe_xml_archive}")

# Validate component arrays before the 2007 XML reader indexes them.
set(skin_archive "${farchive}/FAXControllerImport.cpp")
file(READ "${skin_archive}" skin_source)
string(REPLACE "#include \"StdAfx.h\"" "#include \"${farchive}/StdAfx.h\"" skin_source "${skin_source}")
string(REPLACE
    "FUError::Error(FUError::ERROR_LEVEL, FUError::ERROR_MISSING_ELEMENT, skinNode->line);"
    "FUError::Error(FUError::ERROR_LEVEL, FUError::ERROR_MISSING_ELEMENT, skinNode->line); return false;"
    skin_source "${skin_source}")
string(REPLACE "UInt32List combinerVertexCounts; combinerVertexCounts.reserve(combinerValueCount);"
    "UInt32List combinerVertexCounts;" skin_source "${skin_source}")
string(REPLACE "Int32List combinerVertexIndices; combinerVertexIndices.reserve(combinerValueCount * 5);"
    "Int32List combinerVertexIndices;" skin_source "${skin_source}")
foreach(skin_error IN ITEMS ERROR_VCOUNT_MISSING ERROR_V_ELEMENT_MISSING ERROR_JC_BPMC_NOT_EQUAL ERROR_INVALID_VCOUNT)
    string(REGEX REPLACE "(FUError::Error\\(FUError::ERROR_LEVEL, FUError::${skin_error}, [^;]+\\);)"
        "\\1 return false;" skin_source "${skin_source}")
endforeach()
string(REPLACE "FUError::ERROR_V_ELEMENT_MISSING, vNode->line"
    "FUError::ERROR_V_ELEMENT_MISSING, firstCombinerValueNode->line" skin_source "${skin_source}")
string(REPLACE "// Setup the joint-weight-vertex matches" [=[
if (jointIdx < 0 || jointIdx > 1 || weightIdx < 0 || weightIdx > 1 || jointIdx == weightIdx) return false;
	size_t inputPairs = combinerVertexIndexCount / 2;
	if (combinerVertexIndexCount % 2 != 0) return false;
	for (size_t j = 0; j < combinerVertexCounts.size(); ++j)
	{
		if (combinerVertexCounts[j] > inputPairs) return false;
		inputPairs -= combinerVertexCounts[j];
	}
	if (inputPairs != 0) return false;
	// Setup the joint-weight-vertex matches
]=] skin_source "${skin_source}")
string(REPLACE "i < localValueCount && offset < combinerVertexIndexCount - 1"
    "i < localValueCount" skin_source "${skin_source}")
string(REPLACE "pair->jointIndex = -1;" "return false;" skin_source "${skin_source}")
string(REPLACE "weightIndex = 0;" "return false;" skin_source "${skin_source}")
string(REPLACE "pair->weight = weights[weightIndex];"
    "pair->weight = weights[weightIndex]; if (!std::isfinite(pair->weight) || pair->weight < 0.0f) return false;"
    skin_source "${skin_source}")
set(safe_skin_archive "${CMAKE_CURRENT_BINARY_DIR}/FAXControllerImport.cpp")
file(CONFIGURE OUTPUT "${safe_skin_archive}" CONTENT "#include <cmath>\n${skin_source}" @ONLY)
list(REMOVE_ITEM fcollada_sources "${skin_archive}")
list(APPEND fcollada_sources "${safe_skin_archive}")

# The static runtime already registers FArchiveXML; don't load add-ins from disk.
set(plugin_manager "${fcollada}/FColladaPlugin.cpp")
file(READ "${plugin_manager}" plugin_source)
string(FIND "${plugin_source}" "FColladaPluginManager::FColladaPluginManager()" loader_begin)
string(FIND "${plugin_source}" "FColladaPluginManager::~FColladaPluginManager()" loader_end)
if(loader_begin LESS 0 OR loader_end LESS loader_begin)
    message(FATAL_ERROR "Unexpected FCollada plugin manager source")
endif()
string(SUBSTRING "${plugin_source}" 0 ${loader_begin} plugin_before)
string(SUBSTRING "${plugin_source}" ${loader_end} -1 plugin_after)
set(builtin_plugin_manager "${CMAKE_CURRENT_BINARY_DIR}/FColladaPlugin.cpp")
file(CONFIGURE OUTPUT "${builtin_plugin_manager}" CONTENT
    "${plugin_before}FColladaPluginManager::FColladaPluginManager() : loader(NULL) {}\n\n${plugin_after}" @ONLY)
list(REMOVE_ITEM fcollada_sources "${plugin_manager}")
list(APPEND fcollada_sources "${builtin_plugin_manager}")

# The upstream MSVC-era TrickLinker functions rely on the optimizer emitting
# implicit template bodies. Name the instantiations in their defining TUs instead.
function(retail_fcollada_templates source declarations)
    cmake_path(ABSOLUTE_PATH source BASE_DIRECTORY "${fcollada}" NORMALIZE OUTPUT_VARIABLE vendor_source)
    get_filename_component(name "${source}" NAME)
    set(wrapper "${CMAKE_CURRENT_BINARY_DIR}/Templates_${name}")
    file(CONFIGURE OUTPUT "${wrapper}" CONTENT
        "#include \"${vendor_source}\"\n${declarations}\n" @ONLY)
    list(REMOVE_ITEM fcollada_sources "${vendor_source}")
    list(APPEND fcollada_sources "${wrapper}")
    set(fcollada_sources "${fcollada_sources}" PARENT_SCOPE)
endfunction()

retail_fcollada_templates(FCDocument/FCDLibrary.cpp [=[
template class FCDLibrary<FCDAnimation>;
template class FCDLibrary<FCDAnimationClip>;
template class FCDLibrary<FCDCamera>;
template class FCDLibrary<FCDController>;
template class FCDLibrary<FCDEffect>;
template class FCDLibrary<FCDEmitter>;
template class FCDLibrary<FCDForceField>;
template class FCDLibrary<FCDGeometry>;
template class FCDLibrary<FCDImage>;
template class FCDLibrary<FCDLight>;
template class FCDLibrary<FCDMaterial>;
template class FCDLibrary<FCDPhysicsMaterial>;
template class FCDLibrary<FCDPhysicsModel>;
template class FCDLibrary<FCDPhysicsScene>;
template class FCDLibrary<FCDSceneNode>;
]=])
retail_fcollada_templates(FCDocument/FCDSceneNodeIterator.cpp [=[
template class FCDSceneNodeIteratorT<FCDSceneNode>;
template class FCDSceneNodeIteratorT<const FCDSceneNode>;
]=])
retail_fcollada_templates(FUtils/FUStringBuilder.cpp [=[
template class FUStringBuilderT<char>;
template class FUStringBuilderT<fchar>;
]=])
retail_fcollada_templates(FUtils/FUStringConversion.cpp [=[
template FMVector2 FUStringConversion::ToVector2<char>(const char**);
template FMVector3 FUStringConversion::ToVector3<char>(const char**);
template FMVector4 FUStringConversion::ToVector4<char>(const char**);
template bool FUStringConversion::ToBoolean<char>(const char*);
template bool FUStringConversion::ToBoolean<fchar>(const fchar*);
template uint32 FUStringConversion::HexToUInt32<char>(const char**, uint32);
template uint32 FUStringConversion::HexToUInt32<fchar>(const fchar**, uint32);
template void FUStringConversion::ToString<char>(FUStringBuilderT<char>&, const FMVector2&);
template void FUStringConversion::ToString<char>(FUStringBuilderT<char>&, const FMVector3&);
template void FUStringConversion::ToString<char>(FUStringBuilderT<char>&, const FMVector4&);
template void FUStringConversion::ToString<char>(FUStringBuilderT<char>&, const FloatList&);
template void FUStringConversion::ToString<char>(FUStringBuilderT<char>&, const uint32*, size_t);
template void FUStringConversion::ToDateTime<char>(const char*, FUDateTime&);
template void FUStringConversion::ToBooleanList<char>(const char*, BooleanList&);
template void FUStringConversion::ToFloatList<char>(const char*, FloatList&);
template void FUStringConversion::ToInt32List<char>(const char*, Int32List&);
template void FUStringConversion::ToUInt32List<char>(const char*, UInt32List&);
template void FUStringConversion::ToInterleavedFloatList<char>(const char*, fm::pvector<FloatList>&);
template void FUStringConversion::ToInterleavedUInt32List<char>(const char*, fm::pvector<UInt32List>&);
template void FUStringConversion::ToMatrixList<char>(const char*, FMMatrix44List&);
template void FUStringConversion::ToVector3List<char>(const char*, FMVector3List&);
]=])

retail_fcollada_templates(FUtils/FUUniqueStringMap.cpp [=[
template class FUUniqueStringMapT<char>;
template class FUUniqueStringMapT<fchar>;
]=])
retail_fcollada_templates(../FColladaPlugins/FArchiveXML/FAXPhysicsExport.cpp [=[
template xmlNode* FArchiveXML::AddPhysicsParameter<FMVector3, 0>(xmlNode*, const char*, FCDParameterAnimatableT<FMVector3, 0>&);
]=])

add_library(RetailFCollada STATIC ${fcollada_sources})
target_include_directories(RetailFCollada PUBLIC "${fcollada}" PRIVATE "${fcollada}/FUtils" "${farchive}")
target_compile_definitions(RetailFCollada PUBLIC UNICODE _UNICODE
    $<$<PLATFORM_ID:Windows>:WIN32> $<$<PLATFORM_ID:Linux>:LINUX>)
target_compile_definitions(RetailFCollada PRIVATE RETAIL NOMINMAX)
target_link_libraries(RetailFCollada PUBLIC LibXml2::LibXml2 PRIVATE ${CMAKE_DL_LIBS})
set_target_properties(RetailFCollada PROPERTIES CXX_STANDARD 14 CXX_STANDARD_REQUIRED TRUE)

set(collada_editor "${CMAKE_CURRENT_SOURCE_DIR}/../../../Development/Src/UnrealEd")
add_library(RetailColladaGeometry STATIC
    "${collada_editor}/Src/UnColladaMeshDocument.cpp"
    "${collada_editor}/Src/UnColladaStaticGeometry.cpp"
    "${collada_editor}/Src/UnColladaSmoothing.cpp"
    "${collada_editor}/Src/UnColladaSkeletalGeometry.cpp")
target_include_directories(RetailColladaGeometry PUBLIC "${collada_editor}/Inc")
target_compile_features(RetailColladaGeometry PRIVATE cxx_std_17)
target_compile_definitions(RetailColladaGeometry PRIVATE NOMINMAX)
target_link_libraries(RetailColladaGeometry PRIVATE RetailFCollada)
