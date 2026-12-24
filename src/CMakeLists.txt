add_library(iausb STATIC
    cpp/iausb.cpp
)

target_sources(iausb
    PUBLIC FILE_SET iausb_modules TYPE CXX_MODULES
        BASE_DIRS "${CMAKE_CURRENT_LIST_DIR}/modules"
        FILES "${CMAKE_CURRENT_LIST_DIR}/modules/iausb.cppm"
)

# A part that nobody else can import.
target_sources(iausb
    PRIVATE FILE_SET iausb_internal TYPE CXX_MODULES
        BASE_DIRS "${CMAKE_CURRENT_LIST_DIR}/modules"
        FILES "${CMAKE_CURRENT_LIST_DIR}/modules/iausb.usb.cppm"
)

target_link_libraries(iausb PUBLIC libauxid)
target_link_libraries(iausb PRIVATE usb-1.0)

set_target_properties(iausb PROPERTIES CXX_SCAN_FOR_MODULES ON)
