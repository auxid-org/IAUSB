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

  auto lists() -> Result<void>
  {
    const auto context = AU_TRY(iausb::Context::create());
    const auto devices = AU_TRY(context.list_devices());
    for (const iausb::Device &device : devices)
    {
      const auto info = AU_TRY(device.read_info());
      const auto same = AU_TRY(context.find_device(info.vendor_id, info.product_id));
      const auto its_info = AU_TRY(same.read_info());
      AU_TRY(expect(its_info.vendor_id == info.vendor_id && its_info.product_id == info.product_id, "the same IDs"));
    }
    return {};
  }

  auto is_missing(const Result<iausb::Device> &found, StringView what) -> Result<void>
  {
    return expect(found.is_err() && found.unwrap_err().status() == Status::NotFound, what);
  }

  auto finds_nothing() -> Result<void>
  {
    const auto context = AU_TRY(iausb::Context::create());
    AU_TRY(is_missing(context.find_device_by_name("NonExistentManufacturerXYZ", "NonExistentProductABC"),
                      "no device with these names"));
    // These were regular expressions once, and wrong ones ended the program.
    AU_TRY(is_missing(context.find_device_by_name("[", "("), "no device with brackets"));
    constexpr u16 NOBODY = 0xFFFF;
    return is_missing(context.find_device(NOBODY, NOBODY), "no device with these numbers");
  }

  auto devices_without_their_context() -> Result<Vec<iausb::Device>>
  {
    const auto context = AU_TRY(iausb::Context::create());
    return context.list_devices();
  }

  auto devices_outlive_the_context() -> Result<void>
  {
    const auto devices = AU_TRY(devices_without_their_context());
    for (const iausb::Device &device : devices)
      AU_TRY(device.read_info());
    return {};
  }

  auto contexts_can_be_moved() -> Result<void>
  {
    auto first = AU_TRY(iausb::Context::create());
    auto second = AU_TRY(iausb::Context::create());
    second = std::move(first);
    const auto last = std::move(second);
    AU_TRY(last.list_devices());
    return {};
  }

  // No device has an interface with this number, and one that this program may not open gives another error.
  auto wrong_interfaces_are_errors() -> Result<void>
  {
    const auto context = AU_TRY(iausb::Context::create());
    const auto devices = AU_TRY(context.list_devices());
    constexpr u8 NOBODY = 255;
    for (const iausb::Device &device : devices)
      AU_TRY(expect(device.open_connection(NOBODY).is_err(), "there is no interface 255"));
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
      add_test("lists", [this]() -> bool { return finish(lists()); });
      add_test("finds_nothing", [this]() -> bool { return finish(finds_nothing()); });
      add_test("devices_outlive_the_context", [this]() -> bool { return finish(devices_outlive_the_context()); });
      add_test("contexts_can_be_moved", [this]() -> bool { return finish(contexts_can_be_moved()); });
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
