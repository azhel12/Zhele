cmake_minimum_required(VERSION 3.16)

set (CMAKE_TOOLCHAIN_FILE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../stm32-cmake/cmake/stm32_gcc.cmake)
set (CMAKE_CXX_STANDARD 23)

project(adc_injected CXX C ASM)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../../../../include)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/..")

# F1 build
add_executable(adc_injected_f1 main.cpp)
target_link_libraries(adc_injected_f1 CMSIS::STM32::F103C8 STM32::NoSys STM32::Nano)
target_compile_definitions(adc_injected_f1 PRIVATE HSI_VALUE=8000000 F_CPU=8000000)
target_compile_options(adc_injected_f1 PRIVATE -fno-exceptions $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti> -ffunction-sections -fdata-sections)
stm32_print_size_of_target(adc_injected_f1)

# F4 build
add_executable(adc_injected_f4 main.cpp)
target_link_libraries(adc_injected_f4 CMSIS::STM32::F407VG STM32::NoSys STM32::Nano)
target_compile_definitions(adc_injected_f4 PRIVATE HSI_VALUE=16000000)
target_compile_options(adc_injected_f4 PRIVATE -fno-exceptions $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti> -ffunction-sections -fdata-sections)
stm32_print_size_of_target(adc_injected_f4)

# G4 build
add_executable(adc_injected_g4 main.cpp)
target_link_libraries(adc_injected_g4 CMSIS::STM32::G474CE STM32::NoSys STM32::Nano)
target_compile_definitions(adc_injected_g4 PRIVATE HSI_VALUE=16000000)
target_compile_options(adc_injected_g4 PRIVATE -fno-exceptions $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti> -ffunction-sections -fdata-sections)
stm32_print_size_of_target(adc_injected_g4)

# L4 build
add_executable(adc_injected_l4 main.cpp)
target_link_libraries(adc_injected_l4 CMSIS::STM32::L476RG STM32::NoSys STM32::Nano)
target_compile_definitions(adc_injected_l4 PRIVATE HSI_VALUE=16000000)
target_compile_options(adc_injected_l4 PRIVATE -fno-exceptions $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti> -ffunction-sections -fdata-sections)
stm32_print_size_of_target(adc_injected_l4)