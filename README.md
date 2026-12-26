<div align="center">
  <img src="logo.png" alt="IAUSB Logo" width="190" style="padding-bottom: 8px;"/>
  <br/>

  <img src="https://img.shields.io/badge/license-Apache_2.0-darkblue.svg" alt="License"/>
  <img src="https://img.shields.io/badge/standard-C%2B%2B20-darkred.svg" alt="C++ Standard"/>
  <img src="https://img.shields.io/badge/compiler-Clang-darkgreen.svg" alt="Compiler"/>
  <img src="https://img.shields.io/badge/platforms-Linux | Windows | macOS-darkslateblue.svg" alt="Platforms"/>

  <p style="padding-top: 0.2rem;">
    <b>IAUSB: USB Library for C++</b>
  </p>
</div>

IAUSB is a C++20 wrapper around [libusb](https://libusb.info). You get device discovery, bulk reads and writes, and handles that close themselves, all from `import iausb;`. Calls that can fail return an [Auxid](https://github.com/auxid-org/libauxid) `Result<T>`. Programs in C, or in C++ with another compiler, can use its [C API](#c-and-other-compilers).

It passes as Strict with the [Auxid validator](https://github.com/auxid-org/auxid-cli), without warnings. Every call to libusb is in [iausb.usb.cppm](src/modules/iausb.usb.cppm), in small functions that are marked as trusted and say why they are right.

## Use of AI in IAUSB

IAUSB is built on [Auxid](https://github.com/auxid-org/libauxid), IASoft's effort to build a platform that lets AI agents write safer and more stable code. **Human engineers make the design and architectural decisions and direct the agents that write the actual code.** As our [AI-Human Map](AI-Human-Map.md) shows, **most of IAUSB was written this way: by agents, led by IASoft engineers.**

We're watching with curiosity how AI is shaping our industry. It's already a core part of software engineering, and we seem to be heading towards a future where agents write most production code.

## Status

IAUSB has no stable API yet, so pin a commit. It does bulk transfers only. macOS is tested by hand and not in CI. The tests need no USB device. Transfers have a test of their own, with a device that a script plays: `tests/usbip/run.sh`, on Linux and not in CI.

## Quick start

In a project made with `auxid new`, `auxid add package iausb` is all it takes. Otherwise:

You need CMake 3.28 or newer, Ninja, and Clang 21 or newer (22 on Windows). Other compilers can use the [C API](#c-and-other-compilers). On Linux, install `libudev-dev` too.

```cmake
cmake_minimum_required(VERSION 3.28)
project(my_app CXX)

include(FetchContent)

FetchContent_Declare(
  IAUSB
  GIT_REPOSITORY https://github.com/auxid-org/iausb.git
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

import iausb;

using namespace au;

auto poke_blaster() -> Result<void>
{
  const auto context = AU_TRY(iausb::Context::create());
  const auto blaster = AU_TRY(context.find_device_by_name("Altera", "USB-Blaster"));
  auto connection = AU_TRY(blaster.open_connection(0));

  static constexpr u8 DATA[] = {1 << 5};
  AU_TRY(connection.write(0x02, DATA));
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

`find_device_by_name` looks for these texts in the manufacturer and product names, and an empty text matches anything. They are compared as they are, and are not regular expressions. `find_device(0x09FB, 0x6001)` finds a device by its vendor and product ID, also if it can't be opened. `open_connection` claims the interface you name. On Linux, a kernel driver that uses it is detached first, and attached again afterwards.

The interface is released and the device closed when `connection` goes out of scope. Devices and connections can outlive the context they came from.

An error has a number for the program and a text for people: `error.status()` is an `au::Status`, such as `NotFound`, `PermissionDenied`, `Timeout`, or `Closed` when the device was pulled out.

IAUSB and everything linked into it use Auxid's compile flags: no exceptions and no RTTI. They must also share one C++ standard. The default is C++20, so set `CMAKE_CXX_STANDARD` before `FetchContent_MakeAvailable` if you want a newer one. `auxid_setup_project()` turns CMake's module scanning off, which is why the target turns it back on.

## What's in it

| Class | Function | What it does |
| --- | --- | --- |
| `Context` | `create` | Starts libusb |
| | `list_devices` | Returns every attached device |
| | `find_device`, `find_device_by_name` | Return the first device with this vendor and product ID, or with these names |
| `Device` | `read_info` | Returns names, serial number, bus, address, vendor and product IDs |
| | `open_connection` | Opens the device and claims an interface |
| `Connection` | `write` | Sends everything, or returns an error |
| | `read`, `read_into` | Receive bytes. If only a part arrives in time, they return that part |

Transfers take a timeout in milliseconds, 1000 if you don't give one, and 0 waits for ever.

Everything is declared in [iausb.cppm](src/modules/iausb.cppm). The API reference is at [docs.iasoft.dev/iausb](https://docs.iasoft.dev/iausb).

## C and other compilers

[iausb.h](include/iausb/iausb.h) is the same API for C99, in a shared library that works with every C and C++ compiler. [iausb.hpp](include/iausb/iausb.hpp) wraps it for C++17, header-only, with the names and classes from above.

```bash
cmake --install out/build/iausb-x64-linux --config Release --component iausb --prefix <somewhere>
```

```cmake
find_package(iausb 0.1 REQUIRED)
target_link_libraries(my_app PRIVATE iausb::iausb)
```

```cpp
#include <iausb/iausb.hpp>

#include <cstdio>
#include <utility>

int main()
{
  auto context = iausb::Context::create();
  if (!context)
    return 1;
  auto blaster = std::move(context).unwrap().find_device(0x09FB, 0x6001);
  if (!blaster)
    std::puts(blaster.unwrap_err().describe().c_str()); // "not_found: there is no USB device 09fb:6001"
}
```

libusb is installed next to it. Building IAUSB still takes Clang.

## Building and testing

```bash
git clone --recursive https://github.com/auxid-org/iausb.git
cd iausb
cmake --preset iausb-x64-linux
cmake --build --preset iausb-x64-linux --config Release
ctest --preset iausb-x64-linux --output-on-failure
```

[CI](.github/workflows/ci.yaml) runs on every push and pull request to `main`. It builds and tests with Clang on Linux x64 and Windows x64, both at C++20 and C++23, uses the C API with GCC and with Microsoft's compiler, and checks the code with `auxid validate`. [CMakePresets.json](CMakePresets.json) has presets for more targets that CI doesn't cover.

After changing code, commit it and run `python3 tools/authorship_map.py` to update the [AI-Human Map](AI-Human-Map.md). CI checks that it is up to date.

## Dependencies

- [Auxid](https://github.com/auxid-org/libauxid), as a git submodule
- [libusb](https://libusb.info), under the LGPL 2.1

libusb is downloaded at configure time and built as a shared library, which you can change with `-DLIBUSB_BUILD_SHARED_LIBS=OFF`. Linking it statically brings extra LGPL obligations for whoever distributes the program.

## License

Copyright © 2026 IASoft (PVT) LTD. Licensed under the [Apache License, Version 2.0](LICENSE).
