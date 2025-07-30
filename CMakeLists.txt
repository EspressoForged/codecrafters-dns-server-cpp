cmake_minimum_required(VERSION 3.20)

# The project name.
project(dns_server CXX)

# --- Compiler and Standard ---
# Enable the C++23 standard.
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# --- Executable ---
# Define the executable target name as "server" to match the test suite's expectation.
# CMake will produce an executable file named "server" in the build directory.
add_executable(server src/main.cpp)

# --- Source Files ---
# Add all other implementation files to the "server" target.
target_sources(server PRIVATE
    src/DnsCodec.cpp
    src/QueryHandler.cpp
)

# --- Include Directories ---
# Add the 'src' directory to the include path for the "server" target.
target_include_directories(server PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

# --- Final Message ---
message(STATUS "Configured 'server' executable with C++23 support.")