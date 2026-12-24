// IAUSB: USB Library for C++
//
// Copyright (C) 2026 I-A-S (ias@iasoft.dev)
// Copyright (C) 2026 IASoft (PVT) LTD (contact@iasoft.dev)
//
// This source code is licensed under the Apache License, Version 2.0.
// A copy of this license is included in the LICENSE file at the root of this project,
// and is also available at <https://www.apache.org/licenses/LICENSE-2.0>.

module;

#include <memory>
#include <utility>

#include <auxid/macros.hpp>

/**
 * @file iausb.cpp
 * @brief Public API implementations for device discovery, connection, and bulk I/O.
 */

module iausb;

import :usb;

namespace iausb
{
  // libusb may only end after everything that came from it. So all of them keep the context.
  using SharedContext = Arc<const usb::ContextPtr>;

  struct ContextState
  {
    SharedContext context;
  };

  struct DeviceState
  {
    SharedContext context;
    usb::DevicePtr device; // Goes before the context.
  };

  struct ConnectionState
  {
    SharedContext context;
    usb::OpenPtr open;
    u8 interface{};

    ConnectionState() = default;
    ConnectionState(const ConnectionState &) = delete;
    auto operator=(const ConnectionState &) -> ConnectionState & = delete;

    ~ConnectionState()
    {
      usb::release(open, interface);
    }
  };

  Context_T::Context_T() : state(std::make_unique<ContextState>())
  {
  }

  Context_T::~Context_T() = default;

  Device_T::Device_T() : state(std::make_unique<DeviceState>())
  {
  }

  Device_T::~Device_T() = default;

  Connection_T::Connection_T() : state(std::make_unique<ConnectionState>())
  {
  }

  Connection_T::~Connection_T() = default;

  namespace
  {
    constexpr u16 LARGEST = 0xFF; // Of the numbers of interfaces and endpoints.

    auto has(const String &name, StringView part) -> bool
    {
      return part.empty() || StringView(name).find(part) != StringView::npos;
    }

    auto check(u16 endpoint, i32 timeout) -> Result<void>
    {
      if (endpoint > LARGEST)
        return fail("there is no endpoint {}", endpoint);
      if (timeout < 0)
        return fail("a timeout cannot be negative");
      return {};
    }
  } // namespace

  auto create_context() -> Result<Context>
  {
    AU_TRY_VAR(native, usb::init());
    auto context = make_box<Context_T>();
    context->state->context = make_arc<const usb::ContextPtr>(std::move(native));
    return context;
  }

  auto list_devices(Context &ctx) -> Result<Vec<Device>>
  {
    if (!ctx || !ctx->state->context)
      return fail("the USB context is empty");
    const SharedContext &context = ctx->state->context;
    AU_TRY_VAR(found, usb::list(*context));
    Vec<Device> devices;
    devices.reserve(found.size());
    for (usb::DevicePtr &native : found)
    {
      auto device = make_box<Device_T>();
      device->state->context = context;
      device->state->device = std::move(native);
      devices.push_back(std::move(device));
    }
    return devices;
  }

  auto find_device(Context &ctx, StringView manufacturer, StringView product) -> Result<Device>
  {
    AU_TRY_VAR(devices, list_devices(ctx));
    for (Device &device : devices)
    {
      const auto info = get_device_info(device);
      if (info && has(info->manufacturer, manufacturer) && has(info->product, product))
        return std::move(device);
    }
    return fail("there is no USB device with '{}' in its manufacturer and '{}' in its product, or it cannot be opened",
                manufacturer, product);
  }

  auto find_device(Context &ctx, u16 vendor_id, u16 product_id) -> Result<Device>
  {
    AU_TRY_VAR(devices, list_devices(ctx));
    for (Device &device : devices)
    {
      if (!device)
        continue;
      const auto descriptor = usb::describe(device->state->device);
      if (descriptor && descriptor->vendor == vendor_id && descriptor->product == product_id)
        return std::move(device);
    }
    return fail("there is no USB device {:04x}:{:04x}", vendor_id, product_id);
  }

  auto get_device_info(const Device &device) -> Result<DeviceInfo>
  {
    if (!device)
      return fail("the USB device is empty");
    AU_TRY_VAR(descriptor, usb::describe(device->state->device));
    DeviceInfo info;
    info.bus_number = descriptor.bus;
    info.address = descriptor.address;
    info.vendor_id = descriptor.vendor;
    info.product_id = descriptor.product;
    // Many devices can only be opened by an administrator. Their names stay empty.
    if (const auto open = usb::open(device->state->device))
    {
      info.manufacturer = usb::text(*open, descriptor.manufacturer_text);
      info.product = usb::text(*open, descriptor.product_text);
      info.serial_number = usb::text(*open, descriptor.serial_text);
    }
    return info;
  }

  auto open_device(const Device &device, u16 interface) -> Result<Connection>
  {
    if (!device)
      return fail("the USB device is empty");
    if (interface > LARGEST)
      return fail("there is no interface {}", interface);
    AU_TRY_VAR(open, usb::open(device->state->device));
    AU_TRY_DISCARD(usb::claim(open, static_cast<u8>(interface)));
    auto connection = make_box<Connection_T>();
    connection->state->context = device->state->context;
    connection->state->open = std::move(open);
    connection->state->interface = static_cast<u8>(interface);
    return connection;
  }

  auto write(Connection &connection, u16 endpoint, Span<const u8> data, i32 timeout) -> Result<void>
  {
    if (!connection)
      return fail("the USB connection is empty");
    AU_TRY_DISCARD(check(endpoint, timeout));
    AU_TRY_VAR(sent, usb::send(connection->state->open, static_cast<u8>(endpoint), data, static_cast<u32>(timeout)));
    if (sent.code != 0)
      return fail("sent {} of {} bytes: {}", sent.size, data.size(), usb::name_of(sent.code));
    if (sent.size != data.size())
      return fail("sent {} of {} bytes", sent.size, data.size());
    return {};
  }

  auto read(Connection &connection, u16 endpoint, i32 max_length, i32 timeout) -> Result<Vec<u8>>
  {
    if (!connection)
      return fail("the USB connection is empty");
    AU_TRY_DISCARD(check(endpoint, timeout));
    if (max_length < 0)
      return fail("a length cannot be negative");
    Vec<u8> data;
    data.resize(static_cast<usize>(max_length));
    AU_TRY_VAR(got, usb::receive(connection->state->open, static_cast<u8>(endpoint), data, static_cast<u32>(timeout)));
    // What came before the time was over is gone from the device, so it must not get lost here.
    if (got.code != 0 && !(got.timed_out && got.size > 0))
      return fail("cannot read from endpoint {}: {}", endpoint, usb::name_of(got.code));
    if (got.size > data.size())
      return fail("libusb says that it wrote more than there is room");
    data.resize(got.size);
    return data;
  }
} // namespace iausb
