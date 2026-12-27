cmake_minimum_required(VERSION 3.16)

# Default to the WCH toolchain — the USB ISR uses "WCH-Interrupt-fast". Override
# with -DCH32_TARGET_TRIPLET=riscv-none-elf to fall back to naked + mret.
set(CH32_TARGET_TRIPLET riscv32-wch-elf CACHE STRING "")
set(CMAKE_TOOLCHAIN_FILE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../wch_cmake/cmake/wch_gcc.cmake)

project(usb_cdc CXX C ASM)

if(CMAKE_C_COMPILER MATCHES "riscv32-wch-elf")
    add_compile_definitions(ZHELE_WCH_TOOLCHAIN)
endif()

ch32_fetch_cmsis(V2 X0)
find_package(CMSIS COMPONENTS CH32V2 CH32X0 REQUIRED)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../../../../include)

# ch32v20x.h self-defines CH32V20x_D6, but Zhele's platform detector runs before
# the device header is pulled in, so name the family on the command line.
add_executable(usb_cdc_v203 main.cpp)
target_compile_features(usb_cdc_v203 PRIVATE cxx_std_23)
target_compile_definitions(usb_cdc_v203 PRIVATE CH32V203 HSE_VALUE=8000000)
target_compile_options(usb_cdc_v203 PRIVATE -fno-exceptions $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti> -ffunction-sections -fdata-sections)
target_link_libraries(usb_cdc_v203 CMSIS::CH32::V203C8 CH32::Nano CH32::NoSys)
ch32_print_size_of_target(usb_cdc_v203)
ch32_generate_hex_file(usb_cdc_v203)

add_executable(usb_cdc_v203_usbfs main.cpp)
target_compile_features(usb_cdc_v203_usbfs PRIVATE cxx_std_23)
target_compile_definitions(usb_cdc_v203_usbfs PRIVATE CH32V203 HSE_VALUE=8000000 ZHELE_CH32_USB_USBFS)
target_compile_options(usb_cdc_v203_usbfs PRIVATE -fno-exceptions $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti> -ffunction-sections -fdata-sections)
target_link_libraries(usb_cdc_v203_usbfs CMSIS::CH32::V203C8 CH32::Nano CH32::NoSys)
ch32_print_size_of_target(usb_cdc_v203_usbfs)
ch32_generate_hex_file(usb_cdc_v203_usbfs)

add_executable(usb_cdc_x035 main.cpp)
target_compile_features(usb_cdc_x035 PRIVATE cxx_std_23)
target_compile_options(usb_cdc_x035 PRIVATE -fno-exceptions $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti> -ffunction-sections -fdata-sections)
target_link_libraries(usb_cdc_x035 CMSIS::CH32::X035C8 CH32::Nano CH32::NoSys)
ch32_print_size_of_target(usb_cdc_x035)
ch32_generate_hex_file(usb_cdc_x035)
