# IAUSB

IAUSB is a USB library for C++. It is built on top of libusb and provides a modern,
memory-safe C++20 module API. It uses the [Auxid](https://github.com/IASoft-PVT-LTD/Auxid) platform
for memory management and error handling.

## Requirements

- CMake 3.28+
- C++20 with module support (Clang or MSVC)
- libusb (linked dynamically by default)

The public API is **modules-only** — use `import iausb;` (no headers).

## Core features

- Clean, memory-safe abstraction over libusb
- Automatic resource cleanup via Auxid `Box` and custom deleters
- Error handling with `au::Result` instead of exceptions
- Device discovery with `std::regex` matching on manufacturer and product strings
- Cross-platform support on Windows and Linux

## Quick start (CMake)

Integrate IAUSB into your project using CMake's `FetchContent`:

```cmake
cmake_minimum_required(VERSION 3.28)
project(my_app CXX)

include(FetchContent)

FetchContent_Declare(
  IAUSB
  GIT_REPOSITORY https://github.com/IASoft-PVT-LTD/IAUSB.git
  GIT_TAG        main  # pin a commit
)
FetchContent_MakeAvailable(IAUSB)

auxid_setup_project()

add_executable(my_app main.cpp)
set_target_properties(my_app PROPERTIES CXX_SCAN_FOR_MODULES ON)
target_link_libraries(my_app PRIVATE iausb)
```

### Example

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

## API Reference

- **[API Overview](iausb/links.md)**
- **[Module interface](iausb/iausb_8cppm.md)** — `import iausb;` public API
- **[iausb namespace](iausb/namespaceiausb.md)** — types and functions

## License

Copyright © 2026 IASoft (PVT) LTD. Licensed under the [Apache License, Version 2.0](https://www.apache.org/licenses/LICENSE-2.0).
