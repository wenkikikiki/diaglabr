#ifndef DIAGCORE_TEST_REGISTRY_HPP
#define DIAGCORE_TEST_REGISTRY_HPP

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "diagcore/test.hpp"

namespace diagcore {

using TestFactory = std::function<std::unique_ptr<Test>()>;

class TestRegistry {
 public:
  static TestRegistry& instance();

  bool register_factory(const std::string& test_name, TestFactory factory);
  std::unique_ptr<Test> create(const std::string& test_name) const;
  std::vector<std::string> names() const;

 private:
  TestRegistry() = default;
};

class TestRegistrar {
 public:
  TestRegistrar(const std::string& test_name, TestFactory factory);
};

}  // namespace diagcore

#define REGISTER_DIAG_TEST(CLASS_NAME)                                          \
  static diagcore::TestRegistrar g_test_registrar_##CLASS_NAME(                 \
      CLASS_NAME().name(), []() { return std::make_unique<CLASS_NAME>(); })

#endif
