enable_language(CXX)
add_executable(touch_scan_test src/touch_scan_test.cpp)
target_link_libraries(touch_scan_test PRIVATE zhele::zhele)
add_test(NAME touch_scan COMMAND touch_scan_test)
