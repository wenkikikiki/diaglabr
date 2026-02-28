#include "diagcore/test_registry.hpp"

#include <algorithm>
#include <mutex>
#include <unordered_map>

namespace diagcore {
namespace {

std::unordered_map<std::string, TestFactory>& registry_storage() {
  static std::unordered_map<std::string, TestFactory> storage;
  return storage;
}

std::mutex& registry_mutex() {
  static std::mutex mtx;
  return mtx;
}

}  // namespace

TestRegistry& TestRegistry::instance() {
  static TestRegistry instance;
  return instance;
}

bool TestRegistry::register_factory(const std::string& test_name,
                                    TestFactory factory) {
  std::lock_guard<std::mutex> lock(registry_mutex());
  auto& storage = registry_storage();
  const auto it = storage.find(test_name);
  if (it != storage.end()) {
    return false;
  }
  storage.emplace(test_name, std::move(factory));
  return true;
}

std::unique_ptr<Test> TestRegistry::create(const std::string& test_name) const {
  std::lock_guard<std::mutex> lock(registry_mutex());
  const auto& storage = registry_storage();
  const auto it = storage.find(test_name);
  if (it == storage.end()) {
    return nullptr;
  }
  return it->second();
}

std::vector<std::string> TestRegistry::names() const {
  std::lock_guard<std::mutex> lock(registry_mutex());
  std::vector<std::string> names;
  names.reserve(registry_storage().size());
  for (const auto& kv : registry_storage()) {
    names.push_back(kv.first);
  }
  std::sort(names.begin(), names.end());
  return names;
}

TestRegistrar::TestRegistrar(const std::string& test_name, TestFactory factory) {
  TestRegistry::instance().register_factory(test_name, std::move(factory));
}

}  // namespace diagcore
