#include <filesystem>

#include "diagcore/system_utils.hpp"
#include "diagcore/test_registry.hpp"

namespace {

bool has_amd_gpu() {
  const std::filesystem::path drm_root("/sys/class/drm");
  if (!std::filesystem::exists(drm_root)) {
    return false;
  }

  for (const auto& entry : std::filesystem::directory_iterator(drm_root)) {
    const auto name = entry.path().filename().string();
    if (name.rfind("card", 0) != 0) {
      continue;
    }

    std::string vendor;
    const auto vendor_path = entry.path().string() + "/device/vendor";
    if (diagcore::read_file(vendor_path, vendor) &&
        diagcore::trim(vendor) == "0x1002") {
      return true;
    }
  }

  return false;
}

class GpuSmokeTest final : public diagcore::Test {
 public:
  std::string name() const override { return "gpu-smoke"; }

  std::string description() const override {
    return "Optional smoke test for AMD GPU runtime presence (ROCm/OpenCL)";
  }

  diagcore::TestResult run() override {
    diagcore::TestResult result;
    result.name = name();

    if (!has_amd_gpu()) {
      result.status = diagcore::TestStatus::Skip;
      result.message = "No AMD GPU detected on this host";
      return result;
    }

    const auto rocminfo_check = diagcore::run_command("command -v rocminfo");
    if (rocminfo_check.exit_code == 0) {
      const auto rocminfo = diagcore::run_command("rocminfo | head -n 30");
      result.metadata["runtime"] = "rocminfo";
      if (rocminfo.exit_code == 0) {
        result.status = diagcore::TestStatus::Pass;
        result.message = "ROCm runtime smoke check passed";
      } else {
        result.status = diagcore::TestStatus::Fail;
        result.message = "rocminfo returned failure";
      }
      return result;
    }

    const auto clinfo_check = diagcore::run_command("command -v clinfo");
    if (clinfo_check.exit_code == 0) {
      const auto clinfo = diagcore::run_command("clinfo | head -n 30");
      result.metadata["runtime"] = "clinfo";
      if (clinfo.exit_code == 0) {
        result.status = diagcore::TestStatus::Pass;
        result.message = "OpenCL runtime smoke check passed";
      } else {
        result.status = diagcore::TestStatus::Fail;
        result.message = "clinfo returned failure";
      }
      return result;
    }

    result.status = diagcore::TestStatus::Skip;
    result.message = "AMD GPU found but rocminfo/clinfo are unavailable";
    return result;
  }
};

REGISTER_DIAG_TEST(GpuSmokeTest);

}  // namespace
