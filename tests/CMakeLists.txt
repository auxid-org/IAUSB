add_executable(TestSuite
    cpp/main.cpp
    cpp/iausb_test.cpp
)
target_link_libraries(TestSuite PRIVATE libauxid libauxid-test iausb)
set_target_properties(TestSuite PROPERTIES CXX_SCAN_FOR_MODULES ON)

add_test(NAME TestSuite COMMAND TestSuite)

# Transfers need a device, which usbip/run.sh plays. So these are built here and run by hand.
add_executable(Transfers "usbip/transfers.cpp")
set_target_properties(Transfers PROPERTIES CXX_SCAN_FOR_MODULES ON)
target_link_libraries(Transfers PRIVATE iausb)

# The C API and its wrapper against the shared library. tests/consumer does it with other compilers.
if(TARGET iausb_shared)
    add_executable(CApi "c/c_api.c")
    set_target_properties(CApi PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    add_executable(CppWrapper "c/wrapper.cpp")
    foreach(program IN ITEMS CApi CppWrapper)
        target_link_libraries(${program} PRIVATE iausb_shared)
        target_compile_options(${program} PRIVATE -Wall -Wextra -pedantic -Werror)
        if(WIN32)
            add_custom_command(TARGET ${program} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:${program}> $<TARGET_FILE_DIR:${program}>
                COMMAND_EXPAND_LISTS)
        endif()
        add_test(NAME ${program} COMMAND ${program})
    endforeach()
    add_executable(TransfersWrapper "c/transfers.cpp")
    target_link_libraries(TransfersWrapper PRIVATE iausb_shared)
    if(CMAKE_NM AND NOT WIN32)
        add_test(NAME CApiExports COMMAND ${CMAKE_COMMAND}
            "-DNM=${CMAKE_NM}" "-DLIBRARY=$<TARGET_FILE:iausb_shared>" "-DDYNAMIC=$<$<PLATFORM_ID:Linux>:-D>"
            "-DHEADER=${iausb_ROOT}/include/iausb/iausb.h" -P "${CMAKE_CURRENT_LIST_DIR}/c/exports.cmake")
    endif()
endif()
