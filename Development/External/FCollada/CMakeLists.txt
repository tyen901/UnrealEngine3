add_subdirectory(../libxml2 UE3LibXml2)

set(fcollada_source "${CMAKE_CURRENT_LIST_DIR}/Source")
if(NOT EXISTS "${fcollada_source}/FCollada/FCollada.h")
    message(FATAL_ERROR "Run git submodule update --init --recursive to prepare FCollada.")
endif()
set(fcollada "${fcollada_source}/FCollada")
set(farchive "${fcollada_source}/FColladaPlugins/FArchiveXML")
file(GLOB fcollada_sources
    "${fcollada}/*.cpp" "${fcollada}/FCDocument/*.cpp" "${fcollada}/FMath/*.cpp"
    "${fcollada}/FUtils/*.cpp" "${farchive}/*.cpp")
list(REMOVE_ITEM fcollada_sources "${fcollada}/FUtils/FUTestBed.cpp")

add_library(UE3FCollada STATIC ${fcollada_sources})
target_include_directories(UE3FCollada PUBLIC "${fcollada}" PRIVATE "${fcollada}/FUtils" "${farchive}")
target_compile_definitions(UE3FCollada PUBLIC UNICODE _UNICODE
    $<$<PLATFORM_ID:Windows>:WIN32> $<$<PLATFORM_ID:Linux>:LINUX>)
target_compile_definitions(UE3FCollada PRIVATE RETAIL NOMINMAX)
target_link_libraries(UE3FCollada PUBLIC LibXml2::LibXml2 PRIVATE ${CMAKE_DL_LIBS})
set_target_properties(UE3FCollada PROPERTIES CXX_STANDARD 14 CXX_STANDARD_REQUIRED TRUE)

add_library(UE3::FCollada ALIAS UE3FCollada)
