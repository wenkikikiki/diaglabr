#include <regex>
#include <sstream>
#include <vector>

#include "diagcore/system_utils.hpp"
#include "diagcore/test_registry.hpp"

namespace {

std::size_t count_non_empty_lines(const std::string& blob) {
  std::istringstream stream(blob);
  std::size_t count = 0;
  std::string line;
  while (std::getline(stream, line)) {
    if (!diagcore::trim(line).empty()) {
      ++count;
    }
  }
  return count;
}

std::string first_link_status_line(const std::string& lspci_verbose_output) {
  std::istringstream stream(lspci_verbose_output);
  std::string line;
  while (std::getline(stream, line)) {
    if (line.find("LnkSta:") != std::string::npos) {
      return diagcore::trim(line);
    }
  }
  return "not found";
}

class PcieTopologyLinkHealthTest final : public diagcore::Test {
 public:
  std::string name() const override { return "pcie-topology-link-health"; }

  std::string description() const override {
    return "Enumerate PCIe devices and summarize link/AER related health hints";
  }

  diagcore::TestResult run() override {
    diagcore::TestResult result;
    result.name = name();

    const auto lspci_check = diagcore::run_command("command -v lspci");
    if (lspci_check.exit_code != 0) {
      result.status = diagcore::TestStatus::Skip;
      result.message = "lspci not installed";
      return result;
    }

    const auto inventory = diagcore::run_command("lspci -Dnn");
    if (inventory.exit_code != 0) {
      result.status = diagcore::TestStatus::Fail;
      result.message = "lspci -Dnn failed";
      result.metadata["inventory_error"] = diagcore::trim(inventory.output);
      return result;
    }

    const auto verbose = diagcore::run_command("lspci -vv");
    const auto aer_logs =
        diagcore::run_command("dmesg | grep -Ei 'AER|pcie.*error' | tail -n 20");

    const std::size_t device_count = count_non_empty_lines(inventory.output);
    const std::string first_link_line = first_link_status_line(verbose.output);
    const std::size_t aer_lines = count_non_empty_lines(aer_logs.output);

    result.metadata["pcie_device_count"] = std::to_string(device_count);
    result.metadata["first_link_status"] = first_link_line;
    result.metadata["aer_log_line_count"] = std::to_string(aer_lines);

    if (device_count == 0) {
      result.status = diagcore::TestStatus::Fail;
      result.message = "No PCIe devices returned by lspci";
      return result;
    }

    result.status = diagcore::TestStatus::Pass;
    result.message = "PCIe inventory captured";
    return result;
  }
};

REGISTER_DIAG_TEST(PcieTopologyLinkHealthTest);

}  // namespace
