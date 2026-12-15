# Functional-test build for mayhem/test.sh: the test suites upstream CI runs with ctest (GsAreaTest,
# McServTest, SpuTest, VuTest, Framework's FrameworkTests; CMakeLists.txt BUILD_TESTS) and the
# NamcoSys147NANDTools CLI, sharing one (unsanitized) PlayCore build.
cmake_minimum_required(VERSION 3.18)

set(CMAKE_MODULE_PATH
	${CMAKE_CURRENT_SOURCE_DIR}/../../deps/Dependencies/cmake-modules
	${CMAKE_MODULE_PATH}
)
include(Header)

project(PlayMayhemTests C CXX)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../Source/ ${CMAKE_CURRENT_BINARY_DIR}/Source)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../tools/GsAreaTest ${CMAKE_CURRENT_BINARY_DIR}/GsAreaTest)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../tools/NamcoSys147NANDTools ${CMAKE_CURRENT_BINARY_DIR}/NamcoSys147NANDTools)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../tools/McServTest ${CMAKE_CURRENT_BINARY_DIR}/McServTest)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../tools/SpuTest ${CMAKE_CURRENT_BINARY_DIR}/SpuTest)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../tools/VuTest ${CMAKE_CURRENT_BINARY_DIR}/VuTest)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../deps/Framework/build_cmake/Tests ${CMAKE_CURRENT_BINARY_DIR}/FrameworkTests)
