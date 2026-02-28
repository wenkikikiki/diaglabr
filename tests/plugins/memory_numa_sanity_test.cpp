#include <chrono>
#include <cstring>
#include <filesystem>
#include <sstream>
#include <vector>

#include "diagcore/system_utils.hpp"
#include "diagcore/test_registry.hpp"

namespace {

std::string extract_meminfo_value(const std::string& key,
                                  const std::vector<std::string>& lines) {
  for (const auto& line : lines) {
    if (line.rfind(key, 0) == 0) {
      const auto colon = line.find(':');
      if (colon != std::string::npos) {
        return diagcore::trim(line.substr(colon + 1));
      }
    }
  }
  return "unknown";
}

std::size_t count_numa_nodes() {
  const std::filesystem::path root("/sys/devices/system/node");
  if (!std::filesystem::exists(root)) {
    return 0;
  }

  std::size_t count = 0;
  for (const auto& entry : std::filesystem::directory_iterator(root)) {
    const auto name = entry.path().filename().string();
    if (name.rfind("node", 0) == 0) {
      ++count;
    }
  }
  return count;
}

double measure_memcpy_gbps() {
  constexpr std::size_t bytes = 64 * 1024 * 1024;
  constexpr int iterations = 8;

  std::vector<unsigned char> source(bytes, 0xAB);
  std::vector<unsigned char> destination(bytes, 0x00);

  const auto start = std::chrono::steady_clock::now();
  for (int i = 0; i < iterations; ++i) {
    std::memcpy(destination.data(), source.data(), bytes);
  }
  const auto end = std::chrono::steady_clock::now();

  const double seconds =
      std::chrono::duration_cast<std::chrono::duration<double>>(end - start)
          .count();

  if (seconds <= 0.0) {
    return 0.0;
  }

  const double total_bytes = static_cast<double>(bytes) * iterations;
  return total_bytes / seconds / (1000.0 * 1000.0 * 1000.0);
}

class MemoryNumaSanityTest final : public diagcore::Test {
 public:
  std::string name() const override { return "memory-numa-sanity"; }

  std::string description() const override {
    return "Collect memory basics, NUMA node count, and read-only memcpy microbench";
  }

  diagcore::TestResult run() override {
    diagcore::TestResult result;
    result.name = name();
    result.status = diagcore::TestStatus::Fail;

    const auto meminfo_lines = diagcore::read_lines("/proc/meminfo");
    if (meminfo_lines.empty()) {
      result.message = "Unable to read /proc/meminfo";
      return result;
    }

    const auto mem_total = extract_meminfo_value("MemTotal", meminfo_lines);
    const auto hugepages_total =
        extract_meminfo_value("HugePages_Total", meminfo_lines);
    const std::size_t numa_nodes = count_numa_nodes();
    const double memcpy_gbps = measure_memcpy_gbps();

    std::ostringstream bandwidth;
    bandwidth.setf(std::ios::fixed);
    bandwidth.precision(2);
    bandwidth << memcpy_gbps;

    result.metadata["mem_total"] = mem_total;
    result.metadata["hugepages_total"] = hugepages_total;
    result.metadata["numa_nodes"] = std::to_string(numa_nodes);
    result.metadata["memcpy_gbps"] = bandwidth.str();

    result.status = diagcore::TestStatus::Pass;
    result.message = "Memory and NUMA snapshot collected";
    return result;
  }
};

REGISTER_DIAG_TEST(MemoryNumaSanityTest);

}  // namespace
