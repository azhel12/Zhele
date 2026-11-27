cmake_minimum_required(VERSION 3.16)

set(CMAKE_TOOLCHAIN_FILE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../wch_cmake/cmake/wch_gcc.cmake CACHE FILEPATH "CH32 toolchain")
project(tkey CXX C ASM)

ch32_fetch_cmsis(X0)
find_package(CMSIS COMPONENTS CH32X0 REQUIRED)

add_executable(tkey_x035 main.cpp)
target_compile_features(tkey_x035 PRIVATE cxx_std_23)
target_include_directories(tkey_x035 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../include)
target_link_libraries(tkey_x035 CMSIS::CH32::X035C8 CH32::Nano CH32::NoSys)
ch32_print_size_of_target(tkey_x035)
ch32_generate_hex_file(tkey_x035)
