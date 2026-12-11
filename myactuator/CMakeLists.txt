cmake_minimum_required(VERSION 3.16)

# Move a MyActuator RMD-X2-P28-7 in a sinusoidal pattern using the installed
# libconduit-dev package.
project(conduit_myactuator_example LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(conduit 0.1 CONFIG REQUIRED)

add_executable(myactuator_sine myactuator_sine.cpp)
target_link_libraries(myactuator_sine PRIVATE conduit::cosystem)
