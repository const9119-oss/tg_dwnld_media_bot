# Specify the minimum required version of CMake
cmake_minimum_required(VERSION 3.17)

#message ($(CMAKE_MODULE_PATH ))

#set(CURL_LIBRARY "-lcurl")
#set(CURL_INCLUDE_DIR "/usr/include/x86_64-linux-gnu/curl")
#find_package(CURL REQUIRED)

# Define the project name and the languages used
project(HelloWorldExample VERSION 1.0 LANGUAGES CXX)

# Specify the C++ standard to use
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

set(SOURCES
    impl/Application.cpp
    impl/Communicator.cpp
    impl/Processor.cpp
    impl/Session.cpp
    impl/Message.cpp
    impl/GlobalVars.cpp
)

# Add an executable target named "bot" from the source file
add_executable(bot main.cpp)

target_include_directories(bot PRIVATE "/usr/include/x86_64-linux-gnu")
target_include_directories(bot PRIVATE "./impl")

add_library(impl STATIC ${SOURCES})
target_link_libraries(impl PRIVATE "/usr/lib/x86_64-linux-gnu/libcurl.so")
target_link_libraries(bot PRIVATE impl)

