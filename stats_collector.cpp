#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <chrono>
#include <thread>
#include <mutex>
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <limits>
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

class StatisticsCollector {
public:
    StatisticsCollector(int messageTrigger, int timeoutSeconds)
        : messageTrigger_(messageTrigger)
        , timeoutSeconds_(timeoutSeconds)
        , totalMessages_(0)
        , minLength_(std::numeric_limits<int>::max())
        , maxLength_(0)
        , totalLength_(0)
        , lastOutputTime_(std::chrono::steady_clock::now())
        , lastOutputCount_(0) {
        
        levelCounts_["DEBUG"] = 0;
        levelCounts_["INFO"] = 0;
        levelCounts_["ERROR"] = 0;
    }
    
    void addMessage(const std::string& message) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        auto result = parseLogMessage(message);
        std::string level = result.first;
        std::string content = result.second;
        
        totalMessages_++;
        levelCounts_[level]++;
        
        int messageLength = static_cast<int>(content.length());
        minLength_ = std::min(minLength_, messageLength);
        maxLength_ = std::max(maxLength_, messageLength);
        totalLength_ += messageLength;
        
        // store message with timestamp for hourly statistics
        auto now = std::chrono::steady_clock::now();
        recentMessages_.push_back({now, content, level});
        
        auto oneHourAgo = now - std::chrono::hours(1);
        recentMessages_.erase(
            std::remove_if(recentMessages_.begin(), recentMessages_.end(),
                [oneHourAgo](const MessageRecord& msg) {
                    return msg.timestamp < oneHourAgo;
                }),
            recentMessages_.end()
        );
        
        bool shouldOutput = false;
        
        if (totalMessages_ % messageTrigger_ == 0) {
            shouldOutput = true;
        }
        
        auto timeSinceLastOutput = std::chrono::duration_cast<std::chrono::seconds>(
            now - lastOutputTime_).count();
        
        if (timeSinceLastOutput >= timeoutSeconds_ && 
            (totalMessages_ != lastOutputCount_ || 
             getHourlyMessageCount() != lastHourlyCount_)) {
            shouldOutput = true;
        }
        
        if (shouldOutput) {
            outputStatistics();
            lastOutputTime_ = now;
            lastOutputCount_ = totalMessages_;
            lastHourlyCount_ = getHourlyMessageCount();
        }
    }
    
    void outputStatistics() {
        std::cout << "\n=== Statistics Report ===" << std::endl;
        std::cout << "Timestamp: " << getCurrentTimestamp() << std::endl;
        std::cout << std::endl;
        
        std::cout << "Message Count Statistics:" << std::endl;
        std::cout << "  Total messages: " << totalMessages_ << std::endl;
        std::cout << "  Messages by level:" << std::endl;
        for (const auto& pair : levelCounts_) {
            std::cout << "    " << pair.first << ": " << pair.second << std::endl;
        }
        std::cout << "  Messages in last hour: " << getHourlyMessageCount() << std::endl;
        std::cout << std::endl;
        
        std::cout << "Message Length Statistics:" << std::endl;
        if (totalMessages_ > 0) {
            double avgLength = static_cast<double>(totalLength_) / totalMessages_;
            std::cout << "  Minimum length: " << minLength_ << std::endl;
            std::cout << "  Maximum length: " << maxLength_ << std::endl;
            std::cout << "  Average length: " << std::fixed << std::setprecision(2) << avgLength << std::endl;
        } else {
            std::cout << "  No messages received yet" << std::endl;
        }
        std::cout << "=========================" << std::endl << std::endl;
    }
    
private:
    struct MessageRecord {
        std::chrono::steady_clock::time_point timestamp;
        std::string content;
        std::string level;
    };
    
    std::pair<std::string, std::string> parseLogMessage(const std::string& message) {
        size_t levelStart = message.find('[');
        size_t levelEnd = message.find(']');
        
        if (levelStart != std::string::npos && levelEnd != std::string::npos && levelEnd > levelStart) {
            std::string level = message.substr(levelStart + 1, levelEnd - levelStart - 1);
            std::string content = message.substr(levelEnd + 2);
            return {level, content};
        }
        
        return {"UNKNOWN", message};
    }
    
    int getHourlyMessageCount() {
        auto now = std::chrono::steady_clock::now();
        auto oneHourAgo = now - std::chrono::hours(1);
        
        return std::count_if(recentMessages_.begin(), recentMessages_.end(),
            [oneHourAgo](const MessageRecord& msg) {
                return msg.timestamp >= oneHourAgo;
            });
    }
    
    std::string getCurrentTimestamp() {
        auto now = std::chrono::system_clock::now();
        auto time_t = std::chrono::system_clock::to_time_t(now);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()) % 1000;
        
        std::stringstream ss;
        ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
        ss << '.' << std::setfill('0') << std::setw(3) << ms.count();
        return ss.str();
    }
    
    int messageTrigger_;
    int timeoutSeconds_;
    int totalMessages_;
    int minLength_;
    int maxLength_;
    int totalLength_;
    std::map<std::string, int> levelCounts_;
    std::vector<MessageRecord> recentMessages_;
    std::chrono::steady_clock::time_point lastOutputTime_;
    int lastOutputCount_;
    int lastHourlyCount_;
    std::mutex mutex_;
};

void showUsage(const std::string& programName) {
    std::cout << "Usage: " << programName << " <host> <port> <message_trigger> <timeout_seconds>" << std::endl;
    std::cout << "  host: Socket server host (e.g., localhost)" << std::endl;
    std::cout << "  port: Socket server port (e.g., 8888)" << std::endl;
    std::cout << "  message_trigger: Output statistics after N messages" << std::endl;
    std::cout << "  timeout_seconds: Output statistics after T seconds if changed" << std::endl;
    std::cout << std::endl;
    std::cout << "Example: " << programName << " localhost 8888 10 30" << std::endl;
    std::cout << "  - Outputs statistics every 10 messages or every 30 seconds if changed" << std::endl;
}

int main(int argc, char* argv[]) {
    if (argc != 5) {
        std::cerr << "Error: Invalid number of arguments" << std::endl;
        showUsage(argv[0]);
        return 1;
    }
    
    std::string host = argv[1];
    int port = std::stoi(argv[2]);
    int messageTrigger = std::stoi(argv[3]);
    int timeoutSeconds = std::stoi(argv[4]);

#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "Failed to initialize Winsock" << std::endl;
        return 1;
    }
#endif
    
    try {
        int sockfd = socket(AF_INET, SOCK_STREAM, 0);
        if (sockfd < 0) {
            throw std::runtime_error("Failed to create socket");
        }
        
        // Set socket options
        int opt = 1;
        if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, 
#ifdef _WIN32
            (char*)&opt, sizeof(opt)) < 0) {
#else
            &opt, sizeof(opt)) < 0) {
#endif
            throw std::runtime_error("Failed to set socket options");
        }
        
        // Bind socket
        struct sockaddr_in serverAddr;
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_addr.s_addr = INADDR_ANY;
        serverAddr.sin_port = htons(port);
        
        if (bind(sockfd, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
            throw std::runtime_error("Failed to bind socket");
        }
        
        // Listen for connections
        if (listen(sockfd, 5) < 0) {
            throw std::runtime_error("Failed to listen on socket");
        }
        
        std::cout << "=== Statistics Collector ===" << std::endl;
        std::cout << "Listening on " << host << ":" << port << std::endl;
        std::cout << "Message trigger: " << messageTrigger << std::endl;
        std::cout << "Timeout: " << timeoutSeconds << " seconds" << std::endl;
        std::cout << "Waiting for connections..." << std::endl << std::endl;
        
        StatisticsCollector collector(messageTrigger, timeoutSeconds);
        
        while (true) {
            struct sockaddr_in clientAddr;
            socklen_t clientAddrLen = sizeof(clientAddr);
            
            int clientSockfd = accept(sockfd, (struct sockaddr*)&clientAddr, &clientAddrLen);
            if (clientSockfd < 0) {
                std::cerr << "Failed to accept connection" << std::endl;
                continue;
            }
            
            std::cout << "Connection accepted from " 
                      << inet_ntoa(clientAddr.sin_addr) << ":" 
                      << ntohs(clientAddr.sin_port) << std::endl;
            
            char buffer[1024];
            while (true) {
                int bytesReceived = recv(clientSockfd, buffer, sizeof(buffer) - 1, 0);
                if (bytesReceived <= 0) {
                    break;
                }
                
                buffer[bytesReceived] = '\0';
                std::string message(buffer);
                
                std::cout << "Received: " << message;
                
                collector.addMessage(message);
            }
            
#ifdef _WIN32
            closesocket(clientSockfd);
#else
            close(clientSockfd);
#endif
            std::cout << "Connection closed" << std::endl;
        }
        
#ifdef _WIN32
        closesocket(sockfd);
        WSACleanup();
#else
        close(sockfd);
#endif
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }
    
    return 0;
}
