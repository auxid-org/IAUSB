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

/**
 * @file iausb.cppm
 * @brief IAUSB module interface — public USB library API.
 *
 * @module iausb
 *
 * IAUSB wraps libusb with a memory-safe C++23 module API. Import this module with
 * `import iausb;` and use the free functions in the `iausb` namespace to manage USB
 * contexts, discover devices, open connections, and perform bulk transfers.
 *
 * All operations return `au::Result` values instead of throwing exceptions.
 * Resource ownership is managed through `Box` aliases (`Context`, `Device`, `Connection`).
 */

export module iausb;

export import auxid;

namespace iausb
{
  using namespace au;
  using namespace au::memory;

  /** @cond INTERNAL */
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
  /** @endcond */
} // namespace iausb

export namespace iausb
{
  using namespace au;
  using namespace au::memory;

  /** @cond INTERNAL */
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
  /** @endcond */

  /**
   * @brief Descriptive metadata for a USB device.
   */
  struct DeviceInfo
  {
    String product;        ///< Product name string from the device descriptor.
    String manufacturer;   ///< Manufacturer name string from the device descriptor.
    String serial_number;  ///< Serial number string from the device descriptor.

    u8 bus_number;   ///< USB bus number assigned by the host.
    u8 address;      ///< Device address on the bus.
    u16 vendor_id;   ///< USB vendor ID (idVendor).
    u16 product_id;  ///< USB product ID (idProduct).
  };

  /** @brief RAII libusb context handle. */
  using Context = Box<Context_T, Deleter_Context_T<HeapAllocator>>;
  /** @brief RAII libusb device reference. */
  using Device = Box<Device_T, Deleter_Device_T<HeapAllocator>>;
  /** @brief RAII open device handle with a claimed interface. */
  using Connection = Box<Connection_T, Deleter_Connection_T<HeapAllocator>>;

  /**
   * @brief Creates and initializes a libusb context.
   *
   * @return A owning context handle on success, or an error if libusb initialization fails.
   */
  auto create_context() -> Result<Context>;

  /**
   * @brief Lists all USB devices currently attached to the system.
   *
   * @param ctx Active USB context.
   * @return A vector of device handles, one per attached device.
   */
  auto list_devices(Context &ctx) -> Result<Vec<Device>>;

  /**
   * @brief Finds the first device matching manufacturer and product regex patterns.
   *
   * An empty pattern matches any value for that field. Both patterns must match for a
   * device to be selected.
   *
   * @param ctx Active USB context.
   * @param manufacturer_regex_pattern ECMAScript regex matched against the manufacturer string.
   * @param product_regex_pattern ECMAScript regex matched against the product string.
   * @return The first matching device, or an error if none is found.
   */
  auto find_device(Context &ctx, const String &manufacturer_regex_pattern, const String &product_regex_pattern)
      -> Result<Device>;

  /**
   * @brief Reads descriptive metadata from a device.
   *
   * String descriptors are read by briefly opening the device. Devices that cannot be
   * opened still return bus, address, vendor, and product IDs.
   *
   * @param device Device to query.
   * @return Populated DeviceInfo on success.
   */
  auto get_device_info(const Device &device) -> Result<DeviceInfo>;

  /**
   * @brief Opens a device and claims the given interface.
   *
   * If a kernel driver is active on the interface, it is detached before claiming.
   *
   * @param device Device to open.
   * @param interface Interface number to claim.
   * @return An owning connection handle on success.
   */
  auto open_device(const Device &device, u16 interface) -> Result<Connection>;

  /**
   * @brief Performs a bulk write to an endpoint.
   *
   * @param connection Open device connection.
   * @param endpoint Bulk OUT endpoint address (including direction bit).
   * @param data Bytes to transfer.
   * @param timeout Transfer timeout in milliseconds.
   * @return Success when the full buffer is transferred.
   */
  auto write(Connection &connection, u16 endpoint, Span<const u8> data, i32 timeout = 1000) -> Result<void>;

  /**
   * @brief Performs a bulk read from an endpoint.
   *
   * @param connection Open device connection.
   * @param endpoint Bulk IN endpoint address (including direction bit).
   * @param max_length Maximum number of bytes to read.
   * @param timeout Transfer timeout in milliseconds.
   * @return A vector containing the bytes actually received.
   */
  auto read(Connection &connection, u16 endpoint, i32 max_length, i32 timeout = 1000) -> Result<Vec<u8>>;
} // namespace iausb

