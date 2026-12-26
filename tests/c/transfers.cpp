// IAUSB: USB Library for C++
//
// Copyright (C) 2026 I-A-S (ias@iasoft.dev)
// Copyright (C) 2026 IASoft (PVT) LTD (contact@iasoft.dev)
//
// This source code is licensed under the Apache License, Version 2.0.
// A copy of this license is included in the LICENSE file at the root of this project,
// and is also available at <https://www.apache.org/licenses/LICENSE-2.0>.

// As usbip/transfers.cpp, with the C++17 wrapper. It goes through the C API and the shared library.

#include <iausb/iausb.hpp>

#include <cstdint>
#include <cstdio>
#include <utility>
#include <vector>

namespace
{
  int g_failures = 0;

  auto expect(bool ok, const char *what) -> void
  {
    if (ok)
      return;
    std::printf("FAILED: %s\n", what);
    ++g_failures;
  }

  auto open() -> iausb::Result<iausb::Connection>
  {
    auto context = iausb::Context::create();
    if (!context)
      return context.unwrap_err();
    auto device = std::move(context).unwrap().find_device_by_name("IASoft", "Loop [");
    if (!device)
      return device.unwrap_err();
    return std::move(device).unwrap().open_connection(0);
  }

  auto run() -> void
  {
    auto opened = open();
    if (!opened)
      return expect(false, opened.unwrap_err().describe().c_str());
    iausb::Connection connection = std::move(opened).unwrap(); // The context and the device are gone.

    std::vector<std::uint8_t> data(100000);
    for (std::size_t i = 0; i < data.size(); ++i)
      data[i] = static_cast<std::uint8_t>(i % 251);
    expect(connection.write(0x02, data.data(), data.size()).is_ok(), "write");
    auto back = connection.read(0x81, 100000);
    expect(back.is_ok() && std::move(back).unwrap() == data, "the same bytes come back");

    const auto silent = connection.read(0x83, 64, 200);
    expect(silent.is_err() && silent.unwrap_err().status() == iausb::Status::Timeout, "a silent endpoint");
    const auto wrong = connection.write(0x81, data.data(), data.size());
    expect(wrong.is_err() && wrong.unwrap_err().status() == iausb::Status::InvalidArgument, "a wrong endpoint");
  }
} // namespace

auto main() -> int
{
  run();
  run(); // It was released, or this would fail.
  std::printf("%s\n", g_failures == 0 ? "ok" : "not ok");
  return g_failures != 0;
}
