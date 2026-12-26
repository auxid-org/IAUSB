// IAUSB: USB Library for C++
//
// Copyright (C) 2026 I-A-S (ias@iasoft.dev)
// Copyright (C) 2026 IASoft (PVT) LTD (contact@iasoft.dev)
//
// This source code is licensed under the Apache License, Version 2.0.
// A copy of this license is included in the LICENSE file at the root of this project,
// and is also available at <https://www.apache.org/licenses/LICENSE-2.0>.

module;

#include <auxid/macros.hpp>

/**
 * @file iausb.cppm
 * @brief IAUSB module interface: finding USB devices, and bulk transfers.
 *
 * @module iausb
 *
 * A Context lists the devices, a Device opens a Connection, and a Connection reads and writes. Each of them keeps
 * libusb running, so they can be destroyed in any order.
 *
 * Every error has a number that means the same in all packages of auxid-org: see au::Status and Error::status().
 */

export module iausb;

export import auxid;

export namespace iausb
{
  using namespace au;

  /**
   * @brief What a device says about itself.
   *
   * The texts are empty if the device has none, or if this program may not open it.
   */
  struct DeviceInfo
  {
    String product;
    String manufacturer;
    String serial_number;

    u8 bus_number{};
    u8 address{}; ///< Its address on the bus. It gets another one each time that it is plugged in.
    u16 vendor_id{};
    u16 product_id{};
  };

  /**
   * @brief An open device with a claimed interface.
   *
   * The end of the connection releases the interface and closes the device. For one thread at a time.
   */
  class AU_SEND("its state only has an open libusb device, which has its own locks") Connection
  {
public:
    Connection(const Connection &) = delete;
    auto operator=(const Connection &) -> Connection & = delete;
    Connection(Connection &&other) noexcept;
    auto operator=(Connection &&other) noexcept -> Connection &;
    ~Connection();

    /**
     * @brief Sends all of @p data in a bulk transfer.
     *
     * @param endpoint A bulk OUT endpoint, such as 0x02.
     * @param timeout_ms 0 waits for ever.
     * @return An error if not everything was sent. Its text says how much was.
     */
    [[nodiscard]] auto write(u8 endpoint, Span<const u8> data, u32 timeout_ms = 1000) -> Result<void>;

    /**
     * @brief Receives up to @p max_size bytes in a bulk transfer.
     *
     * @param endpoint A bulk IN endpoint, such as 0x81.
     * @param timeout_ms 0 waits for ever.
     * @return The bytes that came, also if the time was over before there were as many as asked for.
     */
    [[nodiscard]] auto read(u8 endpoint, u32 max_size, u32 timeout_ms = 1000) -> Result<Vec<u8>>;

    /** @brief As read(), into memory that is there already. Returns how many bytes came. */
    [[nodiscard]] auto read_into(u8 endpoint, Span<u8> buffer, u32 timeout_ms = 1000) -> Result<usize>;

private:
    friend class Device;
    struct State;
    explicit Connection(State state);

    Box<State> m_state;
    AU_INVARIANT(m_state != nullptr);
  };

  /**
   * @brief A device that is attached, or was when it was found.
   */
  class AU_SEND("its state only has a libusb device, which has its own locks") Device
  {
public:
    Device(const Device &) = delete;
    auto operator=(const Device &) -> Device & = delete;
    Device(Device &&other) noexcept;
    auto operator=(Device &&other) noexcept -> Device &;
    ~Device();

    /** @brief Asks the device about itself. It is opened for a moment to read its texts. */
    [[nodiscard]] auto read_info() const -> Result<DeviceInfo>;

    /**
     * @brief Opens the device and claims an interface, such as 0.
     *
     * If a driver of the system uses the interface, it is out of the way until the connection ends. Only Linux can do
     * that. This program may need more rights: the error is then Status::PermissionDenied.
     */
    [[nodiscard]] auto open_connection(u8 interface_number) const -> Result<Connection>;

private:
    friend class Context;
    struct State;
    explicit Device(State state);

    Box<State> m_state;
    AU_INVARIANT(m_state != nullptr);
  };

  /**
   * @brief A running libusb, which knows the devices.
   */
  class AU_SEND("its state only has a libusb context, which has its own locks") Context
  {
public:
    [[nodiscard]] static auto create() -> Result<Context>;

    Context(const Context &) = delete;
    auto operator=(const Context &) -> Context & = delete;
    Context(Context &&other) noexcept;
    auto operator=(Context &&other) noexcept -> Context &;
    ~Context();

    /** @brief Every device that is attached now. */
    [[nodiscard]] auto list_devices() const -> Result<Vec<Device>>;

    /**
     * @brief The first device with these IDs, also if this program may not open it.
     *
     * The error is Status::NotFound if there is none.
     */
    [[nodiscard]] auto find_device(u16 vendor_id, u16 product_id) const -> Result<Device>;

    /**
     * @brief The first device with these texts in the names of its manufacturer and of its product.
     *
     * An empty text matches every name, and upper and lower case differ. A device that this program may not open has no
     * names. The error is Status::NotFound if there is none.
     */
    [[nodiscard]] auto find_device_by_name(StringView manufacturer, StringView product) const -> Result<Device>;

private:
    struct State;
    explicit Context(State state);

    Box<State> m_state;
    AU_INVARIANT(m_state != nullptr);
  };
} // namespace iausb
