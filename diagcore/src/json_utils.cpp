#include "diagcore/json_utils.hpp"

#include <fstream>
#include <sstream>

namespace diagcore {
namespace {

std::string escape_json(const std::string& value) {
  std::ostringstream oss;
  for (const char ch : value) {
    switch (ch) {
      case '\\':
        oss << "\\\\";
        break;
      case '"':
        oss << "\\\"";
        break;
      case '\n':
        oss << "\\n";
        break;
      case '\r':
        oss << "\\r";
        break;
      case '\t':
        oss << "\\t";
        break;
      default:
        oss << ch;
        break;
    }
  }
  return oss.str();
}

std::string quoted(const std::string& value) {
  return "\"" + escape_json(value) + "\"";
}

}  // namespace

std::string test_status_to_string(const TestStatus status) {
  switch (status) {
    case TestStatus::Pass:
      return "PASS";
    case TestStatus::Fail:
      return "FAIL";
    case TestStatus::Skip:
      return "SKIP";
  }
  return "UNKNOWN";
}

std::string run_report_to_json(const RunReport& report) {
  std::ostringstream oss;
  oss << "{\n";
  oss << "  \"profile\": " << quoted(report.profile) << ",\n";
  oss << "  \"started_at_utc\": " << quoted(report.started_at_utc) << ",\n";
  oss << "  \"total_duration_ms\": " << report.total_duration_ms << ",\n";
  oss << "  \"results\": [\n";

  for (std::size_t i = 0; i < report.results.size(); ++i) {
    const auto& result = report.results[i];
    oss << "    {\n";
    oss << "      \"name\": " << quoted(result.name) << ",\n";
    oss << "      \"status\": " << quoted(test_status_to_string(result.status))
        << ",\n";
    oss << "      \"duration_ms\": " << result.duration_ms << ",\n";
    oss << "      \"message\": " << quoted(result.message) << ",\n";
    oss << "      \"metadata\": {";

    std::size_t field_index = 0;
    for (const auto& field : result.metadata) {
      if (field_index == 0) {
        oss << "\n";
      } else {
        oss << ",\n";
      }
      oss << "        " << quoted(field.first) << ": " << quoted(field.second);
      ++field_index;
    }

    if (!result.metadata.empty()) {
      oss << "\n      ";
    }

    oss << "}\n";
    oss << "    }";
    if (i + 1 < report.results.size()) {
      oss << ",";
    }
    oss << "\n";
  }

  oss << "  ]\n";
  oss << "}\n";

  return oss.str();
}

bool write_run_report_json(const RunReport& report, const std::string& path,
                           std::string& error_message) {
  std::ofstream out(path);
  if (!out) {
    error_message = "Failed to open output file: " + path;
    return false;
  }

  out << run_report_to_json(report);
  if (!out.good()) {
    error_message = "Failed to write JSON report: " + path;
    return false;
  }

  return true;
}

}  // namespace diagcore
