include(FetchContent)

FetchContent_Declare(
  LibUSB1
  GIT_REPOSITORY https://github.com/libusb/libusb-cmake
  GIT_TAG v1.0.30-0
  SYSTEM
)

# libusb is LGPL, so it is linked as a shared library unless the parent project says otherwise.
set(LIBUSB_BUILD_SHARED_LIBS ON CACHE BOOL "Build Shared Libraries for libusb")

FetchContent_MakeAvailable(LibUSB1)

if(WIN32 AND CMAKE_C_COMPILER_ID MATCHES "Clang" AND TARGET usb-1.0)
  target_compile_options(usb-1.0 PRIVATE
    -Wno-unused-value
    -Wno-pragma-pack
    -Wno-deprecated-declarations
  )
endif()
