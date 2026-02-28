#ifndef DIAGCORE_SYSTEM_UTILS_HPP
#define DIAGCORE_SYSTEM_UTILS_HPP

#include <string>
#include <vector>

namespace diagcore {

struct CommandResult {
  int exit_code = -1;
  std::string output;
};

std::string trim(const std::string& value);
bool file_exists(const std::string& path);
bool read_file(const std::string& path, std::string& content);
std::vector<std::string> read_lines(const std::string& path,
                                    std::size_t max_lines = 0);
CommandResult run_command(const std::string& command,
                          std::size_t max_output_bytes = 1024 * 1024);

}  // namespace diagcore

#endif
