#include "../include/logger.hpp"
#include <iostream>
#include <string>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <chrono>
#include <sstream>
#include <algorithm>
#include <cctype>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#endif

using namespace logger;

class MessageQueue {
public:
    struct LogMessage {
        std::string message;
        LogLevel level;
        
        LogMessage(const std::string& msg, LogLevel lvl) 
            : message(msg), level(lvl) {}
    };
    
    void push(const std::string& message, LogLevel level) {
        std::lock_guard<std::mutex> lock(mutex_);
        queue_.emplace(message, level);
        condition_.notify_one();
    }
    
    bool pop(LogMessage& msg) {
        std::unique_lock<std::mutex> lock(mutex_);
        condition_.wait(lock, [this] { return !queue_.empty() || stop_; });
        
        if (queue_.empty() && stop_) {
            return false;
        }
        
        msg = queue_.front();
        queue_.pop();
        return true;
    }
    
    void stop() {
        std::lock_guard<std::mutex> lock(mutex_);
        stop_ = true;
        condition_.notify_all();
    }
    
private:
    std::queue<LogMessage> queue_;
    std::mutex mutex_;
    std::condition_variable condition_;
    std::atomic<bool> stop_{false};
};

void loggingWorker(Logger& logger, MessageQueue& queue) {
    std::cout << "Logging worker thread started" << std::endl;
    
    MessageQueue::LogMessage msg("", LogLevel::INFO);
    while (queue.pop(msg)) {
        try {
            logger.log(msg.message, msg.level);
            std::cout << "Message logged: [" << levelToString(msg.level) << "] " << msg.message << std::endl;
        } catch (const std::exception& e) {
            std::cerr << "Error logging message: " << e.what() << std::endl;
        }
    }
    
    std::cout << "Logging worker thread stopped" << std::endl;
}

LogLevel parseLogLevel(const std::string& levelStr) {
    std::string upper = levelStr;
    std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);
    
    if (upper == "DEBUG" || upper == "D") return static_cast<LogLevel>(0);
    if (upper == "INFO" || upper == "I") return static_cast<LogLevel>(1);
    if (upper == "ERROR" || upper == "E") return static_cast<LogLevel>(2);
    
    return static_cast<LogLevel>(1);
}

void showUsage(const std::string& programName) {
    std::cout << "Usage: " << programName << " <log_file> [default_level]" << std::endl;
    std::cout << "  log_file: Path to the log file" << std::endl;
    std::cout << "  default_level: DEBUG, INFO, or ERROR (default: INFO)" << std::endl;
    std::cout << std::endl;
    std::cout << "Interactive Commands:" << std::endl;
    std::cout << "  <message> [level] - Log a message with optional level" << std::endl;
    std::cout << "  socket <host> <port> - Enable socket logging" << std::endl;
    std::cout << "  nosocket - Disable socket logging" << std::endl;
    std::cout << "  help              - Show this help" << std::endl;
    std::cout << "  quit              - Exit the application" << std::endl;
    std::cout << "  status            - Show current logger status" << std::endl;
    std::cout << std::endl;
}

void showStatus(const Logger& logger) {
    std::cout << "=== Logger Status ===" << std::endl;
    std::cout << "Default level: " << levelToString(logger.getDefaultLevel()) << std::endl;
    std::cout << "===================" << std::endl;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Error: Log file path is required" << std::endl;
        showUsage(argv[0]);
        return 1;
    }
    
    std::string logFile = argv[1];
    LogLevel defaultLevel = LogLevel::INFO;
    
    if (argc >= 3) {
        defaultLevel = parseLogLevel(argv[2]);
    }
    
#ifdef _WIN32
    // Initialize Winsock
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "Failed to initialize Winsock" << std::endl;
        return 1;
    }
#endif
    
    try {
        Logger logger(logFile, defaultLevel);
        std::cout << "=== Console Logging Application ===" << std::endl;
        std::cout << "Log file: " << logFile << std::endl;
        std::cout << "Default level: " << levelToString(defaultLevel) << std::endl;
        std::cout << "Type 'help' for available commands" << std::endl;
        std::cout << std::endl;
        
        MessageQueue messageQueue;
        std::thread workerThread(loggingWorker, std::ref(logger), std::ref(messageQueue));
        
        std::string input;
        while (true) {
            std::cout << "> ";
            std::getline(std::cin, input);
            
            if (input.empty()) {
                continue;
            }
            
            if (input == "quit" || input == "exit") {
                break;
            } else if (input == "help") {
                showUsage(argv[0]);
            } else if (input == "status") {
                showStatus(logger);
            } else if (input.substr(0, 6) == "socket") {
                std::istringstream iss(input);
                std::string cmd, host;
                int port;
                iss >> cmd >> host >> port;
                if (host.empty() || port == 0) {
                    std::cout << "Usage: socket <host> <port>" << std::endl;
                } else {
                    try {
                        logger.enableSocketLogging(host, port);
                        std::cout << "Socket logging enabled for " << host << ":" << port << std::endl;
                    } catch (const std::exception& e) {
                        std::cerr << "Failed to enable socket logging: " << e.what() << std::endl;
                    }
                }
            } else if (input == "nosocket") {
                try {
                    logger.disableSocketLogging();
                    std::cout << "Socket logging disabled" << std::endl;
                } catch (const std::exception& e) {
                    std::cerr << "Failed to disable socket logging: " << e.what() << std::endl;
                }
            } else {
                size_t lastSpace = input.find_last_of(' ');
                if (lastSpace != std::string::npos) {
                    std::string potentialLevel = input.substr(lastSpace + 1);
                    std::string upperLevel = potentialLevel;
                    std::transform(upperLevel.begin(), upperLevel.end(), upperLevel.begin(), ::toupper);
                    
                    if (upperLevel == "DEBUG" || upperLevel == "INFO" || upperLevel == "ERROR" ||
                        upperLevel == "D" || upperLevel == "I" || upperLevel == "E") {
                        std::string message = input.substr(0, lastSpace);
                        LogLevel level = parseLogLevel(potentialLevel);
                        messageQueue.push(message, level);
                    } else {
                        messageQueue.push(input, defaultLevel);
                    }
                } else {
                    messageQueue.push(input, defaultLevel);
                }
            }
        }
        
        std::cout << "Stopping application..." << std::endl;
        messageQueue.stop();
        if (workerThread.joinable()) {
            workerThread.join();
        }
        
        std::cout << "Application stopped successfully" << std::endl;
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }
    
#ifdef _WIN32
    WSACleanup();
#endif
}


