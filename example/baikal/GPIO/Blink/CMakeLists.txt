cmake_minimum_required(VERSION 3.16)

if(NOT CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE
        ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../baikal_cmake/cmake/baikal_gcc.cmake)
endif()

project(blink CXX C ASM)

baikal_fetch_sdk()
find_package(CMSIS COMPONENTS BE_U1000 REQUIRED)

# BE-U1000 on EVU-BA-2.5 (25 MHz CLKI oscillator)
add_executable(blink_be_u1000 src/main.cpp)
target_compile_features(blink_be_u1000 PRIVATE cxx_std_20)
target_compile_options(blink_be_u1000 PRIVATE -fno-exceptions -fno-rtti)
target_compile_definitions(blink_be_u1000 PRIVATE HSE_VALUE=25000000)
target_include_directories(blink_be_u1000 PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../include)
target_link_libraries(blink_be_u1000 PRIVATE
    CMSIS::BE_U1000
    BAIKAL::Nano
    BAIKAL::NoSys)
baikal_be_u1000_target_link(blink_be_u1000)
baikal_print_size_of_target(blink_be_u1000)
baikal_generate_binary_file(blink_be_u1000)
