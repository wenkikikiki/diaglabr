#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "diagcore/json_utils.hpp"
#include "diagcore/runner.hpp"
#include "diagcore/system_utils.hpp"
#include "diagcore/test_registry.hpp"

namespace {

void print_usage() {
  std::cout
      << "DiagLab CLI\n"
      << "Usage:\n"
      << "  diaglabr list\n"
      << "  diaglabr run [--profile NAME] [--json PATH] [--bundle PATH] "
         "[--only TEST1,TEST2]\n"
      << "\nProfiles:\n"
      << "  default         Full diagnostics suite\n"
      << "  customer-repro  Full diagnostics + reproducibility bundle flow\n"
      << "  quick           Fast subset for smoke checks\n";
}

std::vector<std::string> split_csv(const std::string& raw) {
  std::vector<std::string> values;
  std::stringstream ss(raw);
  std::string item;
  while (std::getline(ss, item, ',')) {
    if (!item.empty()) {
      values.push_back(item);
    }
  }
  return values;
}

std::vector<std::string> dedupe_preserving_order(
    const std::vector<std::string>& values) {
  std::vector<std::string> output;
  std::set<std::string> seen;
  for (const auto& value : values) {
    if (seen.insert(value).second) {
      output.push_back(value);
    }
  }
  return output;
}

std::vector<std::string> tests_for_profile(const std::string& profile,
                                           bool& known_profile) {
  known_profile = true;
  if (profile == "default" || profile == "customer-repro") {
    return {
        "cpu-feature-topology",
        "memory-numa-sanity",
        "pcie-topology-link-health",
        "linux-driver-health-snapshot",
        "gpu-smoke",
    };
  }
  if (profile == "quick") {
    return {
        "cpu-feature-topology",
        "linux-driver-health-snapshot",
    };
  }

  known_profile = false;
  return {};
}

std::string status_to_bracketed(const diagcore::TestStatus status) {
  return "[" + diagcore::test_status_to_string(status) + "]";
}

bool write_text_file(const std::filesystem::path& path,
                     const std::string& content) {
  std::ofstream out(path);
  if (!out) {
    return false;
  }
  out << content;
  return out.good();
}

bool capture_command_to_file(const std::filesystem::path& output_path,
                             const std::string& command,
                             const std::string& title,
                             std::string& error_message) {
  const auto result = diagcore::run_command(command, 2 * 1024 * 1024);

  std::ostringstream content;
  content << "# " << title << "\n";
  content << "$ " << command << "\n";
  content << "exit_code=" << result.exit_code << "\n\n";
  content << result.output;

  if (!write_text_file(output_path, content.str())) {
    error_message = "Failed to write bundle snapshot: " + output_path.string();
    return false;
  }
  return true;
}

std::string shell_quote(const std::string& input) {
  std::string out = "'";
  for (const char c : input) {
    if (c == '\'') {
      out += "'\\''";
    } else {
      out.push_back(c);
    }
  }
  out += "'";
  return out;
}

bool create_repro_bundle(const diagcore::RunReport& report,
                         const std::string& bundle_path,
                         std::string& error_message) {
  namespace fs = std::filesystem;

  const auto timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                             std::chrono::system_clock::now().time_since_epoch())
                             .count();

  const fs::path workspace =
      fs::temp_directory_path() / ("diaglabr_bundle_" + std::to_string(timestamp));

  std::error_code ec;
  fs::create_directories(workspace, ec);
  if (ec) {
    error_message = "Failed to create bundle workspace: " + ec.message();
    return false;
  }

  const fs::path bundle_file_path(bundle_path);
  if (bundle_file_path.has_parent_path()) {
    fs::create_directories(bundle_file_path.parent_path(), ec);
    if (ec) {
      error_message = "Failed to create bundle parent directory: " + ec.message();
      fs::remove_all(workspace, ec);
      return false;
    }
  }

  std::string report_write_error;
  if (!diagcore::write_run_report_json(report, (workspace / "results.json").string(),
                                       report_write_error)) {
    error_message = report_write_error;
    fs::remove_all(workspace, ec);
    return false;
  }

  std::vector<std::tuple<std::string, std::string, std::string>> snapshots = {
      {"uname.txt", "uname -a", "Kernel and host information"},
      {"cpuinfo.txt", "cat /proc/cpuinfo", "CPU inventory"},
      {"meminfo.txt", "cat /proc/meminfo", "Memory inventory"},
      {"pci_inventory.txt",
       "(command -v lspci >/dev/null && lspci -Dnn) || echo 'lspci unavailable'",
       "PCIe inventory"},
      {"dmesg_filtered.txt",
       "set -o pipefail; dmesg | grep -Ei 'amdgpu|pcie|aer|mce|edac|gpu|xid' | "
       "tail -n 300",
       "Filtered kernel diagnostics"},
      {"tool_versions.txt",
       "(g++ --version | head -n 1); (python3 --version 2>/dev/null || true); "
       "(git --version)",
       "Toolchain versions"},
  };

  for (const auto& snapshot : snapshots) {
    const fs::path output_file = workspace / std::get<0>(snapshot);
    if (!capture_command_to_file(output_file, std::get<1>(snapshot),
                                 std::get<2>(snapshot), error_message)) {
      fs::remove_all(workspace, ec);
      return false;
    }
  }

  std::ostringstream manifest;
  manifest << "profile=" << report.profile << "\n";
  manifest << "started_at_utc=" << report.started_at_utc << "\n";
  manifest << "total_duration_ms=" << report.total_duration_ms << "\n";
  manifest << "tests=" << report.results.size() << "\n";
  if (!write_text_file(workspace / "manifest.txt", manifest.str())) {
    error_message = "Failed to write bundle manifest";
    fs::remove_all(workspace, ec);
    return false;
  }

  const std::string tar_command =
      "tar -czf " + shell_quote(bundle_path) + " -C " +
      shell_quote(workspace.string()) + " .";

  const auto tar_result = diagcore::run_command(tar_command, 2 * 1024 * 1024);

  fs::remove_all(workspace, ec);

  if (tar_result.exit_code != 0) {
    error_message = "Failed to create tar bundle: " + diagcore::trim(tar_result.output);
    return false;
  }

  return true;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 2) {
    print_usage();
    return 0;
  }

  const std::string command = argv[1];

  if (command == "list") {
    const auto names = diagcore::TestRegistry::instance().names();
    if (names.empty()) {
      std::cout << "No tests registered\n";
      return 0;
    }
    for (const auto& name : names) {
      std::cout << name << "\n";
    }
    return 0;
  }

  if (command == "run") {
    std::string profile = "default";
    std::string json_path;
    std::string bundle_path;
    std::vector<std::string> explicit_test_names;

    for (int i = 2; i < argc; ++i) {
      const std::string arg = argv[i];
      if (arg == "--profile" && i + 1 < argc) {
        profile = argv[++i];
      } else if (arg == "--json" && i + 1 < argc) {
        json_path = argv[++i];
      } else if (arg == "--bundle" && i + 1 < argc) {
        bundle_path = argv[++i];
      } else if (arg == "--only" && i + 1 < argc) {
        const auto names = split_csv(argv[++i]);
        explicit_test_names.insert(explicit_test_names.end(), names.begin(),
                                   names.end());
      } else if (arg == "--help") {
        print_usage();
        return 0;
      } else {
        std::cerr << "Unknown argument: " << arg << "\n";
        return 2;
      }
    }

    explicit_test_names = dedupe_preserving_order(explicit_test_names);

    bool known_profile = false;
    std::vector<std::string> test_names;
    if (explicit_test_names.empty()) {
      test_names = tests_for_profile(profile, known_profile);
      if (!known_profile) {
        std::cerr << "Unknown profile: " << profile << "\n";
        return 2;
      }
    } else {
      test_names = explicit_test_names;
    }

    const auto report = diagcore::run_tests(test_names, profile);

    std::size_t pass_count = 0;
    std::size_t fail_count = 0;
    std::size_t skip_count = 0;
    for (const auto& result : report.results) {
      if (result.status == diagcore::TestStatus::Pass) {
        ++pass_count;
      } else if (result.status == diagcore::TestStatus::Fail) {
        ++fail_count;
      } else {
        ++skip_count;
      }
      std::cout << status_to_bracketed(result.status) << " " << result.name
                << " (" << result.duration_ms << " ms)";
      if (!result.message.empty()) {
        std::cout << " - " << result.message;
      }
      std::cout << "\n";
    }

    std::cout << "Profile: " << report.profile << "\n";
    std::cout << "Tests run: " << report.results.size() << "\n";
    std::cout << "PASS=" << pass_count << " FAIL=" << fail_count
              << " SKIP=" << skip_count << "\n";

    if (!json_path.empty()) {
      std::string error_message;
      if (!diagcore::write_run_report_json(report, json_path, error_message)) {
        std::cerr << error_message << "\n";
        return 1;
      }
      std::cout << "Wrote JSON report: " << json_path << "\n";
    }

    if (!bundle_path.empty()) {
      std::string error_message;
      if (!create_repro_bundle(report, bundle_path, error_message)) {
        std::cerr << error_message << "\n";
        return 1;
      }
      std::cout << "Wrote repro bundle: " << bundle_path << "\n";
    }

    return fail_count == 0 ? 0 : 1;
  }

  print_usage();
  return 2;
}
