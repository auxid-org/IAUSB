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

#include <auxid/macros.hpp>

/**
 * @file iausb.cppm
 * @brief IAUSB module interface — public USB library API.
 *
 * @module iausb
 *
 * IAUSB wraps libusb with a memory-safe C++20 module API. Import this module with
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
  struct ContextState;
  struct DeviceState;
  struct ConnectionState;
} // namespace iausb

export namespace iausb
{
  using namespace au;

  /**
   * @brief Descriptive metadata for a USB device.
   */
  struct DeviceInfo
  {
    String product;       ///< Product name string from the device descriptor.
    String manufacturer;  ///< Manufacturer name string from the device descriptor.
    String serial_number; ///< Serial number string from the device descriptor.

    u8 bus_number{};  ///< USB bus number assigned by the host.
    u8 address{};     ///< Device address on the bus.
    u16 vendor_id{};  ///< USB vendor ID (idVendor).
    u16 product_id{}; ///< USB product ID (idProduct).
  };

  /** @cond INTERNAL */
  struct AU_SEND("its state only has a libusb context, which has its own locks") Context_T
  {
    Context_T();
    Context_T(const Context_T &) = delete;
    auto operator=(const Context_T &) -> Context_T & = delete;
    ~Context_T();
    std::unique_ptr<ContextState> state;
    AU_INVARIANT(state != nullptr);
  };

  struct AU_SEND("its state only has a libusb device, which has its own locks") Device_T
  {
    Device_T();
    Device_T(const Device_T &) = delete;
    auto operator=(const Device_T &) -> Device_T & = delete;
    ~Device_T();
    std::unique_ptr<DeviceState> state;
    AU_INVARIANT(state != nullptr);
  };

  struct AU_SEND("its state only has an open libusb device, which has its own locks") Connection_T
  {
    Connection_T();
    Connection_T(const Connection_T &) = delete;
    auto operator=(const Connection_T &) -> Connection_T & = delete;
    ~Connection_T();
    std::unique_ptr<ConnectionState> state;
    AU_INVARIANT(state != nullptr);
  };

  /** @endcond */

  /** @brief A running libusb. It ends with the last of the context and its devices and connections. */
  using Context = Box<Context_T>;
  /** @brief A device that is attached, or was. */
  using Device = Box<Device_T>;
  /** @brief An open device with a claimed interface. */
  using Connection = Box<Connection_T>;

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
   * @brief Finds the first device whose manufacturer and product have these texts in their names.
   *
   * An empty text matches any name. Upper and lower case differ. Devices that cannot be opened have no names, so they
   * only match two empty texts.
   *
   * @param ctx Active USB context.
   * @param manufacturer Part of the name of the manufacturer, such as "Altera".
   * @param product Part of the name of the product, such as "USB-Blaster".
   * @return The first matching device, or an error if none is found.
   */
  auto find_device(Context &ctx, StringView manufacturer, StringView product) -> Result<Device>;

  /**
   * @brief Finds the first device with this vendor and product ID. It does not have to be opened for that.
   */
  auto find_device(Context &ctx, u16 vendor_id, u16 product_id) -> Result<Device>;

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
   * If a kernel driver is active on the interface, it is detached before claiming, and gets it back afterwards.
   *
   * @param device Device to open.
   * @param interface Interface number to claim, up to 255.
   * @return An owning connection handle on success.
   */
  auto open_device(const Device &device, u16 interface) -> Result<Connection>;

  /**
   * @brief Performs a bulk write to an endpoint.
   *
   * @param connection Open device connection.
   * @param endpoint Bulk OUT endpoint address (including direction bit).
   * @param data Bytes to transfer.
   * @param timeout Transfer timeout in milliseconds. 0 waits for ever.
   * @return Success when the full buffer is transferred. The error says how much was.
   */
  auto write(Connection &connection, u16 endpoint, Span<const u8> data, i32 timeout = 1000) -> Result<void>;

  /**
   * @brief Performs a bulk read from an endpoint.
   *
   * @param connection Open device connection.
   * @param endpoint Bulk IN endpoint address (including direction bit).
   * @param max_length Maximum number of bytes to read.
   * @param timeout Transfer timeout in milliseconds. 0 waits for ever.
   * @return The bytes that came. If only a part came in time, that part.
   */
  auto read(Connection &connection, u16 endpoint, i32 max_length, i32 timeout = 1000) -> Result<Vec<u8>>;
} // namespace iausb
