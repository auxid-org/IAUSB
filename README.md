<div align="center">
  <img src="logo.png" alt="IAUSB Logo" width="190" style="padding-bottom: 8px;"/>
  <br/>

  <img src="https://img.shields.io/badge/platform-Win64 | Linux-darkred.svg" alt="Platform"/>
  <img src="https://img.shields.io/badge/compiler-MSVC | Clang | GCC-darkgreen.svg" alt="Compiler"/>

  <p style="padding-top: 0.2rem;">
    <b>IAUSB: USB Library for C++</b>
  </p>
</div>

> [!WARNING]
> This repository is now archived. IASoft no longer publishes updates to this library publicly.
>
> If you're a current license holder, you should have received an email from IASoft detailing the changes and steps to access the latest source code via IASoft Partner Dashboard alongside a rationale for this decision.
> (NOTE: IASoft Partner Dashboard was previously called IASoft Client Dashboard).
>
> If you'd like to access the latest sources for IASoft libraries, you may contact IASoft for details on enrolling in the IASoft Partner Program.

> [!NOTE]
> IAUSB has been migrated to a module-only API.
>
> If you're a current license holder, you should have received an email from IASoft detailing the changes, alongside a full migration guide, a repository link for header-only API security updates and a rationale for this decision.
>
> If you have (or previously held) a license to this library but didn't recieve the email, please raise a support ticket through IASoft Client Dashboard!

IAUSB is a USB library for C++. It is built on top of libusb and supports compilation with native MSVC and Clang. It leverages the [Auxid](https://github.com/I-A-S/Auxid) platform (C++23 modules) for memory management and error handling.

**Requirements:** CMake 3.28+, C++23, and a supported Auxid compiler (Clang, MSVC, or GCC 15.2+). The public API is **modules-only** — use `import iausb;` (no headers).

### Core features

- **Modern C++ API:** Clean, memory-safe abstraction over `libusb`.
- **Memory Safety:** Custom allocation support and automatic resource cleanup via `auxid`'s `Box` and `Deleter` mechanisms.
- **Robust Error Handling:** Uses `au::Result` instead of exceptions for predictable control flow.
- **Device Discovery:** Easily list devices or find specific ones using `std::regex` for manufacturer and product names.
- **Cross-Platform:** Works on Windows and Linux, supporting both MSVC and Clang.

## Quick start (CMake)

You can easily integrate IAUSB into your project using CMake's `FetchContent`:

```cmake
include(FetchContent)

FetchContent_Declare(
    iausb
    GIT_REPOSITORY https://github.com/I-A-S/iausb.git
    GIT_TAG        main # Or a specific release tag
)
FetchContent_MakeAvailable(iausb)

# Link against your target
target_link_libraries(your_target PRIVATE iausb)
```

### Example

Here is a simple example demonstrating how to find a device (e.g., an Altera USB-Blaster), open a connection, and perform a bulk write:

```cpp
#include <utility>

#include <auxid/macros.hpp>

import iausb;

using namespace au;

auto app_main() -> Result<void>
{
  // 1. Initialize the USB context
  AU_TRY_VAR(context, iausb::create_context());

  // 2. Find the device using Regex (Manufacturer: "Altera", Product: "USB-Blaster")
  AU_TRY_VAR(blaster_device, iausb::find_device(context, "Altera", "USB-Blaster"));

  // 3. Open the device and claim interface 0
  AU_TRY_VAR(connection, iausb::open_device(blaster_device, 0));

  // 4. Perform a bulk write to endpoint 0x02
  static const u8 write_data[] = {static_cast<u8>(1 << 5)};
  AU_TRY_DISCARD(iausb::write(connection, 0x02, Span<const u8>(write_data)));

  return {};
}

int main(int argc, char *argv[])
{
  AU_UNUSED(argc);
  AU_UNUSED(argv);

  auxid::MainThreadGuard _main_thread_guard;

  const auto result = app_main();
  if (!result)
  {
    auxid::get_thread_logger().error("Application failed with error: {}", result.error());
    return 1;
  }

  return 0;
}
```

## Documentation

Find the documentation at [https://docs.iasoft.dev/iausb](https://docs.iasoft.dev/iausb)

## License

Copyright © 2026 IASoft (PVT) LTD. Licensed under the [PolyForm Noncommercial License 1.0.0](https://polyformproject.org/licenses/noncommercial/1.0.0).

> [!NOTE]
> While IAUSB itself is released under the PolyForm Noncommercial license, its dependency `libusb` is licensed under the LGPL v2.1.
> `libusb` is built and linked as a dynamic library by the CMake files in this repository by default.
> This means your code will not be subject to the LGPL's copyleft requirements for derivative works, as long as you do not link `libusb` statically. However, any use of this software—including its dependencies within this project—must still adhere to the noncommercial restrictions of the primary IAUSB license.
