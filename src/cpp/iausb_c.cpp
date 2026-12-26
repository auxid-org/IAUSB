// IAUSB: USB Library for C++
//
// Copyright (C) 2026 I-A-S (ias@iasoft.dev)
// Copyright (C) 2026 IASoft (PVT) LTD (contact@iasoft.dev)
//
// This source code is licensed under the Apache License, Version 2.0.
// A copy of this license is included in the LICENSE file at the root of this project,
// and is also available at <https://www.apache.org/licenses/LICENSE-2.0>.

// The C API: it only checks and converts. What it does is in the C++ API.

#include <iausb/iausb.h>

#include <auxid/macros.hpp>

#include <utility>

import auxid;
import auxid.capi;
import iausb;

AU_PROFILE(trusted, "the border to C: it checks every pointer for null, and believes what iausb.h asks of the caller, "
                    "such as that a buffer has as many bytes as its size says");

namespace capi = au::capi;
using au::Status;

struct IausbError
{
  Status status;
  au::String message;
};

struct IausbContext
{
  iausb::Context value;
};

struct IausbDevice
{
  iausb::Device value;
};

struct IausbDeviceList
{
  au::Vec<IausbDevice> devices;
};

struct IausbDeviceInfo
{
  iausb::DeviceInfo value;
};

struct IausbConnection
{
  iausb::Connection value;
};

namespace
{
  static_assert(static_cast<au::i32>(Status::Ok) == IAUSB_STATUS_OK);
  static_assert(static_cast<au::i32>(Status::InvalidArgument) == IAUSB_STATUS_INVALID_ARGUMENT);
  static_assert(static_cast<au::i32>(Status::OutOfMemory) == IAUSB_STATUS_OUT_OF_MEMORY);
  static_assert(static_cast<au::i32>(Status::IoError) == IAUSB_STATUS_IO_ERROR);
  static_assert(static_cast<au::i32>(Status::Unsupported) == IAUSB_STATUS_UNSUPPORTED);
  static_assert(static_cast<au::i32>(Status::ParseError) == IAUSB_STATUS_PARSE_ERROR);
  static_assert(static_cast<au::i32>(Status::LimitExceeded) == IAUSB_STATUS_LIMIT_EXCEEDED);
  static_assert(static_cast<au::i32>(Status::ValidationFailed) == IAUSB_STATUS_VALIDATION_FAILED);
  static_assert(static_cast<au::i32>(Status::Cancelled) == IAUSB_STATUS_CANCELLED);
  static_assert(static_cast<au::i32>(Status::Internal) == IAUSB_STATUS_INTERNAL);
  static_assert(static_cast<au::i32>(Status::NotFound) == IAUSB_STATUS_NOT_FOUND);
  static_assert(static_cast<au::i32>(Status::Timeout) == IAUSB_STATUS_TIMEOUT);
  static_assert(static_cast<au::i32>(Status::Closed) == IAUSB_STATUS_CLOSED);
  static_assert(static_cast<au::i32>(Status::PermissionDenied) == IAUSB_STATUS_PERMISSION_DENIED);
  static_assert(static_cast<au::i32>(Status::AlreadyExists) == IAUSB_STATUS_ALREADY_EXISTS);
  static_assert(static_cast<au::i32>(Status::InvalidState) == IAUSB_STATUS_INVALID_STATE);
  static_assert(static_cast<au::i32>(Status::Failed) == IAUSB_STATUS_FAILED);

  auto report(const au::Error &error, IausbError **out_error) -> IausbStatus
  {
    const Status status = error.status();
    if (out_error != nullptr)
      *out_error = capi::make_handle<IausbError>(
          IausbError{status, error.message.has_value() ? error.message->clone() : error.describe()});
    return static_cast<IausbStatus>(status);
  }

  // Every function starts with this, so that nobody reads what was there before.
  template<typename T> auto clear(T *out) -> void
  {
    if (out != nullptr)
      *out = T{};
  }

  auto null_argument(au::StringView name, IausbError **out_error) -> IausbStatus
  {
    return report(au::Error::with_status(Status::InvalidArgument, au::String::format("{} is NULL", name)), out_error);
  }

  // Gives the value to the caller in a handle, or reports the error.
  template<typename Handle, typename Value>
  auto hand_over(au::Result<Value> &&result, Handle **out, IausbError **out_error) -> IausbStatus
  {
    if (result.is_err())
      return report(result.unwrap_err(), out_error);
    *out = capi::make_handle<Handle>(std::move(result).unwrap());
    return IAUSB_STATUS_OK;
  }

  auto text_of(const char *text) -> au::StringView
  {
    return text == nullptr ? au::StringView() : au::StringView(text);
  }

  auto show(const IausbDeviceInfo *info, au::String iausb::DeviceInfo::*member) -> IausbText
  {
    return info == nullptr ? IausbText{"", 0} : capi::to_c_text<IausbText>(info->value.*member);
  }
} // namespace

// ---------------------------------------------------------------------------------------------------------------------
// Version, status and errors

uint32_t iausb_version(void)
{
  return IAUSB_HEADER_VERSION;
}

IausbStatus iausb_check_version(uint32_t header_version)
{
  return capi::is_compatible(header_version, IAUSB_HEADER_VERSION) ? IAUSB_STATUS_OK : IAUSB_STATUS_UNSUPPORTED;
}

const char *iausb_status_name(IausbStatus status)
{
  return au::status_name(static_cast<Status>(status));
}

IausbStatus iausb_error_get_status(const IausbError *error)
{
  return error == nullptr ? IAUSB_STATUS_OK : static_cast<IausbStatus>(error->status);
}

IausbText iausb_error_get_message(const IausbError *error)
{
  return error == nullptr ? IausbText{"", 0} : capi::to_c_text<IausbText>(error->message);
}

AU_NEEDS_TRUSTED("the handle is null, or came from this library and is not used again")

void iausb_error_destroy(IausbError *error)
{
  capi::destroy_handle(error);
}

void iausb_set_panic_hook(IausbPanicHook hook)
{
  au::set_panic_hook(hook);
}

// ---------------------------------------------------------------------------------------------------------------------
// Context

IausbStatus iausb_context_create(IausbContext **out_context, IausbError **out_error)
{
  clear(out_context);
  clear(out_error);
  if (out_context == nullptr)
    return null_argument("out_context", out_error);
  return hand_over(iausb::Context::create(), out_context, out_error);
}

AU_NEEDS_TRUSTED("the handle is null, or came from this library and is not used again")

void iausb_context_destroy(IausbContext *context)
{
  capi::destroy_handle(context);
}

IausbStatus iausb_context_list_devices(const IausbContext *context, IausbDeviceList **out_list, IausbError **out_error)
{
  clear(out_list);
  clear(out_error);
  if (context == nullptr)
    return null_argument("context", out_error);
  if (out_list == nullptr)
    return null_argument("out_list", out_error);
  auto found = context->value.list_devices();
  if (found.is_err())
    return report(found.unwrap_err(), out_error);
  au::Vec<IausbDevice> devices;
  devices.reserve(found.unwrap().size());
  for (iausb::Device &device : found.unwrap())
    devices.push_back(IausbDevice{std::move(device)});
  *out_list = capi::make_handle<IausbDeviceList>(std::move(devices));
  return IAUSB_STATUS_OK;
}

IausbStatus iausb_context_find_device(const IausbContext *context, uint16_t vendor_id, uint16_t product_id,
                                      IausbDevice **out_device, IausbError **out_error)
{
  clear(out_device);
  clear(out_error);
  if (context == nullptr)
    return null_argument("context", out_error);
  if (out_device == nullptr)
    return null_argument("out_device", out_error);
  return hand_over(context->value.find_device(vendor_id, product_id), out_device, out_error);
}

IausbStatus iausb_context_find_device_by_name(const IausbContext *context, const char *manufacturer,
                                              const char *product, IausbDevice **out_device, IausbError **out_error)
{
  clear(out_device);
  clear(out_error);
  if (context == nullptr)
    return null_argument("context", out_error);
  if (out_device == nullptr)
    return null_argument("out_device", out_error);
  return hand_over(context->value.find_device_by_name(text_of(manufacturer), text_of(product)), out_device, out_error);
}

// ---------------------------------------------------------------------------------------------------------------------
// Devices

uint32_t iausb_device_list_get_count(const IausbDeviceList *list)
{
  return list == nullptr ? 0 : capi::to_count(list->devices.size());
}

const IausbDevice *iausb_device_list_get_device(const IausbDeviceList *list, uint32_t index)
{
  return list == nullptr || index >= list->devices.size() ? nullptr : &list->devices[index];
}

AU_NEEDS_TRUSTED("the handle is null, or came from this library and is not used again")

void iausb_device_list_destroy(IausbDeviceList *list)
{
  capi::destroy_handle(list);
}

IausbStatus iausb_device_read_info(const IausbDevice *device, IausbDeviceInfo **out_info, IausbError **out_error)
{
  clear(out_info);
  clear(out_error);
  if (device == nullptr)
    return null_argument("device", out_error);
  if (out_info == nullptr)
    return null_argument("out_info", out_error);
  return hand_over(device->value.read_info(), out_info, out_error);
}

IausbStatus iausb_device_open_connection(const IausbDevice *device, uint8_t interface_number,
                                         IausbConnection **out_connection, IausbError **out_error)
{
  clear(out_connection);
  clear(out_error);
  if (device == nullptr)
    return null_argument("device", out_error);
  if (out_connection == nullptr)
    return null_argument("out_connection", out_error);
  return hand_over(device->value.open_connection(interface_number), out_connection, out_error);
}

AU_NEEDS_TRUSTED("the handle is null, or came from this library and is not used again")

void iausb_device_destroy(IausbDevice *device)
{
  capi::destroy_handle(device);
}

uint16_t iausb_device_info_get_vendor_id(const IausbDeviceInfo *info)
{
  return info == nullptr ? 0 : info->value.vendor_id;
}

uint16_t iausb_device_info_get_product_id(const IausbDeviceInfo *info)
{
  return info == nullptr ? 0 : info->value.product_id;
}

uint8_t iausb_device_info_get_bus_number(const IausbDeviceInfo *info)
{
  return info == nullptr ? 0 : info->value.bus_number;
}

uint8_t iausb_device_info_get_address(const IausbDeviceInfo *info)
{
  return info == nullptr ? 0 : info->value.address;
}

IausbText iausb_device_info_get_product(const IausbDeviceInfo *info)
{
  return show(info, &iausb::DeviceInfo::product);
}

IausbText iausb_device_info_get_manufacturer(const IausbDeviceInfo *info)
{
  return show(info, &iausb::DeviceInfo::manufacturer);
}

IausbText iausb_device_info_get_serial_number(const IausbDeviceInfo *info)
{
  return show(info, &iausb::DeviceInfo::serial_number);
}

AU_NEEDS_TRUSTED("the handle is null, or came from this library and is not used again")

void iausb_device_info_destroy(IausbDeviceInfo *info)
{
  capi::destroy_handle(info);
}

// ---------------------------------------------------------------------------------------------------------------------
// Connections

IausbStatus iausb_connection_write(IausbConnection *connection, uint8_t endpoint, const void *data, uint32_t size,
                                   uint32_t timeout_ms, IausbError **out_error)
{
  clear(out_error);
  if (connection == nullptr)
    return null_argument("connection", out_error);
  if (data == nullptr && size != 0)
    return null_argument("data", out_error);
  const auto written =
      connection->value.write(endpoint, au::Span<const au::u8>(static_cast<const au::u8 *>(data), size), timeout_ms);
  return written.is_ok() ? IAUSB_STATUS_OK : report(written.unwrap_err(), out_error);
}

IausbStatus iausb_connection_read(IausbConnection *connection, uint8_t endpoint, void *buffer, uint32_t size,
                                  uint32_t timeout_ms, uint32_t *out_size, IausbError **out_error)
{
  clear(out_size);
  clear(out_error);
  if (connection == nullptr)
    return null_argument("connection", out_error);
  if (buffer == nullptr && size != 0)
    return null_argument("buffer", out_error);
  if (out_size == nullptr)
    return null_argument("out_size", out_error);
  const auto got =
      connection->value.read_into(endpoint, au::Span<au::u8>(static_cast<au::u8 *>(buffer), size), timeout_ms);
  if (got.is_err())
    return report(got.unwrap_err(), out_error);
  *out_size = capi::to_count(got.unwrap());
  return IAUSB_STATUS_OK;
}

AU_NEEDS_TRUSTED("the handle is null, or came from this library and is not used again")

void iausb_connection_destroy(IausbConnection *connection)
{
  capi::destroy_handle(connection);
}
