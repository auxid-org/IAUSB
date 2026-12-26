/*
 * IAUSB: USB Library for C++
 *
 * Copyright (C) 2026 I-A-S (ias@iasoft.dev)
 * Copyright (C) 2026 IASoft (PVT) LTD (contact@iasoft.dev)
 *
 * This source code is licensed under the Apache License, Version 2.0.
 * A copy of this license is included in the LICENSE file at the root of this project,
 * and is also available at <https://www.apache.org/licenses/LICENSE-2.0>.
 */

/**
 * @file iausb.h
 * @brief The IAUSB C API (C99).
 *
 * Conventions, the same in all C libraries of auxid-org:
 * - Functions that can fail return an IausbStatus. 0 (IAUSB_STATUS_OK) is success. The numbers mean the same in every
 *   library, and new ones may come: accept those that you do not know.
 * - Their last parameter is an optional `IausbError **out_error`. After a failure it has the text, and you free it with
 *   iausb_error_destroy(). After a success it is NULL. Pass NULL if you do not need it.
 * - After a failure, every other out_ parameter is NULL or 0.
 * - What you get as an `out_` pointer to a handle is yours. Free it with its _destroy function, which takes NULL too.
 *   Contexts, devices and connections can be destroyed in any order.
 * - Text is UTF-8. Text that you pass ends in NUL. Text that you get does as well, and lives as long as its handle.
 * - Different handles can be used on different threads at the same time. One handle is for one thread at a time.
 * - A handle of this library must not be given to another copy of it.
 */

#ifndef IAUSB_IAUSB_H
#define IAUSB_IAUSB_H

#include <stdint.h>

#if defined(IAUSB_SHARED_BUILD)
#  if defined(_WIN32) || defined(__CYGWIN__)
#    if defined(IAUSB_BUILDING_LIBRARY)
#      define IAUSB_API __declspec(dllexport)
#    else
#      define IAUSB_API __declspec(dllimport)
#    endif
#  elif defined(IAUSB_BUILDING_LIBRARY)
#    define IAUSB_API __attribute__((visibility("default")))
#  else
#    define IAUSB_API
#  endif
#else
#  define IAUSB_API
#endif

#ifdef __cplusplus
extern "C"
{
#endif

  /* ---- Version ---- */

#define IAUSB_VERSION_MAJOR 0
#define IAUSB_VERSION_MINOR 1
#define IAUSB_VERSION_PATCH 0

/** @brief Packs a version as (major << 22) | (minor << 12) | patch. */
#define IAUSB_MAKE_VERSION(major, minor, patch)                                                                        \
  ((((uint32_t) (major)) << 22) | (((uint32_t) (minor)) << 12) | ((uint32_t) (patch)))

/** @brief The version of this header. */
#define IAUSB_HEADER_VERSION IAUSB_MAKE_VERSION(IAUSB_VERSION_MAJOR, IAUSB_VERSION_MINOR, IAUSB_VERSION_PATCH)

  /** @brief The version of the linked library, packed like IAUSB_MAKE_VERSION. */
  IAUSB_API uint32_t iausb_version(void);

  /* ---- Status and errors ---- */

  typedef int32_t IausbStatus;
#define IAUSB_STATUS_OK 0                 /**< No error. */
#define IAUSB_STATUS_INVALID_ARGUMENT 1   /**< The caller passed something wrong. */
#define IAUSB_STATUS_OUT_OF_MEMORY 2      /**< There is not enough memory. */
#define IAUSB_STATUS_IO_ERROR 3           /**< The transfer or the device failed. */
#define IAUSB_STATUS_UNSUPPORTED 4        /**< The system or the device cannot do this. */
#define IAUSB_STATUS_PARSE_ERROR 5        /**< The input is malformed. */
#define IAUSB_STATUS_LIMIT_EXCEEDED 6     /**< More than a limit allows. */
#define IAUSB_STATUS_VALIDATION_FAILED 7  /**< It could be read, but breaks a rule. */
#define IAUSB_STATUS_CANCELLED 8          /**< The caller asked to stop. */
#define IAUSB_STATUS_INTERNAL 9           /**< A bug in IAUSB. */
#define IAUSB_STATUS_NOT_FOUND 10         /**< There is no such device or interface. */
#define IAUSB_STATUS_TIMEOUT 11           /**< The time was over. */
#define IAUSB_STATUS_CLOSED 12            /**< The device was pulled out. */
#define IAUSB_STATUS_PERMISSION_DENIED 13 /**< This program may not open the device. */
#define IAUSB_STATUS_ALREADY_EXISTS 14    /**< It is there already. */
#define IAUSB_STATUS_INVALID_STATE 15     /**< Something else uses the interface. */
#define IAUSB_STATUS_FAILED 16            /**< Something else. The text says what. */

  /** @brief A stable name for a status, such as "not_found". "unknown" for other numbers. */
  IAUSB_API const char *iausb_status_name(IausbStatus status);

  /** @brief IAUSB_STATUS_OK if the linked library fits this header: pass IAUSB_HEADER_VERSION. */
  IAUSB_API IausbStatus iausb_check_version(uint32_t header_version);

  /** @brief Text with its size in bytes. It also ends in NUL. */
  typedef struct IausbText
  {
    const char *data;
    uint32_t size;
  } IausbText;

  /** @brief What went wrong in one call. */
  typedef struct IausbError IausbError;
  IAUSB_API IausbStatus iausb_error_get_status(const IausbError *error);
  IAUSB_API IausbText iausb_error_get_message(const IausbError *error);
  IAUSB_API void iausb_error_destroy(IausbError *error);

  /** @brief Gets the message of a bug in IAUSB, and where it was found. */
  typedef void (*IausbPanicHook)(const char *message, const char *file, uint32_t line);

  /**
   * @brief Sets what is called before a bug that IAUSB finds in itself ends the program, for example to log it.
   *
   * The program ends in any case. NULL removes the hook. Failing devices never lead here: they give a status.
   */
  IAUSB_API void iausb_set_panic_hook(IausbPanicHook hook);

  /* ---- Context ---- */

  typedef struct IausbContext IausbContext;       /**< A running libusb, which knows the devices. */
  typedef struct IausbDeviceList IausbDeviceList; /**< The devices that were attached at one moment. */
  typedef struct IausbDevice IausbDevice;         /**< A device that is attached, or was when it was found. */
  typedef struct IausbDeviceInfo IausbDeviceInfo; /**< What a device says about itself. */
  typedef struct IausbConnection IausbConnection; /**< An open device with a claimed interface. */

  IAUSB_API IausbStatus iausb_context_create(IausbContext **out_context, IausbError **out_error);
  IAUSB_API void iausb_context_destroy(IausbContext *context);

  /** @brief Every device that is attached now. */
  IAUSB_API IausbStatus iausb_context_list_devices(const IausbContext *context, IausbDeviceList **out_list,
                                                   IausbError **out_error);

  /** @brief The first device with these IDs, also if this program may not open it. IAUSB_STATUS_NOT_FOUND if none. */
  IAUSB_API IausbStatus iausb_context_find_device(const IausbContext *context, uint16_t vendor_id, uint16_t product_id,
                                                  IausbDevice **out_device, IausbError **out_error);

  /**
   * @brief The first device with these texts in the names of its manufacturer and of its product.
   *
   * NULL or an empty text matches every name, and upper and lower case differ. A device that this program may not open
   * has no names. IAUSB_STATUS_NOT_FOUND if there is none.
   */
  IAUSB_API IausbStatus iausb_context_find_device_by_name(const IausbContext *context, const char *manufacturer,
                                                          const char *product, IausbDevice **out_device,
                                                          IausbError **out_error);

  /* ---- Devices ---- */

  IAUSB_API uint32_t iausb_device_list_get_count(const IausbDeviceList *list);
  /** @brief A device of the list, which keeps it: do not destroy it. NULL if there is none with this index. */
  IAUSB_API const IausbDevice *iausb_device_list_get_device(const IausbDeviceList *list, uint32_t index);
  IAUSB_API void iausb_device_list_destroy(IausbDeviceList *list);

  /** @brief Asks the device about itself. It is opened for a moment to read its texts. */
  IAUSB_API IausbStatus iausb_device_read_info(const IausbDevice *device, IausbDeviceInfo **out_info,
                                               IausbError **out_error);

  /**
   * @brief Opens the device and claims an interface, such as 0.
   *
   * If a driver of the system uses the interface, it is out of the way until the connection ends. Only Linux can do
   * that.
   */
  IAUSB_API IausbStatus iausb_device_open_connection(const IausbDevice *device, uint8_t interface_number,
                                                     IausbConnection **out_connection, IausbError **out_error);
  IAUSB_API void iausb_device_destroy(IausbDevice *device);

  IAUSB_API uint16_t iausb_device_info_get_vendor_id(const IausbDeviceInfo *info);
  IAUSB_API uint16_t iausb_device_info_get_product_id(const IausbDeviceInfo *info);
  IAUSB_API uint8_t iausb_device_info_get_bus_number(const IausbDeviceInfo *info);
  IAUSB_API uint8_t iausb_device_info_get_address(const IausbDeviceInfo *info);
  /** @brief The texts are empty if the device has none, or if this program may not open it. */
  IAUSB_API IausbText iausb_device_info_get_product(const IausbDeviceInfo *info);
  IAUSB_API IausbText iausb_device_info_get_manufacturer(const IausbDeviceInfo *info);
  IAUSB_API IausbText iausb_device_info_get_serial_number(const IausbDeviceInfo *info);
  IAUSB_API void iausb_device_info_destroy(IausbDeviceInfo *info);

  /* ---- Connections ---- */

  /**
   * @brief Sends all of data in a bulk transfer. If not everything was sent, that is an error, and its text says how
   * much.
   *
   * @param endpoint A bulk OUT endpoint, such as 0x02.
   * @param timeout_ms 0 waits for ever.
   */
  IAUSB_API IausbStatus iausb_connection_write(IausbConnection *connection, uint8_t endpoint, const void *data,
                                               uint32_t size, uint32_t timeout_ms, IausbError **out_error);

  /**
   * @brief Receives up to size bytes in a bulk transfer.
   *
   * @param endpoint A bulk IN endpoint, such as 0x81.
   * @param timeout_ms 0 waits for ever.
   * @param out_size How many bytes came. If the time was over after a part of them, that part is a success.
   */
  IAUSB_API IausbStatus iausb_connection_read(IausbConnection *connection, uint8_t endpoint, void *buffer,
                                              uint32_t size, uint32_t timeout_ms, uint32_t *out_size,
                                              IausbError **out_error);

  /** @brief Releases the interface and closes the device. */
  IAUSB_API void iausb_connection_destroy(IausbConnection *connection);

#ifdef __cplusplus
}
#endif

#endif /* IAUSB_IAUSB_H */
