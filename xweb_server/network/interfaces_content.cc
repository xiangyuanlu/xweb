#include "interfaces_content.h"

#include <string>

std::string StripAllowHotplugDirectives(const std::string &content) {
  const std::string directive = "allow-hotplug";
  std::string filtered;
  size_t line_start = 0;

  while (line_start < content.size()) {
    const size_t line_end = content.find('\n', line_start);
    const size_t line_size =
        line_end == std::string::npos ? content.size() - line_start
                                      : line_end - line_start;
    const std::string line = content.substr(line_start, line_size);
    const size_t first_non_space = line.find_first_not_of(" \t\r");
    const bool is_allow_hotplug =
        first_non_space != std::string::npos &&
        line.compare(first_non_space, directive.size(), directive) == 0;

    if (!is_allow_hotplug) {
      filtered.append(line);
      if (line_end != std::string::npos) {
        filtered.push_back('\n');
      }
    }

    if (line_end == std::string::npos) {
      break;
    }
    line_start = line_end + 1;
  }

  return filtered;
}
