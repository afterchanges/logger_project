#include "../include/logger.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cassert>
#include <filesystem>

using namespace logger;

std::string readLogFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        return "";
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

int countLogEntries(const std::string& logContent, const std::string& level) {
    int count = 0;
    size_t pos = 0;
    std::string searchStr = "[" + level + "]";
    
    while ((pos = logContent.find(searchStr, pos)) != std::string::npos) {
        count++;
        pos += searchStr.length();
    }
    
    return count;
}

void testBasicLogging() {
    std::cout << "Testing basic logging..." << std::endl;
    
    const std::string testLogFile = "logs/test_basic.log";
    std::filesystem::remove(testLogFile);
    
    Logger logger(testLogFile, LogLevel::INFO);
    
    logger.debug("Debug message");
    logger.info("Info message");
    logger.error("Error message");
    
    std::string logContent = readLogFile(testLogFile);
    
    assert(countLogEntries(logContent, "DEBUG") == 0);
    assert(countLogEntries(logContent, "INFO") == 1);
    assert(countLogEntries(logContent, "ERROR") == 1);
    
    std::cout << "✓ Basic logging test passed" << std::endl;
}

void testLogLevelFiltering() {
    std::cout << "Testing log level filtering..." << std::endl;
    
    const std::string testLogFile = "logs/test_levels.log";
    std::filesystem::remove(testLogFile);
    
    Logger logger(testLogFile, LogLevel::ERROR);
    
    logger.debug("Debug message");
    logger.info("Info message");
    logger.error("Error message");
    
    std::string logContent = readLogFile(testLogFile);
    
    assert(countLogEntries(logContent, "DEBUG") == 0);
    assert(countLogEntries(logContent, "INFO") == 0);
    assert(countLogEntries(logContent, "ERROR") == 1);
    
    std::cout << "✓ Log level filtering test passed" << std::endl;
}

void testLevelConfiguration() {
    std::cout << "Testing level configuration..." << std::endl;
    
    const std::string testLogFile = "logs/test_config.log";
    std::filesystem::remove(testLogFile);
    
    Logger logger(testLogFile, LogLevel::INFO);
    
    assert(logger.getDefaultLevel() == LogLevel::INFO);
    
    logger.debug("Debug message 1");
    logger.info("Info message 1");

    logger.setDefaultLevel(LogLevel::DEBUG);
    assert(logger.getDefaultLevel() == LogLevel::DEBUG);
    
    logger.debug("Debug message 2");
    logger.info("Info message 2");
    
    std::string logContent = readLogFile(testLogFile);
    
    assert(countLogEntries(logContent, "DEBUG") == 1);
    assert(countLogEntries(logContent, "INFO") == 2);
    
    std::cout << "✓ Level configuration test passed" << std::endl;
}

void testTimestampFormat() {
    std::cout << "Testing timestamp format..." << std::endl;
    
    const std::string testLogFile = "logs/test_timestamp.log";
    std::filesystem::remove(testLogFile);
    
    Logger logger(testLogFile, LogLevel::INFO);
    logger.info("Test message");
    
    std::string logContent = readLogFile(testLogFile);
    
    assert(logContent.find("202") != std::string::npos);
    assert(logContent.find(":") != std::string::npos);
    assert(logContent.find(".") != std::string::npos);
    assert(logContent.find("[INFO]") != std::string::npos);
    
    std::cout << "✓ Timestamp format test passed" << std::endl;
}

void testUtilityFunctions() {
    std::cout << "Testing utility functions..." << std::endl;
    
    assert(levelToString(LogLevel::DEBUG) == "DEBUG");
    assert(levelToString(LogLevel::INFO) == "INFO");
    assert(levelToString(LogLevel::ERROR) == "ERROR");
    
    assert(stringToLevel("DEBUG") == LogLevel::DEBUG);
    assert(stringToLevel("INFO") == LogLevel::INFO);
    assert(stringToLevel("ERROR") == LogLevel::ERROR);
    assert(stringToLevel("UNKNOWN") == LogLevel::INFO);
    
    std::cout << "✓ Utility functions test passed" << std::endl;
}

void testErrorHandling() {
    std::cout << "Testing error handling..." << std::endl;
    
    try {
        Logger logger("/invalid/path/to/file.log", LogLevel::INFO);
        assert(false);
    } catch (const std::exception& e) {
        std::cout << "✓ Invalid file path handled correctly: " << e.what() << std::endl;
    }
    
    std::cout << "✓ Error handling test passed" << std::endl;
}

int main() {
    std::cout << "=== Logger Library Tests ===" << std::endl;
    
    std::filesystem::create_directories("logs");
    
    try {
        testBasicLogging();
        testLogLevelFiltering();
        testLevelConfiguration();
        testTimestampFormat();
        testUtilityFunctions();
        testErrorHandling();
        
        std::cout << "\n=== All tests passed! ===" << std::endl;
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "Test failed: " << e.what() << std::endl;
        return 1;
    }
}
