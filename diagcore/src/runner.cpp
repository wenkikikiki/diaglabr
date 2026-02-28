#include "diagcore/runner.hpp"

#include <chrono>
#include <ctime>
#include <exception>
#include <iomanip>
#include <sstream>

#include "diagcore/test_registry.hpp"

namespace diagcore {
namespace {

std::string utc_now_rfc3339() {
  const auto now = std::chrono::system_clock::now();
  const auto time_value = std::chrono::system_clock::to_time_t(now);

  std::tm utc_tm{};
#if defined(_WIN32)
  gmtime_s(&utc_tm, &time_value);
#else
  gmtime_r(&time_value, &utc_tm);
#endif

  std::ostringstream oss;
  oss << std::put_time(&utc_tm, "%Y-%m-%dT%H:%M:%SZ");
  return oss.str();
}

}  // namespace

RunReport run_tests(const std::vector<std::string>& test_names,
                    const std::string& profile) {
  RunReport report;
  report.profile = profile;
  report.started_at_utc = utc_now_rfc3339();

  const auto run_start = std::chrono::steady_clock::now();

  std::vector<std::string> resolved_names = test_names;
  if (resolved_names.empty()) {
    resolved_names = TestRegistry::instance().names();
  }

  for (const auto& test_name : resolved_names) {
    auto test = TestRegistry::instance().create(test_name);
    TestResult result;
    result.name = test_name;

    const auto test_start = std::chrono::steady_clock::now();

    if (!test) {
      result.status = TestStatus::Fail;
      result.message = "Test is not registered";
    } else {
      try {
        std::string setup_reason;
        if (!test->setup(setup_reason)) {
          result.status = TestStatus::Skip;
          result.message = setup_reason.empty() ? "Skipped by setup"
                                                : "Skipped: " + setup_reason;
        } else {
          result = test->run();
          if (result.name.empty()) {
            result.name = test_name;
          }
        }
      } catch (const std::exception& ex) {
        result.status = TestStatus::Fail;
        result.message = std::string("Exception: ") + ex.what();
      } catch (...) {
        result.status = TestStatus::Fail;
        result.message = "Unknown exception";
      }

      try {
        test->teardown();
      } catch (...) {
        if (result.status == TestStatus::Pass) {
          result.status = TestStatus::Fail;
        }
        if (!result.message.empty()) {
          result.message += " | ";
        }
        result.message += "teardown failed";
      }
    }

    const auto test_end = std::chrono::steady_clock::now();
    const auto elapsed =
        std::chrono::duration_cast<std::chrono::duration<double, std::milli>>(
            test_end - test_start)
            .count();
    if (result.duration_ms <= 0.0) {
      result.duration_ms = elapsed;
    }

    report.results.push_back(std::move(result));
  }

  const auto run_end = std::chrono::steady_clock::now();
  report.total_duration_ms =
      std::chrono::duration_cast<std::chrono::duration<double, std::milli>>(
          run_end - run_start)
          .count();

  return report;
}

}  // namespace diagcore
