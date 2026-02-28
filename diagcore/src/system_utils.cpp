#include "diagcore/system_utils.hpp"

#include <array>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <sys/wait.h>

namespace diagcore {

std::string trim(const std::string& value) {
  const auto first = value.find_first_not_of(" \t\r\n");
  if (first == std::string::npos) {
    return "";
  }
  const auto last = value.find_last_not_of(" \t\r\n");
  return value.substr(first, last - first + 1);
}

bool file_exists(const std::string& path) {
  return std::filesystem::exists(path);
}

bool read_file(const std::string& path, std::string& content) {
  std::ifstream in(path);
  if (!in) {
    return false;
  }
  std::ostringstream buffer;
  buffer << in.rdbuf();
  content = buffer.str();
  return true;
}

std::vector<std::string> read_lines(const std::string& path,
                                    const std::size_t max_lines) {
  std::vector<std::string> lines;
  std::ifstream in(path);
  if (!in) {
    return lines;
  }

  std::string line;
  while (std::getline(in, line)) {
    lines.push_back(line);
    if (max_lines > 0 && lines.size() >= max_lines) {
      break;
    }
  }

  return lines;
}

CommandResult run_command(const std::string& command,
                          const std::size_t max_output_bytes) {
  CommandResult result;
  // Execute inside a subshell so stderr redirection also applies to pipelines.
  const std::string full_command = "( " + command + " ) 2>&1";

  FILE* pipe = popen(full_command.c_str(), "r");
  if (!pipe) {
    result.output = "popen failed";
    return result;
  }

  std::array<char, 512> buffer{};
  while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe) != nullptr) {
    if (result.output.size() >= max_output_bytes) {
      break;
    }
    result.output.append(buffer.data());
  }

  const int raw_exit = pclose(pipe);
  if (WIFEXITED(raw_exit)) {
    result.exit_code = WEXITSTATUS(raw_exit);
  } else {
    result.exit_code = -1;
  }

  return result;
}

}  // namespace diagcore
