#include <regex>
#include <sstream>

#include "diagcore/system_utils.hpp"
#include "diagcore/test_registry.hpp"

namespace {

std::size_t regex_count(const std::string& source, const std::regex& pattern) {
  std::size_t count = 0;
  auto begin = std::sregex_iterator(source.begin(), source.end(), pattern);
  const auto end = std::sregex_iterator();
  for (auto it = begin; it != end; ++it) {
    ++count;
  }
  return count;
}

class LinuxDriverHealthSnapshotTest final : public diagcore::Test {
 public:
  std::string name() const override { return "linux-driver-health-snapshot"; }

  std::string description() const override {
    return "Scan kernel logs for reset/error signatures linked to GPU/PCIe/MCE";
  }

  diagcore::TestResult run() override {
    diagcore::TestResult result;
    result.name = name();

    const auto dmesg_output =
        diagcore::run_command("set -o pipefail; dmesg | tail -n 2000");
    if (dmesg_output.exit_code != 0 ||
        dmesg_output.output.find("Operation not permitted") !=
            std::string::npos) {
      result.status = diagcore::TestStatus::Skip;
      result.message =
          "dmesg unavailable (permissions or kernel config restrictions)";
      return result;
    }

    const std::regex gpu_reset_pattern(
        "(GPU reset|ring gfx timeout|amdgpu: .*reset|Xid|drm:.*hang)",
        std::regex::icase);
    const std::regex pcie_error_pattern("(AER|pcie .*error|PCIe Bus Error)",
                                        std::regex::icase);
    const std::regex mce_pattern("(MCE|EDAC|machine check)",
                                 std::regex::icase);

    const std::size_t gpu_reset_count =
        regex_count(dmesg_output.output, gpu_reset_pattern);
    const std::size_t pcie_error_count =
        regex_count(dmesg_output.output, pcie_error_pattern);
    const std::size_t mce_count = regex_count(dmesg_output.output, mce_pattern);

    result.metadata["gpu_reset_signatures"] = std::to_string(gpu_reset_count);
    result.metadata["pcie_error_signatures"] = std::to_string(pcie_error_count);
    result.metadata["mce_edac_signatures"] = std::to_string(mce_count);

    if (gpu_reset_count > 0 || mce_count > 0) {
      result.status = diagcore::TestStatus::Fail;
      result.message = "Critical signatures found in kernel logs";
      return result;
    }

    result.status = diagcore::TestStatus::Pass;
    if (pcie_error_count > 0) {
      result.message = "No critical signatures; PCIe warnings found";
    } else {
      result.message = "No GPU/MCE/PCIe error signatures in dmesg window";
    }

    return result;
  }
};

REGISTER_DIAG_TEST(LinuxDriverHealthSnapshotTest);

}  // namespace
