cmake_minimum_required(VERSION 3.10)
project(LoggerProject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# find required packages
find_package(Threads REQUIRED)

# windows-specific libraries
if(WIN32)
    set(WINDOWS_LIBS ws2_32)
endif()

# include paths for headers
include_directories(include)

add_library(logger_static STATIC src/logger.cpp)
add_library(logger_shared SHARED src/logger.cpp)

# set properties for shared library
set_target_properties(logger_shared PROPERTIES
    VERSION 1.0.0
    SOVERSION 1
    OUTPUT_NAME logger
)

# link libraries to both static and shared versions
target_link_libraries(logger_static Threads::Threads ${WINDOWS_LIBS})
target_link_libraries(logger_shared Threads::Threads ${WINDOWS_LIBS})

# application
add_executable(logger_app app/main.cpp)
target_link_libraries(logger_app logger_static)

# tests
add_executable(logger_tests tests/test_logger.cpp)
target_link_libraries(logger_tests logger_static)

# statistics collector
add_executable(stats_collector stats_collector.cpp)
target_link_libraries(stats_collector ${WINDOWS_LIBS})

# create logs directory
add_custom_command(TARGET logger_app POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory logs
)

add_custom_command(TARGET logger_tests POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory logs
)
