cmake_minimum_required(VERSION 3.28)

project(iausb)
enable_testing()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    # Ensure POSIX/GNU libc symbols (e.g. strdup/strndup/fmemopen/reallocarray)
    # are declared for C dependencies built via FetchContent (libconfuse, etc.).
    add_compile_definitions(_DEFAULT_SOURCE _GNU_SOURCE)
endif()

if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    set(iausb_IS_TOP_LEVEL ON)
else()
    set(iausb_IS_TOP_LEVEL OFF)
endif()

set(iausb_ROOT "${CMAKE_CURRENT_LIST_DIR}" CACHE INTERNAL "")

if(TARGET libauxid)
    message(STATUS "iausb: Using external LibAuxid provided by parent project")
else()
    message(STATUS "iausb: Building standalone, using local LibAuxid submodule")
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/libauxid/CMakeLists.txt")
        message(FATAL_ERROR "LibAuxid submodule missing! Run: git submodule update --init --recursive")
    endif()
    add_subdirectory(libauxid)
endif()

auxid_setup_project()

option(iausb_BUILD_TESTS "Build unit tests" ${iausb_IS_TOP_LEVEL})

option(iausb_BUILD_SHARED_C "Build the C API as a shared library, for programs of any compiler" ${iausb_IS_TOP_LEVEL})

include(cmake/find_deps.cmake)

add_subdirectory(src)

if(iausb_BUILD_TESTS)
    add_subdirectory(tests)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/sandbox")
    add_subdirectory(sandbox)
endif()

include(cmake/docs.cmake)
