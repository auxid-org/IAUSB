// IAUSB: USB Library for C++
//
// Copyright (C) 2026 I-A-S (ias@iasoft.dev)
// Copyright (C) 2026 IASoft (PVT) LTD (contact@iasoft.dev)
//
// This source code is licensed under the Apache License, Version 2.0.
// A copy of this license is included in the LICENSE file at the root of this project,
// and is also available at <https://www.apache.org/licenses/LICENSE-2.0>.

// The C++17 wrapper, with any compiler. Runs without any USB device, and checks more if there are some.

#include <iausb/iausb.hpp>

#include <cstdio>
#include <type_traits>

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

  static_assert(!std::is_default_constructible_v<iausb::Context>, "only create() makes one");
  static_assert(!std::is_default_constructible_v<iausb::Device>);
  static_assert(!std::is_default_constructible_v<iausb::Connection>);
  static_assert(!std::is_copy_constructible_v<iausb::Context> && std::is_nothrow_move_constructible_v<iausb::Context>);
  static_assert(!std::is_copy_constructible_v<iausb::Device> && std::is_nothrow_move_constructible_v<iausb::Device>);
  static_assert(!std::is_copy_constructible_v<iausb::Connection>);

  auto devices_without_their_context() -> iausb::Result<std::vector<iausb::Device>>
  {
    auto context = iausb::Context::create();
    if (context.is_err())
      return context.unwrap_err();
    return std::move(context).unwrap().list_devices();
  }
} // namespace

auto main() -> int
{
  auto made = iausb::Context::create();
  if (made.is_err())
  {
    std::printf("FAILED: %s\n", made.unwrap_err().describe().c_str());
    return 1;
  }
  const iausb::Context context = std::move(made).unwrap();

  const auto nobody = context.find_device(0xFFFF, 0xFFFF);
  expect(nobody.is_err() && nobody.unwrap_err().status() == iausb::Status::NotFound, "no device with these IDs");
  expect(nobody.is_err() && nobody.unwrap_err().describe() == "not_found: there is no USB device ffff:ffff",
         "the text");
  expect(context.find_device_by_name("NonExistent", "[").is_err(), "no device with these names");

  auto listed = devices_without_their_context();
  expect(listed.is_ok(), "the devices are listed");
  if (listed.is_ok())
  {
    auto devices = std::move(listed).unwrap();
    while (!devices.empty())
    {
      // The last one leaves the list, and has to work without the others.
      const iausb::Device device = std::move(devices.back());
      devices.pop_back();
      auto info = device.read_info();
      expect(info.is_ok(), "a device has infos");
      if (info.is_ok())
      {
        const iausb::DeviceInfo values = std::move(info).unwrap();
        expect(context.find_device(values.vendor_id, values.product_id).is_ok(), "it is found by its IDs");
      }
      expect(device.open_connection(255).is_err(), "there is no interface 255");
    }
  }
  std::printf("%s\n", g_failures == 0 ? "ok" : "not ok");
  return g_failures != 0;
}
