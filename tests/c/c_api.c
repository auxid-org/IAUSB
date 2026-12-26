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

/* Uses every function of iausb.h, right and wrong. Runs without any USB device, and checks more if there are some. */

#include <iausb/iausb.h>

#include <stdio.h>
#include <string.h>

static int failures = 0;

static void expect(int ok, const char *what)
{
  if (!ok)
  {
    printf("FAILED: %s\n", what);
    ++failures;
  }
}

/* The status, the number in the error and its text belong together. Takes the address of the error, because a compiler
 * may read the arguments before the call that sets it. */
static void expect_error(IausbStatus status, IausbStatus wanted, IausbError **error, const char *what)
{
  const IausbText text = iausb_error_get_message(*error);
  expect(status == wanted, what);
  expect(iausb_error_get_status(*error) == wanted, what);
  expect(text.size > 0 && text.size == strlen(text.data), what);
  iausb_error_destroy(*error);
  *error = NULL;
}

static void check_nulls(const IausbContext *context)
{
  IausbError *error = NULL;
  IausbDevice *device = (IausbDevice *) &error; /* Has to be NULL afterwards. */
  IausbDeviceInfo *info = NULL;
  IausbConnection *connection = NULL;
  IausbDeviceList *list = NULL;
  uint32_t size = 7;
  char byte = 0;

  expect_error(iausb_context_create(NULL, &error), IAUSB_STATUS_INVALID_ARGUMENT, &error, "create without a place");
  expect_error(iausb_context_list_devices(NULL, &list, &error), IAUSB_STATUS_INVALID_ARGUMENT, &error, "list of NULL");
  expect_error(iausb_context_list_devices(context, NULL, &error), IAUSB_STATUS_INVALID_ARGUMENT, &error,
               "list to NULL");
  expect_error(iausb_context_find_device(NULL, 1, 1, &device, &error), IAUSB_STATUS_INVALID_ARGUMENT, &error,
               "find in NULL");
  expect(device == NULL, "a failure clears out_device");
  expect_error(iausb_context_find_device(context, 1, 1, NULL, &error), IAUSB_STATUS_INVALID_ARGUMENT, &error,
               "find to NULL");
  expect_error(iausb_context_find_device_by_name(NULL, NULL, NULL, &device, &error), IAUSB_STATUS_INVALID_ARGUMENT,
               &error, "find by name in NULL");
  expect_error(iausb_context_find_device_by_name(context, NULL, NULL, NULL, &error), IAUSB_STATUS_INVALID_ARGUMENT,
               &error, "find by name to NULL");
  expect_error(iausb_device_read_info(NULL, &info, &error), IAUSB_STATUS_INVALID_ARGUMENT, &error, "info of NULL");
  expect_error(iausb_device_open_connection(NULL, 0, &connection, &error), IAUSB_STATUS_INVALID_ARGUMENT, &error,
               "open NULL");
  expect_error(iausb_connection_write(NULL, 2, &byte, 1, 1, &error), IAUSB_STATUS_INVALID_ARGUMENT, &error,
               "write to NULL");
  expect_error(iausb_connection_read(NULL, 0x81, &byte, 1, 1, &size, &error), IAUSB_STATUS_INVALID_ARGUMENT, &error,
               "read from NULL");
  expect(size == 0, "a failure clears out_size");

  /* Without a place for the error, the status is all there is. */
  expect(iausb_context_create(NULL, NULL) == IAUSB_STATUS_INVALID_ARGUMENT, "no place for the error");

  iausb_context_destroy(NULL);
  iausb_device_list_destroy(NULL);
  iausb_device_destroy(NULL);
  iausb_device_info_destroy(NULL);
  iausb_connection_destroy(NULL);
  iausb_error_destroy(NULL);
  expect(iausb_error_get_status(NULL) == IAUSB_STATUS_OK && iausb_error_get_message(NULL).size == 0, "no error");
  expect(iausb_device_list_get_count(NULL) == 0 && iausb_device_list_get_device(NULL, 0) == NULL, "no list");
  expect(iausb_device_info_get_product(NULL).data[0] == 0 && iausb_device_info_get_vendor_id(NULL) == 0, "no info");
}

static void check_device(const IausbContext *context, const IausbDevice *device)
{
  IausbError *error = NULL;
  IausbDeviceInfo *info = NULL;
  IausbDevice *same = NULL;
  IausbConnection *connection = NULL;

  expect(iausb_device_read_info(device, &info, &error) == IAUSB_STATUS_OK && error == NULL, "a device has infos");
  printf("%u/%u %04x:%04x '%s' by '%s'\n", iausb_device_info_get_bus_number(info), iausb_device_info_get_address(info),
         iausb_device_info_get_vendor_id(info), iausb_device_info_get_product_id(info),
         iausb_device_info_get_product(info).data, iausb_device_info_get_manufacturer(info).data);
  expect(iausb_device_info_get_serial_number(info).data != NULL, "a serial number, or an empty text");
  expect(iausb_context_find_device(context, iausb_device_info_get_vendor_id(info),
                                   iausb_device_info_get_product_id(info), &same, NULL) == IAUSB_STATUS_OK,
         "a device is found by its IDs");

  /* No device has an interface with this number. Many may not be opened, which is another error. */
  expect(iausb_device_open_connection(same, 255, &connection, &error) != IAUSB_STATUS_OK && connection == NULL,
         "there is no interface 255");
  expect(error != NULL, "with a text");
  iausb_error_destroy(error);
  iausb_device_destroy(same);
  iausb_device_info_destroy(info);
}

int main(void)
{
  IausbContext *context = NULL;
  IausbDevice *device = NULL;
  IausbDeviceList *list = NULL;
  IausbError *error = NULL;
  uint32_t i;

  expect(iausb_check_version(IAUSB_HEADER_VERSION) == IAUSB_STATUS_OK, "the header fits the library");
  expect(iausb_version() == IAUSB_HEADER_VERSION, "the same version");
  expect(iausb_check_version(IAUSB_MAKE_VERSION(1, 0, 0)) == IAUSB_STATUS_UNSUPPORTED, "another version");
  expect(strcmp(iausb_status_name(IAUSB_STATUS_NOT_FOUND), "not_found") == 0, "a name");
  expect(strcmp(iausb_status_name(12345), "unknown") == 0, "no name");
  iausb_set_panic_hook(NULL);

  if (iausb_context_create(&context, &error) != IAUSB_STATUS_OK)
  {
    printf("FAILED: %s\n", iausb_error_get_message(error).data);
    iausb_error_destroy(error);
    return 1;
  }
  check_nulls(context);

  expect_error(iausb_context_find_device(context, 0xFFFF, 0xFFFF, &device, &error), IAUSB_STATUS_NOT_FOUND, &error,
               "no device with these IDs");
  expect_error(iausb_context_find_device_by_name(context, "NonExistent", "(", &device, &error), IAUSB_STATUS_NOT_FOUND,
               &error, "no device with these names");

  expect(iausb_context_list_devices(context, &list, &error) == IAUSB_STATUS_OK, "the devices are listed");
  for (i = 0; i < iausb_device_list_get_count(list); ++i)
    check_device(context, iausb_device_list_get_device(list, i));
  expect(iausb_device_list_get_device(list, i) == NULL, "nothing after the last one");

  /* In this order on purpose: the devices keep what they need. */
  iausb_context_destroy(context);
  iausb_device_list_destroy(list);
  printf("%s\n", failures == 0 ? "ok" : "not ok");
  return failures != 0;
}
