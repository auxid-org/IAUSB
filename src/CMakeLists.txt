add_library(iausb STATIC 
    cpp/iausb.cpp
    cpp/context.cpp
    cpp/device.cpp
    cpp/connection.cpp
)

target_sources(iausb
    PUBLIC FILE_SET iausb_modules TYPE CXX_MODULES
        BASE_DIRS "${CMAKE_CURRENT_LIST_DIR}/modules"
        FILES "${CMAKE_CURRENT_LIST_DIR}/modules/iausb.cppm"
)

target_link_libraries(iausb PUBLIC libauxid)
target_link_libraries(iausb PRIVATE usb-1.0)

set_target_properties(iausb PROPERTIES CXX_SCAN_FOR_MODULES ON)
