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

# The C API as a shared library, with everything but libusb inside. Programs of any C or C++ compiler can use it.
if(iausb_BUILD_SHARED_C AND NOT EMSCRIPTEN)
    file(STRINGS "${iausb_ROOT}/include/iausb/iausb.h" iausb_VERSION_LINES
        REGEX "#define IAUSB_VERSION_(MAJOR|MINOR|PATCH) [0-9]+")
    string(REGEX MATCHALL "[0-9]+" iausb_VERSION "${iausb_VERSION_LINES}")
    list(JOIN iausb_VERSION "." iausb_VERSION)

    auxid_add_c_library(iausb_shared
        NAME iausb
        PREFIX iausb_
        VERSION ${iausb_VERSION}
        SOURCES cpp/iausb_c.cpp
        INCLUDE_DIR "${iausb_ROOT}/include"
        HEADERS iausb/iausb.h iausb/iausb.hpp
        LINK iausb libauxid
    )

    # libusb is LGPL, so it stays a library of its own, next to this one.
    get_target_property(iausb_LIBUSB_TYPE usb-1.0 TYPE)
    if(iausb_LIBUSB_TYPE STREQUAL "SHARED_LIBRARY")
        if(APPLE)
            set_target_properties(iausb_shared PROPERTIES INSTALL_RPATH "@loader_path")
        elseif(NOT WIN32)
            set_target_properties(iausb_shared PROPERTIES INSTALL_RPATH "$ORIGIN")
        endif()
        include(GNUInstallDirs)
        install(FILES $<TARGET_FILE:usb-1.0> DESTINATION
            $<IF:$<PLATFORM_ID:Windows>,${CMAKE_INSTALL_BINDIR},${CMAKE_INSTALL_LIBDIR}> COMPONENT iausb)
    endif()
endif()
