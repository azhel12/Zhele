cmake_minimum_required(VERSION 3.16)

set (CMAKE_TOOLCHAIN_FILE ${CMAKE_CURRENT_SOURCE_DIR}/../../../stm32-cmake/cmake/stm32_gcc.cmake)
set (CMAKE_CXX_STANDARD 23)

project(tsc CXX C ASM)

# Populate CMSIS using stm32-cmake project (Commented for use in github actions, uncomment if you want to build example alone)
#stm32_fetch_cmsis(F0 L4)
#find_package(CMSIS COMPONENTS STM32F0 STM32L476RG REQUIRED)

# Add zhele as include directory
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../../../include)

# F0 build (STM32F072B-DISCO)
add_executable(tsc_f0 main.cpp)
target_link_libraries(tsc_f0 CMSIS::STM32::F072RB STM32::NoSys STM32::Nano)
target_compile_definitions(tsc_f0 PRIVATE F_CPU=8000000) # Need for delay
target_compile_options(tsc_f0 PRIVATE -fno-exceptions $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti> -ffunction-sections -fdata-sections)
stm32_print_size_of_target(tsc_f0)

# L4 build (Nucleo-L476RG)
add_executable(tsc_l4 main.cpp)
target_link_libraries(tsc_l4 CMSIS::STM32::L476RG STM32::NoSys STM32::Nano)
target_compile_definitions(tsc_l4 PRIVATE F_CPU=4000000) # Need for delay
target_compile_options(tsc_l4 PRIVATE -fno-exceptions $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti> -ffunction-sections -fdata-sections)
stm32_print_size_of_target(tsc_l4)
