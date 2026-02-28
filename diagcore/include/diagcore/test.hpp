#ifndef DIAGCORE_TEST_HPP
#define DIAGCORE_TEST_HPP

#include <map>
#include <string>

namespace diagcore {

enum class TestStatus {
  Pass,
  Fail,
  Skip,
};

struct TestResult {
  std::string name;
  TestStatus status = TestStatus::Skip;
  double duration_ms = 0.0;
  std::string message;
  std::map<std::string, std::string> metadata;
};

class Test {
 public:
  virtual ~Test() = default;

  virtual std::string name() const = 0;
  virtual std::string description() const = 0;

  virtual bool setup(std::string& reason) {
    reason.clear();
    return true;
  }

  virtual TestResult run() = 0;

  virtual void teardown() {}
};

}  // namespace diagcore

#endif
