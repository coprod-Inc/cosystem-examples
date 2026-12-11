cmake_minimum_required(VERSION 3.16)

# Read a coprod Power Manager over EtherCAT with the installed libconduit-dev package.
project(conduit_power_manager_example LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(conduit 0.1 CONFIG REQUIRED)

add_executable(power_manager_example power_manager_example.cpp)
target_link_libraries(power_manager_example PRIVATE conduit::cosystem)
