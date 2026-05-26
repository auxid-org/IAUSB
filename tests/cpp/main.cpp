// Auxid: The Orthodox C++ Platform.
// Copyright (C) 2026 IAS (ias@iasoft.dev)
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
// http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <iostream>

#include <auxid/macros.hpp>

import auxid;
import auxid.test;

using namespace au;

namespace iausb_test
{
  auto ensure_tests_registered() -> void;
}

int main(int argc, char *argv[])
{
  AU_UNUSED(argc);
  AU_UNUSED(argv);

  iausb_test::ensure_tests_registered();

  auxid::MainThreadGuard _main_thread_guard;

  std::cout << console::GREEN << "\n================================\n";
  std::cout << "   iausb - Unit Test Suite\n";
  std::cout << "================================\n" << console::RESET << "\n";

  return test::TestRegistry::run_all();
}
