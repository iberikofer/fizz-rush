#include "core/Game.hpp"
#include "core/Logger.hpp"
#include <csignal>
#include <cstdlib>
#include <iomanip>
#include <memory>
#include <sstream>

#ifdef _WIN32
#include <windows.h>
LONG WINAPI unhandledExceptionFilter(EXCEPTION_POINTERS *ep) {
  std::ostringstream oss;
  oss << "CRASH DETECTED: Unhandled Windows Exception! Code: 0x" << std::hex
      << std::uppercase << std::setw(8) << std::setfill('0')
      << ep->ExceptionRecord->ExceptionCode;
  Logger::error(oss.str());
  Logger::shutdown();
  return EXCEPTION_EXECUTE_HANDLER;
}
#else
void signalHandler(int signum) {
  Logger::error("Caught signal: " + std::to_string(signum));
  Logger::shutdown();
  std::exit(signum);
}
#endif

int main() {
  Logger::init();

#ifdef _WIN32
  SetUnhandledExceptionFilter(unhandledExceptionFilter);
#else
  std::signal(SIGSEGV, signalHandler);
  std::signal(SIGABRT, signalHandler);
  std::signal(SIGILL, signalHandler);
  std::signal(SIGFPE, signalHandler);
#endif

  try {
    auto game = std::make_unique<Game>();
    game->run();
  } catch (const std::exception &e) {
    Logger::error(std::string("Fatal Exception: ") + e.what());
  } catch (...) {
    Logger::error("Fatal Unknown Exception");
  }

  Logger::shutdown();
  return 0;
}
