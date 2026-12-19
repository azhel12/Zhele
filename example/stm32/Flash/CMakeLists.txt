cmake_minimum_required(VERSION 3.16)

set (CMAKE_TOOLCHAIN_FILE ${CMAKE_CURRENT_SOURCE_DIR}/../../../stm32-cmake/cmake/stm32_gcc.cmake)
set (CMAKE_CXX_STANDARD 23)

project(exti CXX C ASM)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    stm32_fetch_cmsis(F0 G0 G4 L4)
    find_package(CMSIS COMPONENTS STM32F072RB STM32G030F6 STM32G474CE STM32L476RG REQUIRED)
endif()

# Add zhele as include directory
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../../../include)

# F0 build
add_executable(flash_f0 main.cpp)
target_link_libraries(flash_f0 CMSIS::STM32::F072RB STM32::NoSys STM32::Nano)
target_compile_options(flash_f0 PRIVATE -fno-exceptions $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti> -ffunction-sections -fdata-sections)
stm32_print_size_of_target(flash_f0)

# F1 build (erase/program not supported yet)
#add_executable(flash_f1 main.cpp)
#target_link_libraries(flash_f1 CMSIS::STM32::F103C8 STM32::NoSys STM32::Nano)
#target_compile_options(flash_f1 PRIVATE -fno-exceptions $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti> -ffunction-sections -fdata-sections)
#stm32_print_size_of_target(flash_f1)

# F4 build (erase/program not supported yet)
#add_executable(flash_f4 main.cpp)
#target_link_libraries(flash_f4 CMSIS::STM32::F401CC STM32::NoSys STM32::Nano)
#target_compile_options(flash_f4 PRIVATE -fno-exceptions $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti> -ffunction-sections -fdata-sections)
#stm32_print_size_of_target(flash_f4)

# G0 build
add_executable(flash_g0 main.cpp)
target_link_libraries(flash_g0 CMSIS::STM32::G030F6 STM32::NoSys STM32::Nano)
target_compile_options(flash_g0 PRIVATE -fno-exceptions $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti> -ffunction-sections -fdata-sections)
stm32_print_size_of_target(flash_g0)

# G4 build (STM32G474CE, WeAct board: HSE 8 MHz, LED on PC6; HSI16 @ 16 MHz after reset)
add_executable(flash_g474 main.cpp)
target_link_libraries(flash_g474 CMSIS::STM32::G474CE STM32::NoSys STM32::Nano)
target_compile_definitions(flash_g474 PRIVATE HSE_VALUE=8000000 F_CPU=16000000)
target_compile_options(flash_g474 PRIVATE -fno-exceptions $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti> -ffunction-sections -fdata-sections)
stm32_print_size_of_target(flash_g474)

# L4 build (Nucleo-L476RG)
add_executable(flash_l4 main.cpp)
target_link_libraries(flash_l4 CMSIS::STM32::L476RG STM32::NoSys STM32::Nano)
target_compile_options(flash_l4 PRIVATE -fno-exceptions $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti> -ffunction-sections -fdata-sections)
stm32_print_size_of_target(flash_l4)
