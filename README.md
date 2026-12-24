<div align="center">
  <img src="logo.png" alt="IAUSB Logo" width="190" style="padding-bottom: 8px;"/>
  <br/>

  <img src="https://img.shields.io/badge/license-Apache_2.0-darkblue.svg" alt="License"/>
  <img src="https://img.shields.io/badge/standard-C%2B%2B20-darkred.svg" alt="C++ Standard"/>
  <img src="https://img.shields.io/badge/compiler-Clang-darkgreen.svg" alt="Compiler"/>
  <img src="https://img.shields.io/badge/platforms-Linux | Windows-darkslateblue.svg" alt="Platforms"/>

  <p style="padding-top: 0.2rem;">
    <b>IAUSB: USB Library for C++</b>
  </p>
</div>

IAUSB is a C++20 wrapper around [libusb](https://libusb.info). You get device discovery, bulk reads and writes, and handles that close themselves, all from `import iausb;`. Calls that can fail return an [Auxid](https://github.com/auxid-org/libauxid) `Result<T>`.

It passes as Strict with the [Auxid validator](https://github.com/auxid-org/auxid-cli), without warnings. Every call to libusb is in [iausb.usb.cppm](src/modules/iausb.usb.cppm), in small functions that are marked as trusted and say why they are right.

## Quick start

In a project made with `auxid new`, `auxid add package iausb` is all it takes. Otherwise:

You need CMake 3.28 or newer, Ninja, and Clang 20 or newer. Other compilers are not supported. On Linux, install `libudev-dev` too.

```cmake
cmake_minimum_required(VERSION 3.28)
project(my_app CXX)

include(FetchContent)

FetchContent_Declare(
  IAUSB
  GIT_REPOSITORY https://github.com/auxid-org/IAUSB.git
  GIT_TAG        main  # pin a commit
)
FetchContent_MakeAvailable(IAUSB)

auxid_setup_project()

add_executable(my_app main.cpp)
set_target_properties(my_app PROPERTIES CXX_SCAN_FOR_MODULES ON)
target_link_libraries(my_app PRIVATE iausb)
```

`main.cpp`, which finds an Altera USB-Blaster and writes one byte to it:

```cpp
#include <auxid/macros.hpp>

#include <utility>

import iausb;

using namespace au;

auto poke_blaster() -> Result<void>
{
  AU_TRY_VAR(context, iausb::create_context());
  AU_TRY_VAR(blaster, iausb::find_device(context, "Altera", "USB-Blaster"));
  AU_TRY_VAR(connection, iausb::open_device(blaster, 0));

  static const u8 data[] = {1 << 5};
  AU_TRY_DISCARD(iausb::write(connection, 0x02, Span<const u8>(data)));
  return {};
}

auto main() -> int
{
  auxid::MainThreadGuard guard;

  auto result = poke_blaster();
  if (result.is_err())
  {
    auxid::get_thread_logger().error("{}", result.unwrap_err().describe());
    return 1;
  }
  return 0;
}
```

`find_device` looks for these texts in the manufacturer and product names, and an empty text matches anything. They are compared as they are, and are not regular expressions. `find_device(context, 0x09FB, 0x6001)` finds a device by its vendor and product ID, also if it can't be opened. `open_device` claims the interface you name. If a kernel driver is using it, that is detached first, and attached again afterwards.

The interface is released and the device closed when `connection` goes out of scope. Devices and connections can outlive the context they came from.

IAUSB and everything linked into it use Auxid's compile flags: no exceptions and no RTTI. They must also share one C++ standard. The default is C++20, so set `CMAKE_CXX_STANDARD` before `FetchContent_MakeAvailable` if you want a newer one. `auxid_setup_project()` turns CMake's module scanning off, which is why the target turns it back on.

## API

| Function | What it does |
| --- | --- |
| `create_context` | Starts libusb |
| `list_devices` | Returns every attached device |
| `find_device` | Returns the first device with these names, or with this vendor and product ID |
| `get_device_info` | Returns names, serial number, bus, address, vendor and product IDs |
| `open_device` | Opens a device and claims an interface |
| `write`, `read` | Bulk transfers with a timeout, one second by default. If only a part arrives in time, `read` returns that part |

Everything is declared in [iausb.cppm](src/modules/iausb.cppm). The API reference is at [docs.iasoft.dev/iausb](https://docs.iasoft.dev/iausb).

## Building and testing

```bash
git clone --recursive https://github.com/auxid-org/IAUSB.git
cd IAUSB
cmake --preset iausb-x64-linux
cmake --build --preset iausb-x64-linux --config Release
ctest --preset iausb-x64-linux --output-on-failure
```

[CI](.github/workflows/ci.yaml) runs on every push and pull request to `main`. It builds and tests with Clang on Linux x64 and Windows x64, both at C++20 and C++23. The tests don't need a USB device, so they don't cover transfers. [CMakePresets.json](CMakePresets.json) has presets for more targets that CI doesn't cover.

## License

Copyright © 2026 IASoft (PVT) LTD. Licensed under the [Apache License, Version 2.0](LICENSE).

libusb is licensed under the LGPL 2.1. It is downloaded at configure time and built as a shared library, which you can change with `-DLIBUSB_BUILD_SHARED_LIBS=OFF`. Linking it statically brings extra LGPL obligations for whoever distributes the program.
