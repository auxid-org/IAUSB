// IAUSB: USB Library for C++
//
// Copyright (C) 2026 I-A-S (ias@iasoft.dev)
// Copyright (C) 2026 IASoft (PVT) LTD (contact@iasoft.dev)
//
// This source code is licensed under the Apache License, Version 2.0.
// A copy of this license is included in the LICENSE file at the root of this project,
// and is also available at <https://www.apache.org/licenses/LICENSE-2.0>.

module;

#include <utility>

#include <auxid/macros.hpp>

module iausb;

import :usb;

namespace iausb
{
  // libusb may only end after everything that came from it. So all of them keep the context.
  using SharedContext = Arc<const usb::ContextPtr>;

  struct Context::State
  {
    SharedContext context;
  };

  struct Device::State
  {
    SharedContext context;
    usb::DevicePtr device; // Goes before the context.
  };

  struct Connection::State
  {
    SharedContext context;
    usb::OpenPtr open;
    u8 interface_number{};

    State(SharedContext shared, usb::OpenPtr opened, u8 claimed)
        : context(std::move(shared)), open(std::move(opened)), interface_number(claimed)
    {
    }

    State(const State &) = delete;
    auto operator=(const State &) -> State & = delete;
    State(State &&) noexcept = default; // The other one has nothing open afterwards, so it releases nothing.
    auto operator=(State &&) -> State & = delete;

    ~State()
    {
      usb::release(open, interface_number);
    }
  };

  // -------------------------------------------------------------------------------------------------------------------
  // Connection

  Connection::Connection(State state) : m_state(make_box<State>(std::move(state)))
  {
  }

  Connection::Connection(Connection &&other) noexcept = default;
  auto Connection::operator=(Connection &&other) noexcept -> Connection & = default;
  Connection::~Connection() = default;

  auto Connection::write(u8 endpoint, Span<const u8> data, u32 timeout_ms) -> Result<void>
  {
    const usb::Transferred sent = AU_TRY(usb::send(m_state->open, endpoint, data, timeout_ms));
    if (sent.code != 0)
      return fail(usb::status_of(sent.code), "sent {} of {} bytes: {}", sent.size, data.size(),
                  usb::name_of(sent.code));
    if (sent.size != data.size())
      return fail(Status::IoError, "sent {} of {} bytes", sent.size, data.size());
    return {};
  }

  auto Connection::read(u8 endpoint, u32 max_size, u32 timeout_ms) -> Result<Vec<u8>>
  {
    Vec<u8> data;
    data.resize(max_size);
    const usize size = AU_TRY(read_into(endpoint, data, timeout_ms));
    data.resize(size);
    return data;
  }

  auto Connection::read_into(u8 endpoint, Span<u8> buffer, u32 timeout_ms) -> Result<usize>
  {
    const usb::Transferred got = AU_TRY(usb::receive(m_state->open, endpoint, buffer, timeout_ms));
    // What came before the time was over is gone from the device, so it must not get lost here.
    if (got.code != 0 && !(got.timed_out && got.size > 0))
      return fail(usb::status_of(got.code), "cannot read from endpoint {:#04x}: {}", endpoint, usb::name_of(got.code));
    if (got.size > buffer.size())
      return fail(Status::Internal, "libusb says that it wrote more than there is room");
    return got.size;
  }

  // -------------------------------------------------------------------------------------------------------------------
  // Device

  Device::Device(State state) : m_state(make_box<State>(std::move(state)))
  {
  }

  Device::Device(Device &&other) noexcept = default;
  auto Device::operator=(Device &&other) noexcept -> Device & = default;
  Device::~Device() = default;

  auto Device::read_info() const -> Result<DeviceInfo>
  {
    const usb::Descriptor descriptor = AU_TRY(usb::describe(m_state->device));
    DeviceInfo info;
    info.bus_number = descriptor.bus;
    info.address = descriptor.address;
    info.vendor_id = descriptor.vendor;
    info.product_id = descriptor.product;
    // Many devices can only be opened by an administrator. Their names stay empty.
    if (const auto open = usb::open(m_state->device))
    {
      info.manufacturer = usb::text(*open, descriptor.manufacturer_text);
      info.product = usb::text(*open, descriptor.product_text);
      info.serial_number = usb::text(*open, descriptor.serial_text);
    }
    return info;
  }

  auto Device::open_connection(u8 interface_number) const -> Result<Connection>
  {
    usb::OpenPtr open = AU_TRY(usb::open(m_state->device));
    AU_TRY(usb::claim(open, interface_number));
    return Connection(Connection::State(m_state->context, std::move(open), interface_number));
  }

  // -------------------------------------------------------------------------------------------------------------------
  // Context

  namespace
  {
    auto has(const String &name, StringView part) -> bool
    {
      return part.empty() || StringView(name).find(part) != StringView::npos;
    }
  } // namespace

  Context::Context(State state) : m_state(make_box<State>(std::move(state)))
  {
  }

  Context::Context(Context &&other) noexcept = default;
  auto Context::operator=(Context &&other) noexcept -> Context & = default;
  Context::~Context() = default;

  auto Context::create() -> Result<Context>
  {
    usb::ContextPtr native = AU_TRY(usb::init());
    return Context(State{make_arc<const usb::ContextPtr>(std::move(native))});
  }

  auto Context::list_devices() const -> Result<Vec<Device>>
  {
    Vec<usb::DevicePtr> found = AU_TRY(usb::list(*m_state->context));
    Vec<Device> devices;
    devices.reserve(found.size());
    for (usb::DevicePtr &native : found)
      devices.push_back(Device(Device::State{m_state->context, std::move(native)}));
    return devices;
  }

  auto Context::find_device(u16 vendor_id, u16 product_id) const -> Result<Device>
  {
    Vec<Device> devices = AU_TRY(list_devices());
    for (Device &device : devices)
    {
      const auto descriptor = usb::describe(device.m_state->device);
      if (descriptor && descriptor->vendor == vendor_id && descriptor->product == product_id)
        return std::move(device);
    }
    return fail(Status::NotFound, "there is no USB device {:04x}:{:04x}", vendor_id, product_id);
  }

  auto Context::find_device_by_name(StringView manufacturer, StringView product) const -> Result<Device>
  {
    Vec<Device> devices = AU_TRY(list_devices());
    for (Device &device : devices)
    {
      const auto info = device.read_info();
      if (info && has(info->manufacturer, manufacturer) && has(info->product, product))
        return std::move(device);
    }
    return fail(Status::NotFound,
                "there is no USB device with '{}' in its manufacturer and '{}' in its product, or it cannot be opened",
                manufacturer, product);
  }
} // namespace iausb
