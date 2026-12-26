// IAUSB: USB Library for C++
//
// Copyright (C) 2026 I-A-S (ias@iasoft.dev)
// Copyright (C) 2026 IASoft (PVT) LTD (contact@iasoft.dev)
//
// This source code is licensed under the Apache License, Version 2.0.
// A copy of this license is included in the LICENSE file at the root of this project,
// and is also available at <https://www.apache.org/licenses/LICENSE-2.0>.

// Reads and writes with the device of device.py, once with the C++ API and once with the C++17 wrapper of the C API.
// Needs that device, so ctest does not run it: see run.sh.

#include <auxid/macros.hpp>

#include <utility>

import auxid;
import iausb;

using namespace au;

namespace
{
  constexpr u8 OUT = 0x02;
  constexpr u8 IN = 0x81;
  constexpr u8 STALLS = 0x04;
  constexpr u8 SILENT = 0x83;

  auto expect(bool ok, StringView what) -> Result<void>
  {
    if (!ok)
      return fail("expected: {}", what);
    return {};
  }

  template<typename T> auto expect_status(const Result<T> &result, Status status, StringView what) -> Result<void>
  {
    if (result.is_ok())
      return fail("{} worked", what);
    if (result.unwrap_err().status() != status)
      return fail("{} gave {}", what, result.unwrap_err().describe());
    return {};
  }

  auto open_twice() -> Result<iausb::Connection>
  {
    const auto context = AU_TRY(iausb::Context::create());
    const auto device = AU_TRY(context.find_device_by_name("IASoft", "Loop ["));
    const auto info = AU_TRY(device.read_info());
    AU_TRY(expect(info.vendor_id == 0x1209 && !info.serial_number.empty(), "the infos of the device"));
    const auto same = AU_TRY(context.find_device(0x1209, 1));
    auto connection = AU_TRY(device.open_connection(0));
    AU_TRY(expect_status(same.open_connection(0), Status::InvalidState, "claiming twice"));
    return connection;
  }

  auto run() -> Result<void>
  {
    {
      auto connection = AU_TRY(open_twice()); // The context and the devices are gone.
      Vec<u8> data;
      for (u32 i = 0; i < 100000; ++i)
        data.push_back(static_cast<u8>(i % 251));
      AU_TRY(connection.write(OUT, data));
      const auto back = AU_TRY(connection.read(IN, 100000));
      AU_TRY(expect(back == data, "the same bytes come back"));

      AU_TRY(connection.write(OUT, Span<const u8>(data).first(10)));
      AU_TRY(expect(AU_TRY(connection.read(IN, 512)).size() == 10, "a short answer"));

      Vec<u8> buffer(64);
      AU_TRY(
          expect_status(connection.read_into(SILENT, buffer, 200), Status::Timeout, "reading from a silent endpoint"));
      AU_TRY(expect_status(connection.read_into(OUT, buffer), Status::InvalidArgument, "reading from an OUT endpoint"));
      AU_TRY(expect_status(connection.write(IN, data), Status::InvalidArgument, "writing to an IN endpoint"));
      AU_TRY(expect_status(connection.write(STALLS, data, 500), Status::IoError, "writing to a stalled endpoint"));
    }
    AU_TRY(open_twice()); // It was released, or this would fail.
    return {};
  }
} // namespace

auto main() -> int
{
  auxid::MainThreadGuard guard;
  const auto result = run();
  if (result.is_err())
  {
    auxid::get_thread_logger().error("{}", result.unwrap_err().describe());
    return 1;
  }
  auxid::get_thread_logger().info("ok");
  return 0;
}
