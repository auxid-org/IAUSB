// IAUSB: USB Library for C++
//
// Copyright (C) 2026 I-A-S (ias@iasoft.dev)
// Copyright (C) 2026 IASoft (PVT) LTD (contact@iasoft.dev)
//
// This source code is licensed under the Apache License, Version 2.0.
// A copy of this license is included in the LICENSE file at the root of this project,
// and is also available at <https://www.apache.org/licenses/LICENSE-2.0>.

// Every call to libusb. These functions are trusted: they pass whole spans, own what the library makes, and turn its
// answers into values. What to do with the answers is decided in Strict code.

module;

#include <auxid/macros.hpp>

#include <array>
#include <climits>
#include <utility>

#include <libusb.h>

module iausb:usb;

import auxid;

AU_PROFILE(trusted, "every function here is a small wrapper of one step of libusb, and says why it is right");

namespace iausb::usb
{
  using namespace au;

  // Owns something that the library made, and frees it once. `Kind` says what, so that the code that uses a handle
  // never names a type of the library.
  template<typename Kind>
  class AU_TRUSTED("the pointer is null, or this object is its only owner") AU_SEND("libusb has its own locks")
      AU_SYNC("libusb has its own locks") Handle
  {
public:
    using Native = typename Kind::Native;

    Handle() = default;
    Handle(const Handle &) = delete;
    auto operator=(const Handle &) -> Handle & = delete;

    AU_NEEDS_TRUSTED("nothing else owns it") explicit Handle(Native *owned) noexcept : m_owned(owned)
    {
    }

    Handle(Handle &&other) noexcept : m_owned(std::exchange(other.m_owned, nullptr))
    {
    }

    auto operator=(Handle &&other) noexcept -> Handle &
    {
      std::swap(m_owned, other.m_owned);
      return *this;
    }

    ~Handle()
    {
      if (m_owned != nullptr)
        Kind::free(m_owned);
    }

    [[nodiscard]] explicit operator bool() const noexcept
    {
      return m_owned != nullptr;
    }

    [[nodiscard]] auto get() const noexcept -> Native *
    {
      return m_owned;
    }

private:
    Native *m_owned{};
  };

  struct ContextKind
  {
    using Native = libusb_context;

    AU_NEEDS_TRUSTED("the caller owns p, and everything that came from it is gone")

    static auto free(Native *p) noexcept -> void
    {
      libusb_exit(p);
    }
  };

  struct DeviceKind
  {
    using Native = libusb_device;

    AU_NEEDS_TRUSTED("the caller owns one reference to p") static auto free(Native *p) noexcept -> void
    {
      libusb_unref_device(p);
    }
  };

  struct OpenKind
  {
    using Native = libusb_device_handle;

    AU_NEEDS_TRUSTED("the caller owns p, and has released its interfaces") static auto free(Native *p) noexcept -> void
    {
      libusb_close(p);
    }
  };

  using ContextPtr = Handle<ContextKind>;
  using DevicePtr = Handle<DeviceKind>;
  using OpenPtr = Handle<OpenKind>;

  // What the device says about itself. The texts are numbers, to ask for when it is open.
  struct Descriptor
  {
    u8 bus{};
    u8 address{};
    u16 vendor{};
    u16 product{};
    u8 manufacturer_text{};
    u8 product_text{};
    u8 serial_text{};
  };

  struct Transferred
  {
    usize size{};
    i32 code{}; // 0 if all went well.
    bool timed_out{};
  };

  AU_TRUSTED("the names are constants") inline auto name_of(i32 code) -> StringView AU_IN(static)
  {
    return {libusb_error_name(code)};
  }

  // What a caller can do something about. The text has the name that libusb gives it.
  inline auto status_of(i32 code) -> Status
  {
    switch (code)
    {
    case LIBUSB_ERROR_INVALID_PARAM:
      return Status::InvalidArgument;
    case LIBUSB_ERROR_ACCESS:
      return Status::PermissionDenied;
    case LIBUSB_ERROR_NO_DEVICE:
      return Status::Closed;
    case LIBUSB_ERROR_NOT_FOUND:
      return Status::NotFound;
    case LIBUSB_ERROR_BUSY:
      return Status::InvalidState;
    case LIBUSB_ERROR_TIMEOUT:
      return Status::Timeout;
    case LIBUSB_ERROR_NO_MEM:
      return Status::OutOfMemory;
    case LIBUSB_ERROR_NOT_SUPPORTED:
      return Status::Unsupported;
    default:
      return Status::IoError;
    }
  }

  AU_TRUSTED("the context is owned from the moment that it exists") inline auto init() -> Result<ContextPtr>
  {
    libusb_context *made = nullptr;
    if (const int code = libusb_init_context(&made, nullptr, 0); code != 0)
      return fail(status_of(code), "libusb cannot start: {}", name_of(code));
    return ContextPtr(made);
  }

  AU_TRUSTED("each device keeps the reference that it has in the list, and only the list is freed")

  inline auto list(const ContextPtr &context) -> Result<Vec<DevicePtr>>
  {
    if (!context)
      return fail(Status::InvalidState, "the USB context is empty");
    libusb_device **all = nullptr;
    const ssize_t count = libusb_get_device_list(context.get(), &all);
    if (count < 0)
      return fail(status_of(static_cast<i32>(count)), "libusb cannot list the devices: {}",
                  name_of(static_cast<i32>(count)));
    Vec<DevicePtr> devices;
    devices.reserve(static_cast<usize>(count));
    for (ssize_t i = 0; i < count; ++i)
      devices.push_back(DevicePtr(all[i]));
    libusb_free_device_list(all, 0);
    return devices;
  }

  AU_TRUSTED("checks that there is a device") inline auto describe(const DevicePtr &device) -> Result<Descriptor>
  {
    if (!device)
      return fail(Status::InvalidState, "the USB device is empty");
    libusb_device_descriptor d{};
    if (const int code = libusb_get_device_descriptor(device.get(), &d); code != 0)
      return fail(status_of(code), "libusb cannot read the device descriptor: {}", name_of(code));
    return Descriptor{
        .bus = libusb_get_bus_number(device.get()),
        .address = libusb_get_device_address(device.get()),
        .vendor = d.idVendor,
        .product = d.idProduct,
        .manufacturer_text = d.iManufacturer,
        .product_text = d.iProduct,
        .serial_text = d.iSerialNumber,
    };
  }

  AU_TRUSTED("checks that there is a device, and the handle is owned from the moment that it exists")

  inline auto open(const DevicePtr &device) -> Result<OpenPtr>
  {
    if (!device)
      return fail(Status::InvalidState, "the USB device is empty");
    libusb_device_handle *made = nullptr;
    if (const int code = libusb_open(device.get(), &made); code != 0)
      return fail(status_of(code), "libusb cannot open the device: {}", name_of(code));
    return OpenPtr(made);
  }

  // Empty if the device has no such text, or does not tell.
  AU_TRUSTED("checks that it is open, and the buffer goes with its size")

  inline auto text(const OpenPtr &open, u8 number) -> String
  {
    std::array<unsigned char, 256> buffer{};
    if (!open || number == 0)
      return {};
    const int size =
        libusb_get_string_descriptor_ascii(open.get(), number, buffer.data(), static_cast<int>(buffer.size()));
    if (size <= 0)
      return {};
    return String(reinterpret_cast<const char *>(buffer.data()), static_cast<usize>(size));
  }

  // The driver of the system is out of the way until the interface is released.
  AU_TRUSTED("checks that it is open") inline auto claim(const OpenPtr &open, u8 interface) -> Result<void>
  {
    if (!open)
      return fail(Status::InvalidState, "the USB device is not open");
    // Only Linux has this. Elsewhere, claiming says if it is a problem.
    libusb_set_auto_detach_kernel_driver(open.get(), 1);
    if (const int code = libusb_claim_interface(open.get(), interface); code != 0)
      return fail(status_of(code), "libusb cannot claim interface {}: {}", static_cast<u32>(interface), name_of(code));
    return {};
  }

  AU_TRUSTED("checks that it is open. Releasing what was not claimed only gives an error")

  inline auto release(const OpenPtr &open, u8 interface) -> void
  {
    if (open)
      libusb_release_interface(open.get(), interface);
  }

  // At most INT_MAX bytes. The caller sees how many it were.
  AU_TRUSTED("checks that it is open and that the address is for this direction, and libusb only reads the data then")

  inline auto send(const OpenPtr &open, u8 endpoint, Span<const u8> data, u32 timeout_ms) -> Result<Transferred>
  {
    if (!open)
      return fail(Status::InvalidState, "the USB device is not open");
    if ((endpoint & LIBUSB_ENDPOINT_IN) != 0)
      return fail(Status::InvalidArgument, "endpoint {:#04x} only sends to the computer", endpoint);
    const int size = data.size() > INT_MAX ? INT_MAX : static_cast<int>(data.size());
    int done = 0;
    const int code = libusb_bulk_transfer(open.get(), endpoint, const_cast<u8 *>(data.data()), size, &done, timeout_ms);
    return Transferred{static_cast<usize>(done > 0 ? done : 0), code, code == LIBUSB_ERROR_TIMEOUT};
  }

  AU_TRUSTED("checks that it is open and that the address is for this direction, and the buffer goes with its size")

  inline auto receive(const OpenPtr &open, u8 endpoint, Span<u8> into, u32 timeout_ms) -> Result<Transferred>
  {
    if (!open)
      return fail(Status::InvalidState, "the USB device is not open");
    if ((endpoint & LIBUSB_ENDPOINT_IN) == 0)
      return fail(Status::InvalidArgument, "endpoint {:#04x} only receives from the computer", endpoint);
    const int size = into.size() > INT_MAX ? INT_MAX : static_cast<int>(into.size());
    int done = 0;
    const int code = libusb_bulk_transfer(open.get(), endpoint, into.data(), size, &done, timeout_ms);
    return Transferred{static_cast<usize>(done > 0 ? done : 0), code, code == LIBUSB_ERROR_TIMEOUT};
  }
} // namespace iausb::usb
