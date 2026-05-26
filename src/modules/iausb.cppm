// IAUSB: USB Library for C++
//
// Copyright (C) 2026 I-A-S (ias@iasoft.dev)
// Copyright (C) 2026 IASoft (PVT) LTD (contact@iasoft.dev)
//
// This source code is licensed under the PolyForm Noncommercial License 1.0.0.
// A copy of this license is included in the LICENSE file at the root of this project,
// and is also available at <https://polyformproject.org/licenses/noncommercial/1.0.0>.

module;

#include <utility>

#include <auxid/macros.hpp>

#include <libusb.h>

export module iausb;

export import auxid;

namespace iausb
{
  using namespace au;
  using namespace au::memory;

  struct Context_T
  {
    libusb_context *libusb_ctx{};

    auto initialize() -> Result<void>;
  };

  struct Device_T
  {
    libusb_device *libusb_device{};
  };

  struct Connection_T
  {
    u16 interface{};
    libusb_device_handle *libusb_handle{};
  };
} // namespace iausb

export namespace iausb
{
  using namespace au;
  using namespace au::memory;

  auto __internal_destory_context(HeapAllocator *allocator, Context_T *context) -> void;
  auto __internal_destory_device(HeapAllocator *allocator, Device_T *device) -> void;
  auto __internal_destory_connection(HeapAllocator *allocator, Connection_T *connection) -> void;

  template<AllocatorType Allocator = HeapAllocator>
  struct Deleter_Context_T
  {
    AUXID_NO_UNIQUE_ADDRESS Allocator m_alloc{};

    constexpr Deleter_Context_T() noexcept = default;

    constexpr explicit Deleter_Context_T(Allocator alloc) noexcept : m_alloc(std::move(alloc))
    {
    }

    auto operator()(Context_T *ptr) const noexcept -> void
    {
      __internal_destory_context(const_cast<Allocator *>(&m_alloc), ptr);
    }
  };

  template<AllocatorType Allocator = HeapAllocator>
  struct Deleter_Device_T
  {
    AUXID_NO_UNIQUE_ADDRESS Allocator m_alloc{};

    constexpr Deleter_Device_T() noexcept = default;

    constexpr explicit Deleter_Device_T(Allocator alloc) noexcept : m_alloc(std::move(alloc))
    {
    }

    auto operator()(Device_T *ptr) const noexcept -> void
    {
      __internal_destory_device(const_cast<Allocator *>(&m_alloc), ptr);
    }
  };

  template<AllocatorType Allocator = HeapAllocator>
  struct Deleter_Connection_T
  {
    AUXID_NO_UNIQUE_ADDRESS Allocator m_alloc{};

    constexpr Deleter_Connection_T() noexcept = default;

    constexpr explicit Deleter_Connection_T(Allocator alloc) noexcept : m_alloc(std::move(alloc))
    {
    }

    auto operator()(Connection_T *ptr) const noexcept -> void
    {
      __internal_destory_connection(const_cast<Allocator *>(&m_alloc), ptr);
    }
  };

  struct DeviceInfo
  {
    String product;
    String manufacturer;
    String serial_number;

    u8 bus_number;
    u8 address;
    u16 vendor_id;
    u16 product_id;
  };

  using Context = Box<Context_T, Deleter_Context_T<HeapAllocator>>;
  using Device = Box<Device_T, Deleter_Device_T<HeapAllocator>>;
  using Connection = Box<Connection_T, Deleter_Connection_T<HeapAllocator>>;

  auto create_context() -> Result<Context>;

  auto list_devices(Context &ctx) -> Result<Vec<Device>>;
  auto find_device(Context &ctx, const String &manufacturer_regex_pattern, const String &product_regex_pattern)
      -> Result<Device>;

  auto get_device_info(const Device &device) -> Result<DeviceInfo>;

  auto open_device(const Device &device, u16 interface) -> Result<Connection>;

  auto write(Connection &connection, u16 endpoint, Span<const u8> data, i32 timeout = 1000) -> Result<void>;
  auto read(Connection &connection, u16 endpoint, i32 max_length, i32 timeout = 1000) -> Result<Vec<u8>>;
} // namespace iausb
