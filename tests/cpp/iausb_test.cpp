// IAUSB: USB Library for C++
//
// Copyright (C) 2026 I-A-S (ias@iasoft.dev)
// Copyright (C) 2026 IASoft (PVT) LTD (contact@iasoft.dev)
//
// This source code is licensed under the Apache License, Version 2.0.
// A copy of this license is included in the LICENSE file at the root of this project,
// and is also available at <https://www.apache.org/licenses/LICENSE-2.0>.

// These run without any USB device. If there are some, as on most computers, more is checked.

#include <auxid/macros.hpp>

#include <utility>

import auxid;
import auxid.test;
import iausb;

using namespace au;

namespace
{
  auto expect(bool ok, StringView what) -> Result<void>
  {
    if (!ok)
      return fail("expected: {}", what);
    return {};
  }

  auto starts() -> Result<void>
  {
    AU_TRY_VAR(context, iausb::create_context());
    return expect(static_cast<bool>(context), "a context");
  }

  auto lists() -> Result<void>
  {
    AU_TRY_VAR(context, iausb::create_context());
    AU_TRY_VAR(devices, iausb::list_devices(context));
    for (const iausb::Device &device : devices)
    {
      AU_TRY_VAR(info, iausb::get_device_info(device));
      AU_TRY_VAR(same, iausb::find_device(context, info.vendor_id, info.product_id));
      AU_TRY_DISCARD(iausb::get_device_info(same));
    }
    return {};
  }

  auto finds_nothing() -> Result<void>
  {
    AU_TRY_VAR(context, iausb::create_context());
    AU_TRY_DISCARD(expect(iausb::find_device(context, "NonExistentManufacturerXYZ", "NonExistentProductABC").is_err(),
                          "no device with these names"));
    // These were regular expressions once, and wrong ones ended the program.
    AU_TRY_DISCARD(expect(iausb::find_device(context, "[", "(").is_err(), "no device with brackets"));
    constexpr u16 NOBODY = 0xFFFF;
    return expect(iausb::find_device(context, NOBODY, NOBODY).is_err(), "no device with these numbers");
  }

  auto devices_without_their_context() -> Result<Vec<iausb::Device>>
  {
    AU_TRY_VAR(context, iausb::create_context());
    return iausb::list_devices(context);
  }

  auto devices_outlive_the_context() -> Result<void>
  {
    AU_TRY_VAR(devices, devices_without_their_context());
    for (const iausb::Device &device : devices)
      AU_TRY_DISCARD(iausb::get_device_info(device));
    return {};
  }

  auto empty_handles_are_errors() -> Result<void>
  {
    iausb::Context context;
    iausb::Device device;
    iausb::Connection connection;
    const Vec<u8> data = {1};
    AU_TRY_DISCARD(expect(iausb::list_devices(context).is_err(), "no context is an error"));
    AU_TRY_DISCARD(expect(iausb::find_device(context, "", "").is_err(), "no context is an error"));
    AU_TRY_DISCARD(expect(iausb::get_device_info(device).is_err(), "no device is an error"));
    AU_TRY_DISCARD(expect(iausb::open_device(device, 0).is_err(), "no device is an error"));
    AU_TRY_DISCARD(expect(iausb::write(connection, 2, data).is_err(), "no connection is an error"));
    return expect(iausb::read(connection, 2, 1).is_err(), "no connection is an error");
  }

  auto wrong_interfaces_are_errors() -> Result<void>
  {
    AU_TRY_VAR(context, iausb::create_context());
    AU_TRY_VAR(devices, iausb::list_devices(context));
    constexpr u16 TOO_LARGE = 256;
    for (const iausb::Device &device : devices)
      AU_TRY_DISCARD(expect(iausb::open_device(device, TOO_LARGE).is_err(), "there is no interface 256"));
    return {};
  }

  class UsbBlock final : public test::Block
  {
public:
    [[nodiscard]] auto get_name() const -> const char * override
    {
      return "iausb";
    }

    auto declare_tests() -> void override
    {
      add_test("starts", [this]() -> bool { return finish(starts()); });
      add_test("lists", [this]() -> bool { return finish(lists()); });
      add_test("finds_nothing", [this]() -> bool { return finish(finds_nothing()); });
      add_test("devices_outlive_the_context", [this]() -> bool { return finish(devices_outlive_the_context()); });
      add_test("empty_handles_are_errors", [this]() -> bool { return finish(empty_handles_are_errors()); });
      add_test("wrong_interfaces_are_errors", [this]() -> bool { return finish(wrong_interfaces_are_errors()); });
    }

private:
    auto finish(const Result<void> &result) -> bool
    {
      return check_eq(result.is_ok() ? String() : result.unwrap_err().describe(), String(), "the test went well");
    }
  };

  // SAFETY: only adds to a list that is made when it is first used, so the order of globals does not matter.
  AU_UNSAFE const test::AutoRegister<UsbBlock> _registered;
} // namespace
