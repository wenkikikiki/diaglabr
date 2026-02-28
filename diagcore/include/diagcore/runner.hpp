#ifndef DIAGCORE_RUNNER_HPP
#define DIAGCORE_RUNNER_HPP

#include <string>
#include <vector>

#include "diagcore/test.hpp"

namespace diagcore {

struct RunReport {
  std::string profile;
  std::string started_at_utc;
  double total_duration_ms = 0.0;
  std::vector<TestResult> results;
};

RunReport run_tests(const std::vector<std::string>& test_names,
                    const std::string& profile);

}  // namespace diagcore

#endif
