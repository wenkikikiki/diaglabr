#ifndef DIAGCORE_JSON_UTILS_HPP
#define DIAGCORE_JSON_UTILS_HPP

#include <string>

#include "diagcore/runner.hpp"
#include "diagcore/test.hpp"

namespace diagcore {

std::string test_status_to_string(TestStatus status);
std::string run_report_to_json(const RunReport& report);
bool write_run_report_json(const RunReport& report, const std::string& path,
                           std::string& error_message);

}  // namespace diagcore

#endif
