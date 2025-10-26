cmake_minimum_required(VERSION 3.29)
project(EarningsBot)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 20)

file(GLOB MAIN "${CMAKE_SOURCE_DIR}/*.cpp")
file(GLOB SOURCES "${CMAKE_SOURCE_DIR}/src/*.cpp")
file(GLOB HEADERS "${CMAKE_SOURCE_DIR}/include/*.hpp")

set(CMAKE_PREFIX_PATH "C:/Users/brofe/.vcpkg-clion/vcpkg/installed/x64-windows/share" ${CMAKE_PREFIX_PATH})

#copy the shaders
add_custom_target(
	copy_config
	COMMAND ${CMAKE_COMMAND} -E copy_directory
	${CMAKE_SOURCE_DIR}/config $<TARGET_FILE_DIR:EarningsBot>/config
	COMMENT "Copying macro files for EarningsBot" VERBATIM
)


find_package(Protobuf CONFIG REQUIRED)

add_subdirectory(external/rapidyaml)

add_executable(EarningsBot ${MAIN} ${SOURCES} ${HEADERS})

add_dependencies(EarningsBot copy_config)


target_include_directories(
	EarningsBot
	PRIVATE
	"${CMAKE_SOURCE_DIR}/include"
	"C:/Users/brofe/.vcpkg-clion/vcpkg/installed/x64-windows/include"
	"C:/TWS API/source/CppClient/intel/LIBRARY/src"
	"C:/TWS API/source/CppClient/client"
	"${CMAKE_SOURCE_DIR}/external/rapidyaml/src/"
)

target_link_directories(
	EarningsBot
	PRIVATE
	"C:/TWS API/source/CppClient/client/build/Release"
	"C:/TWS API/source/CppClient/intel/LIBRARY"
	${CMAKE_SOURCE_DIR}/external/yaml-cpp/build/Release

)

target_link_libraries(
	EarningsBot
	PUBLIC
	libtwsapi
	protobuf::libprotoc
	protobuf::libprotobuf
	Threads::Threads
	"C:/TWS API/source/CppClient/intel/LIBRARY/libbid.lib"
	ryml::ryml

)

