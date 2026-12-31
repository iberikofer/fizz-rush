#pragma once
#include <string>
#include <vector>

enum class LogLevel { Info, Warn, Error };

struct LogEntry {
  LogLevel level;
  std::string message;
};

namespace Logger {
void init();
void shutdown();
void log(const std::string &message);
void warn(const std::string &message);
void error(const std::string &message);

const std::vector<LogEntry> &getRecentEntries();
void clearRecentEntries();
} // namespace Logger

