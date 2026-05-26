import iausb;
import auxid.test;

using namespace au;

namespace iausb_test
{
  struct IausbBasicBlock final : test::Block
  {
    [[nodiscard]] auto get_name() const -> const char * override
    {
      return "iausb::basic_tests";
    }

    auto declare_tests() -> void override
    {
      add_test("create_context", [this] { return create_context(); });
      add_test("list_devices", [this] { return list_devices(); });
      add_test("find_device_not_found", [this] { return find_device_not_found(); });
    }

    auto create_context() -> bool
    {
      auto ctx_result = iausb::create_context();
      if (!check(ctx_result.is_ok(), "create_context().is_ok()"))
        return false;
      return check(static_cast<bool>(ctx_result.unwrap()), "create_context().unwrap() is non-null");
    }

    auto list_devices() -> bool
    {
      auto ctx_result = iausb::create_context();
      if (!check(ctx_result.is_ok(), "create_context().is_ok()"))
        return false;

      auto devices_result = iausb::list_devices(ctx_result.unwrap());
      return check(devices_result.is_ok(), "list_devices().is_ok()");
    }

    auto find_device_not_found() -> bool
    {
      auto ctx_result = iausb::create_context();
      if (!check(ctx_result.is_ok(), "create_context().is_ok()"))
        return false;

      auto device_result =
          iausb::find_device(ctx_result.unwrap(), "NonExistentManufacturerXYZ", "NonExistentProductABC");
      return check(device_result.is_err(), "find_device(nonexistent).is_err()");
    }
  };

  auto ensure_tests_registered() -> void
  {
    static const bool once = [] {
      test::register_test_block(&test::invoke_test_block<IausbBasicBlock>);
      return true;
    }();
    (void)once;
  }
} // namespace iausb_test
