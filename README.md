# Logger Library and Statistics Collector

A C++ logging library with file and socket logging capabilities, plus a statistics collection application that receives log data via sockets.

## Features

### Logger Library
- **File Logging**: Write logs to files with timestamps and log levels
- **Socket Logging**: Send logs over TCP sockets to remote applications
- **Log Levels**: DEBUG, INFO, ERROR with configurable filtering
- **Thread Safety**: Thread-safe logging using mutexes
- **PIMPL Pattern**: Clean interface with implementation hiding
- **Cross-Platform**: Works on Windows and Linux

### Statistics Collector
- **Real-time Statistics**: Collects message counts and length statistics
- **Hourly Tracking**: Maintains rolling window of messages from last hour
- **Dual Trigger System**: Outputs statistics every N messages OR every T seconds if changed
- **Socket Server**: Listens for incoming log messages
- **Configurable Parameters**: Host, port, message trigger, timeout

## Project Structure

```
logger_project/
├── include/
│   └── logger.hpp          # Public interface
├── src/
│   └── logger.cpp          # Implementation
├── app/
│   └── main.cpp            # Interactive logging application
├── tests/
│   └── test_logger.cpp     # Unit tests
├── stats_collector.cpp     # Statistics collection application
├── CMakeLists.txt          # Build configuration
└── README.md              # This file
```

## Building

### Prerequisites
- CMake 3.10 or higher
- C++17 compatible compiler (GCC, Clang, MSVC)
- Windows: MinGW or Visual Studio
- Linux: GCC/G++

### Build Instructions

1. **Clone and navigate to the project:**
   ```bash
   cd logger_project
   ```

2. **Create build directory:**
   ```bash
   mkdir build
   cd build
   ```

3. **Configure and build:**
   ```bash
   # Windows with MinGW
   cmake .. -G "MinGW Makefiles"
   cmake --build .
   
   # Windows with Visual Studio
   cmake .. -G "Visual Studio 17 2022"
   cmake --build . --config Release
   
   # Linux
   cmake .. -G "Unix Makefiles"
   cmake --build .
   ```

### Build Targets
- `logger_static`: Static library
- `logger_shared`: Shared library
- `logger_app`: Interactive logging application
- `logger_tests`: Unit tests
- `stats_collector`: Statistics collection application

## Usage

### 1. Interactive Logging Application

Run the interactive logging application:
```bash
./logger_app.exe logs/test.log INFO
```

**Available Commands:**
- `<message> [level]` - Log a message with optional level
- `socket <host> <port>` - Enable socket logging
- `nosocket` - Disable socket logging
- `help` - Show help
- `quit` - Exit application
- `status` - Show current status

**Example Session:**
```
> socket 127.0.0.1 8888
Socket logging enabled for 127.0.0.1:8888
> Hello world INFO
Message logged: [INFO] Hello world
> Debug message DEBUG
Message logged: [DEBUG] Debug message
> Error occurred ERROR
Message logged: [ERROR] Error occurred
```

### 2. Statistics Collector

Run the statistics collector:
```bash
./stats_collector.exe <host> <port> <message_trigger> <timeout_seconds>
```

**Parameters:**
- `host`: Socket server host (e.g., localhost)
- `port`: Socket server port (e.g., 8888)
- `message_trigger`: Output statistics after N messages
- `timeout_seconds`: Output statistics after T seconds if changed

**Example:**
```bash
./stats_collector.exe localhost 8888 5 10
```

### 3. Complete System Test

1. **Start the statistics collector:**
   ```bash
   ./stats_collector.exe localhost 8888 5 10
   ```

2. **In another terminal, run the logging application:**
   ```bash
   ./logger_app.exe logs/test.log INFO
   ```

3. **Enable socket logging:**
   ```
   > socket 127.0.0.1 8888
   ```

4. **Send test messages:**
   ```
   > Hello world INFO
   > Debug message DEBUG
   > Error occurred ERROR
   ```

5. **Watch the statistics collector output:**
   ```
   === Statistics Report ===
   Timestamp: 2025-08-08 02:25:48.912
   
   Message Count Statistics:
     Total messages: 5
     Messages by level:
       DEBUG: 1
       INFO: 2
       ERROR: 2
     Messages in last hour: 5
   
   Message Length Statistics:
     Minimum length: 9
     Maximum length: 16
     Average length: 12.50
   =========================
   ```

## API Reference

### Logger Class

```cpp
#include "logger.hpp"

// Create logger
Logger logger("logs/app.log", LogLevel::INFO);

// Log messages
logger.debug("Debug message");
logger.info("Info message");
logger.error("Error message");

// Configure logging
logger.setDefaultLevel(LogLevel::DEBUG);
logger.enableSocketLogging("localhost", 8888);
logger.disableSocketLogging();
```

### Log Levels
- `LogLevel::DEBUG` (0): Debug messages
- `LogLevel::INFO` (1): Information messages
- `LogLevel::ERROR` (2): Error messages

### Utility Functions
- `levelToString(LogLevel level)` - Convert level to string
- `stringToLevel(const std::string& levelStr)` - Convert string to level

## Testing

### Run Unit Tests
```bash
./logger_tests.exe
```

### Test Socket Functionality
1. Start statistics collector
2. Run logging application
3. Enable socket logging
4. Send test messages
5. Verify statistics output

## Cross-Platform Support

### Windows
- **MinGW/GCC**: Use `-G "MinGW Makefiles"`
- **Visual Studio**: Use `-G "Visual Studio 17 2022"`
- **Winsock**: Automatically initialized in applications

### Linux/WSL
- **GCC/G++**: Use `-G "Unix Makefiles"`
- **POSIX Sockets**: Standard socket API

## Troubleshooting

### Common Issues and how to solve

1. **"Invalid address: localhost"**
   - Use IP address instead: `127.0.0.1`
   - Check DNS resolution

### Port Conflicts
If port 8888 is in use, try different ports:
```bash
./stats_collector.exe localhost 9999 5 10
./logger_app.exe logs/test.log INFO
# Then: socket 127.0.0.1 9999
```

## Implementation Details

### Logger Library
- **PIMPL Pattern**: Clean interface with implementation hiding
- **Thread Safety**: Mutex-protected operations
- **Cross-Platform Sockets**: Conditional compilation for Windows/Linux
- **File I/O**: Buffered file writing with flush on each log

### Statistics Collector
- **Real-time Processing**: Immediate statistics updates
- **Memory Management**: Automatic cleanup of old messages
- **Thread Safety**: Mutex-protected statistics updates
- **Configurable Triggers**: Message count and timeout-based output
