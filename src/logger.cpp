#ifdef _WIN32
#define _CRT_SECURE_NO_WARNINGS
#endif

#include "../include/logger.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <mutex>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#endif

namespace logger {

class LoggerImpl {
public:
    LoggerImpl(const std::string& logFileName, LogLevel defaultLevel)
        : logFile_(logFileName, std::ios::app)
        , defaultLevel_(defaultLevel)
        , socketEnabled_(false)
        , socketFd_(-1) {
        if (!logFile_.is_open()) {
            throw std::runtime_error("Failed to open log file: " + logFileName);
        }
    }
    
    ~LoggerImpl() {
        if (logFile_.is_open()) {
            logFile_.close();
        }
        if (socketFd_ >= 0) {
#ifdef _WIN32
            closesocket(socketFd_);
#else
            close(socketFd_);
#endif
        }
    }
    
    void log(const std::string& message, LogLevel level) {
        if (level < defaultLevel_) {
            return;
        }
        
        std::lock_guard<std::mutex> lock(mutex_);
        
        std::string logEntry = formatLogEntry(message, level);
        
        if (logFile_.is_open()) {
            logFile_ << logEntry << std::endl;
            logFile_.flush();
        }
        
        if (socketEnabled_ && socketFd_ >= 0) {
            send(socketFd_, logEntry.c_str(), logEntry.length(), 0);
        }
    }
    
    void setDefaultLevel(LogLevel level) {
        std::lock_guard<std::mutex> lock(mutex_);
        defaultLevel_ = level;
    }
    
    LogLevel getDefaultLevel() const {
        return defaultLevel_;
    }
    
    void enableSocketLogging(const std::string& host, int port) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        if (socketFd_ >= 0) {
#ifdef _WIN32
            closesocket(socketFd_);
#else
            close(socketFd_);
#endif
            socketFd_ = -1;
        }
        
        socketFd_ = socket(AF_INET, SOCK_STREAM, 0);
        if (socketFd_ < 0) {
            throw std::runtime_error("Failed to create socket");
        }
        
        struct sockaddr_in serverAddr;
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_port = htons(port);
        
        if (inet_pton(AF_INET, host.c_str(), &serverAddr.sin_addr) <= 0) {
#ifdef _WIN32
            closesocket(socketFd_);
#else
            close(socketFd_);
#endif
            socketFd_ = -1;
            throw std::runtime_error("Invalid address: " + host);
        }
        
        if (connect(socketFd_, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
#ifdef _WIN32
            closesocket(socketFd_);
#else
            close(socketFd_);
#endif
            socketFd_ = -1;
            throw std::runtime_error("Failed to connect to " + host + ":" + std::to_string(port));
        }
        
        socketEnabled_ = true;
    }
    
    void disableSocketLogging() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (socketFd_ >= 0) {
#ifdef _WIN32
            closesocket(socketFd_);
#else
            close(socketFd_);
#endif
            socketFd_ = -1;
        }
        socketEnabled_ = false;
    }

private:
    std::string formatLogEntry(const std::string& message, LogLevel level) {
        auto now = std::chrono::system_clock::now();
        auto time_t = std::chrono::system_clock::to_time_t(now);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()) % 1000;
        
        std::stringstream ss;
        ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
        ss << '.' << std::setfill('0') << std::setw(3) << ms.count();
        ss << " [" << levelToString(level) << "] " << message;
        
        return ss.str();
    }
    
    std::ofstream logFile_;
    LogLevel defaultLevel_;
    bool socketEnabled_;
    int socketFd_;
    mutable std::mutex mutex_;
};

Logger::Logger(const std::string& logFileName, LogLevel defaultLevel)
    : pImpl(std::make_unique<LoggerImpl>(logFileName, defaultLevel)) {}

Logger::~Logger() = default;

Logger::Logger(Logger&& other) noexcept = default;

Logger& Logger::operator=(Logger&& other) noexcept = default;

void Logger::log(const std::string& message, LogLevel level) {
    pImpl->log(message, level);
}

void Logger::debug(const std::string& message) {
    log(message, static_cast<LogLevel>(0));
}

void Logger::info(const std::string& message) {
    log(message, static_cast<LogLevel>(1));
}

void Logger::error(const std::string& message) {
    log(message, static_cast<LogLevel>(2));
}

void Logger::setDefaultLevel(LogLevel level) {
    pImpl->setDefaultLevel(level);
}

LogLevel Logger::getDefaultLevel() const {
    return pImpl->getDefaultLevel();
}

void Logger::enableSocketLogging(const std::string& host, int port) {
    pImpl->enableSocketLogging(host, port);
}

void Logger::disableSocketLogging() {
    pImpl->disableSocketLogging();
}

std::string levelToString(LogLevel level) {
    switch (level) {
        case static_cast<LogLevel>(0): return "DEBUG";
        case static_cast<LogLevel>(1): return "INFO";
        case static_cast<LogLevel>(2): return "ERROR";
        default: return "UNKNOWN";
    }
}

LogLevel stringToLevel(const std::string& levelStr) {
    if (levelStr == "DEBUG") return static_cast<LogLevel>(0);
    if (levelStr == "INFO") return static_cast<LogLevel>(1);
    if (levelStr == "ERROR") return static_cast<LogLevel>(2);
    return static_cast<LogLevel>(1);
}

} // namespace logger
