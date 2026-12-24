add_executable(TestSuite
    cpp/main.cpp
    cpp/iausb_test.cpp
)
target_link_libraries(TestSuite PRIVATE libauxid libauxid-test iausb)
set_target_properties(TestSuite PROPERTIES CXX_SCAN_FOR_MODULES ON)

add_test(NAME TestSuite COMMAND TestSuite)
