#include <sstream>
#include <unordered_map>

#include "diagcore/system_utils.hpp"
#include "diagcore/test_registry.hpp"

namespace {

class CpuFeatureTopologyTest final : public diagcore::Test {
 public:
  std::string name() const override { return "cpu-feature-topology"; }

  std::string description() const override {
    return "Inspect CPU vendor/model/topology and key feature flags from /proc";
  }

  diagcore::TestResult run() override {
    diagcore::TestResult result;
    result.name = name();
    result.status = diagcore::TestStatus::Fail;

    std::string cpuinfo;
    if (!diagcore::read_file("/proc/cpuinfo", cpuinfo)) {
      result.message = "Unable to read /proc/cpuinfo";
      return result;
    }

    std::istringstream stream(cpuinfo);
    std::string line;

    std::size_t logical_cpu_count = 0;
    std::unordered_map<std::string, std::string> fields;

    while (std::getline(stream, line)) {
      if (line.empty()) {
        continue;
      }
      const auto colon = line.find(':');
      if (colon == std::string::npos) {
        continue;
      }
      const std::string key = diagcore::trim(line.substr(0, colon));
      const std::string value = diagcore::trim(line.substr(colon + 1));
      if (!key.empty() && fields.find(key) == fields.end()) {
        fields[key] = value;
      }
      if (key == "processor") {
        ++logical_cpu_count;
      }
    }

    std::string vendor = fields["vendor_id"];
    if (vendor.empty()) {
      vendor = fields["CPU implementer"];
    }

    std::string model_name = fields["model name"];
    if (model_name.empty()) {
      model_name = fields["Processor"];
    }
    if (model_name.empty()) {
      model_name = fields["Hardware"];
    }

    std::string flags = fields["flags"];
    if (flags.empty()) {
      flags = fields["Features"];
    }

    std::string online_cpus;
    std::string online_raw;
    if (diagcore::read_file("/sys/devices/system/cpu/online", online_raw)) {
      online_cpus = diagcore::trim(online_raw);
    }

    result.metadata["logical_cpu_count"] = std::to_string(logical_cpu_count);
    result.metadata["vendor_id"] = vendor;
    result.metadata["model_name"] = model_name;
    result.metadata["online_cpus"] = online_cpus;

    const bool has_vmx = flags.find("vmx") != std::string::npos;
    const bool has_svm = flags.find("svm") != std::string::npos;
    const bool has_avx = flags.find("avx") != std::string::npos;
    const bool has_avx2 = flags.find("avx2") != std::string::npos;
    result.metadata["feature_vmx"] = has_vmx ? "true" : "false";
    result.metadata["feature_svm"] = has_svm ? "true" : "false";
    result.metadata["feature_avx"] = has_avx ? "true" : "false";
    result.metadata["feature_avx2"] = has_avx2 ? "true" : "false";

    if (logical_cpu_count == 0) {
      result.message = "No logical CPUs detected in /proc/cpuinfo";
      return result;
    }

    result.status = diagcore::TestStatus::Pass;
    result.message = "CPU topology and flags collected";
    return result;
  }
};

REGISTER_DIAG_TEST(CpuFeatureTopologyTest);

}  // namespace
