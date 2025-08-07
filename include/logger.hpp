#pragma once

#include <string>
#include <memory>
#include <chrono>

namespace logger {

enum class LogLevel {
    DEBUG = 0,
    INFO = 1,
    ERROR = 2
};

class LoggerImpl;
class SocketLoggerImpl;

class Logger {
public:
    Logger(const std::string& logFileName, LogLevel defaultLevel = LogLevel::INFO);
    
    ~Logger();
    
    Logger(const Logger& other) = delete;
    Logger& operator=(const Logger& other) = delete;
    
    Logger(Logger&& other) noexcept;
    Logger& operator=(Logger&& other) noexcept;
    
    void log(const std::string& message, LogLevel level = LogLevel::INFO);
    void debug(const std::string& message);
    void info(const std::string& message);
    void error(const std::string& message);
    
    void setDefaultLevel(LogLevel level);
    LogLevel getDefaultLevel() const;
    
    void enableSocketLogging(const std::string& host, int port);
    void disableSocketLogging();

private:
    std::unique_ptr<LoggerImpl> pImpl;
};

std::string levelToString(LogLevel level);
LogLevel stringToLevel(const std::string& levelStr);

} // namespace logger
