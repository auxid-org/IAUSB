// IAUSB: USB Library for C++
//
// Copyright (C) 2026 I-A-S (ias@iasoft.dev)
// Copyright (C) 2026 IASoft (PVT) LTD (contact@iasoft.dev)
//
// This source code is licensed under the Apache License, Version 2.0.
// A copy of this license is included in the LICENSE file at the root of this project,
// and is also available at <https://www.apache.org/licenses/LICENSE-2.0>.

/**
 * @file iausb.hpp
 * @brief The C++ wrapper of iausb.h, for compilers that cannot `import iausb;`. Header-only, C++17.
 *
 * It has the names and the shape of the C++ API, and adds nothing: the comments of iausb.h say what each function does.
 * One file must use either this header or the module.
 */

#pragma once

#include <iausb/iausb.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace iausb
{
  /** @brief Numbers that mean the same in all libraries of auxid-org. New ones may come. */
  enum class Status : std::int32_t
  {
    Ok = IAUSB_STATUS_OK,
    InvalidArgument = IAUSB_STATUS_INVALID_ARGUMENT,
    OutOfMemory = IAUSB_STATUS_OUT_OF_MEMORY,
    IoError = IAUSB_STATUS_IO_ERROR,
    Unsupported = IAUSB_STATUS_UNSUPPORTED,
    ParseError = IAUSB_STATUS_PARSE_ERROR,
    LimitExceeded = IAUSB_STATUS_LIMIT_EXCEEDED,
    ValidationFailed = IAUSB_STATUS_VALIDATION_FAILED,
    Cancelled = IAUSB_STATUS_CANCELLED,
    Internal = IAUSB_STATUS_INTERNAL,
    NotFound = IAUSB_STATUS_NOT_FOUND,
    Timeout = IAUSB_STATUS_TIMEOUT,
    Closed = IAUSB_STATUS_CLOSED,
    PermissionDenied = IAUSB_STATUS_PERMISSION_DENIED,
    AlreadyExists = IAUSB_STATUS_ALREADY_EXISTS,
    InvalidState = IAUSB_STATUS_INVALID_STATE,
    Failed = IAUSB_STATUS_FAILED,
  };

  /** @brief What went wrong. */
  class Error
  {
public:
    Error(Status status, std::string message) : m_status(status), m_message(std::move(message))
    {
    }

    [[nodiscard]] auto status() const noexcept -> Status
    {
      return m_status;
    }

    /** @brief Such as "not_found: there is no USB device 09fb:6001". */
    [[nodiscard]] auto describe() const -> std::string
    {
      return std::string(iausb_status_name(static_cast<IausbStatus>(m_status))) + ": " + m_message;
    }

private:
    Status m_status;
    std::string m_message;
  };

  /** @brief A value or an error, with the names of au::Result. Taking what is not there ends the program. */
  template<typename T> class [[nodiscard]] Result
  {
    using Value = std::conditional_t<std::is_void_v<T>, std::monostate, T>;

public:
    Result(Value value) : m_state(std::in_place_index<0>, std::move(value))
    {
    }

    Result(Error error) : m_state(std::in_place_index<1>, std::move(error))
    {
    }

    [[nodiscard]] auto is_ok() const noexcept -> bool
    {
      return m_state.index() == 0;
    }

    [[nodiscard]] auto is_err() const noexcept -> bool
    {
      return m_state.index() != 0;
    }

    explicit operator bool() const noexcept
    {
      return is_ok();
    }

    /** @brief Moves the value out. */
    auto unwrap() && -> Value
    {
      if (is_err())
        stop("unwrap() of an error");
      return std::move(*std::get_if<0>(&m_state));
    }

    [[nodiscard]] auto unwrap_err() const & -> const Error &
    {
      if (is_ok())
        stop("unwrap_err() of a value");
      return *std::get_if<1>(&m_state);
    }

private:
    [[noreturn]] static auto stop(const char *why) -> void
    {
      std::fprintf(stderr, "iausb: %s\n", why);
      std::abort();
    }

    std::variant<Value, Error> m_state;
  };

  namespace detail
  {
    template<auto Free> struct Destroy
    {
      template<typename T> auto operator()(T *handle) const noexcept -> void
      {
        Free(handle);
      }
    };

    template<typename T, auto Free> using Handle = std::unique_ptr<T, Destroy<Free>>;

    inline auto to_string(IausbText text) -> std::string
    {
      return std::string(text.data, static_cast<std::size_t>(text.size));
    }

    inline auto take(IausbStatus status, IausbError *error) -> Error
    {
      const Handle<IausbError, iausb_error_destroy> owner(error);
      return Error(static_cast<Status>(status), to_string(iausb_error_get_message(error)));
    }

    inline auto too_large() -> Error
    {
      return Error(Status::LimitExceeded, "a transfer has at most 4 GB");
    }
  } // namespace detail

  struct DeviceInfo
  {
    std::string product;
    std::string manufacturer;
    std::string serial_number;
    std::uint8_t bus_number{};
    std::uint8_t address{};
    std::uint16_t vendor_id{};
    std::uint16_t product_id{};
  };

  /** @brief An open device with a claimed interface. Its end releases both. */
  class Connection
  {
public:
    [[nodiscard]] auto write(std::uint8_t endpoint, const void *data, std::size_t size, std::uint32_t timeout_ms = 1000)
        -> Result<void>
    {
      if (size > UINT32_MAX)
        return detail::too_large();
      IausbError *error = nullptr;
      const IausbStatus status =
          iausb_connection_write(m_handle.get(), endpoint, data, static_cast<std::uint32_t>(size), timeout_ms, &error);
      if (status != IAUSB_STATUS_OK)
        return detail::take(status, error);
      return std::monostate{};
    }

    [[nodiscard]] auto read(std::uint8_t endpoint, std::uint32_t max_size, std::uint32_t timeout_ms = 1000)
        -> Result<std::vector<std::uint8_t>>
    {
      std::vector<std::uint8_t> data(max_size);
      auto size = read_into(endpoint, data.data(), data.size(), timeout_ms);
      if (size.is_err())
        return size.unwrap_err();
      data.resize(std::move(size).unwrap());
      return data;
    }

    [[nodiscard]] auto read_into(std::uint8_t endpoint, void *buffer, std::size_t size, std::uint32_t timeout_ms = 1000)
        -> Result<std::size_t>
    {
      if (size > UINT32_MAX)
        return detail::too_large();
      std::uint32_t got = 0;
      IausbError *error = nullptr;
      const IausbStatus status = iausb_connection_read(m_handle.get(), endpoint, buffer,
                                                       static_cast<std::uint32_t>(size), timeout_ms, &got, &error);
      if (status != IAUSB_STATUS_OK)
        return detail::take(status, error);
      return static_cast<std::size_t>(got);
    }

private:
    friend class Device;

    explicit Connection(IausbConnection *handle) : m_handle(handle)
    {
    }

    detail::Handle<IausbConnection, iausb_connection_destroy> m_handle;
  };

  /** @brief A device that is attached, or was when it was found. */
  class Device
  {
public:
    [[nodiscard]] auto read_info() const -> Result<DeviceInfo>
    {
      IausbDeviceInfo *made = nullptr;
      IausbError *error = nullptr;
      if (const IausbStatus status = iausb_device_read_info(native(), &made, &error); status != IAUSB_STATUS_OK)
        return detail::take(status, error);
      const detail::Handle<IausbDeviceInfo, iausb_device_info_destroy> info(made);
      DeviceInfo out;
      out.product = detail::to_string(iausb_device_info_get_product(made));
      out.manufacturer = detail::to_string(iausb_device_info_get_manufacturer(made));
      out.serial_number = detail::to_string(iausb_device_info_get_serial_number(made));
      out.bus_number = iausb_device_info_get_bus_number(made);
      out.address = iausb_device_info_get_address(made);
      out.vendor_id = iausb_device_info_get_vendor_id(made);
      out.product_id = iausb_device_info_get_product_id(made);
      return out;
    }

    [[nodiscard]] auto open_connection(std::uint8_t interface_number) const -> Result<Connection>
    {
      IausbConnection *made = nullptr;
      IausbError *error = nullptr;
      const IausbStatus status = iausb_device_open_connection(native(), interface_number, &made, &error);
      if (status != IAUSB_STATUS_OK)
        return detail::take(status, error);
      return Connection(made);
    }

private:
    friend class Context;

    explicit Device(IausbDevice *handle) : m_handle(handle, iausb_device_destroy)
    {
    }

    // A device of a list belongs to the list, which stays as long as one of its devices.
    Device(std::shared_ptr<IausbDeviceList> list, std::uint32_t index)
        : m_handle(list, const_cast<IausbDevice *>(iausb_device_list_get_device(list.get(), index)))
    {
    }

    [[nodiscard]] auto native() const noexcept -> const IausbDevice *
    {
      return m_handle.get();
    }

    std::shared_ptr<IausbDevice> m_handle;

public:
    Device(const Device &) = delete;
    auto operator=(const Device &) -> Device & = delete;
    Device(Device &&) noexcept = default;
    auto operator=(Device &&) noexcept -> Device & = default;
    ~Device() = default;
  };

  /** @brief A running libusb, which knows the devices. */
  class Context
  {
public:
    [[nodiscard]] static auto create() -> Result<Context>
    {
      IausbContext *made = nullptr;
      IausbError *error = nullptr;
      if (const IausbStatus status = iausb_context_create(&made, &error); status != IAUSB_STATUS_OK)
        return detail::take(status, error);
      return Context(made);
    }

    [[nodiscard]] auto list_devices() const -> Result<std::vector<Device>>
    {
      IausbDeviceList *made = nullptr;
      IausbError *error = nullptr;
      if (const IausbStatus status = iausb_context_list_devices(m_handle.get(), &made, &error);
          status != IAUSB_STATUS_OK)
        return detail::take(status, error);
      const std::shared_ptr<IausbDeviceList> list(made, iausb_device_list_destroy);
      const std::uint32_t count = iausb_device_list_get_count(made);
      std::vector<Device> devices;
      devices.reserve(count);
      for (std::uint32_t i = 0; i < count; ++i)
        devices.push_back(Device(list, i));
      return devices;
    }

    [[nodiscard]] auto find_device(std::uint16_t vendor_id, std::uint16_t product_id) const -> Result<Device>
    {
      IausbDevice *made = nullptr;
      IausbError *error = nullptr;
      const IausbStatus status = iausb_context_find_device(m_handle.get(), vendor_id, product_id, &made, &error);
      if (status != IAUSB_STATUS_OK)
        return detail::take(status, error);
      return Device(made);
    }

    [[nodiscard]] auto find_device_by_name(const std::string &manufacturer, const std::string &product) const
        -> Result<Device>
    {
      IausbDevice *made = nullptr;
      IausbError *error = nullptr;
      const IausbStatus status =
          iausb_context_find_device_by_name(m_handle.get(), manufacturer.c_str(), product.c_str(), &made, &error);
      if (status != IAUSB_STATUS_OK)
        return detail::take(status, error);
      return Device(made);
    }

private:
    explicit Context(IausbContext *handle) : m_handle(handle)
    {
    }

    detail::Handle<IausbContext, iausb_context_destroy> m_handle;
  };
} // namespace iausb
