cmake_minimum_required(VERSION 3.16)

# Default to the WCH toolchain — the USB ISR uses "WCH-Interrupt-fast". Override
# with -DCH32_TARGET_TRIPLET=riscv-none-elf to fall back to a machine interrupt handler.
set(CH32_TARGET_TRIPLET riscv32-wch-elf CACHE STRING "")
set(CMAKE_TOOLCHAIN_FILE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../wch_cmake/cmake/wch_gcc.cmake)

project(usb_cdc_hid CXX C ASM)

if(CMAKE_C_COMPILER MATCHES "riscv32-wch-elf")
    add_compile_definitions(ZHELE_WCH_TOOLCHAIN)
endif()

ch32_fetch_cmsis(X0)
find_package(CMSIS COMPONENTS CH32X0 REQUIRED)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../../../../include)

add_executable(usb_cdc_hid_x035 main.cpp)
target_compile_features(usb_cdc_hid_x035 PRIVATE cxx_std_23)
target_compile_options(usb_cdc_hid_x035 PRIVATE -fno-exceptions $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti> -ffunction-sections -fdata-sections)
target_link_libraries(usb_cdc_hid_x035 CMSIS::CH32::X035C8 CH32::Nano CH32::NoSys)
ch32_print_size_of_target(usb_cdc_hid_x035)
ch32_generate_hex_file(usb_cdc_hid_x035)
add_custom_command(TARGET usb_cdc_hid_x035 POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:usb_cdc_hid_x035> ${CMAKE_CURRENT_BINARY_DIR}/usb_cdc_hid_x035.bin
    BYPRODUCTS ${CMAKE_CURRENT_BINARY_DIR}/usb_cdc_hid_x035.bin
    VERBATIM)
