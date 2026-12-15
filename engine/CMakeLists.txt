cmake_minimum_required(VERSION 3.28)

project(engine VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(GTest CONFIG REQUIRED)
find_package(benchmark CONFIG REQUIRED)
find_package(simdjson CONFIG REQUIRED)
find_package(OpenSSL CONFIG)
find_package(Boost REQUIRED COMPONENTS beast asio)

add_library(engine_core STATIC src/core/version.cpp)
add_library(engine_marketdata STATIC src/marketdata/instruments.cpp)

target_compile_definitions(engine_core PUBLIC ENGINE_VERSION="${PROJECT_VERSION}")

add_executable(engine src/main.cpp)


## Include Directories

target_include_directories(engine_core PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

add_library(project_warnings INTERFACE)
target_compile_options(project_warnings INTERFACE -Wall -Wextra -Wpedantic -Werror)


## Library Links
target_link_libraries(engine_core PRIVATE project_warnings)
target_link_libraries(engine_marketdata PRIVATE project_warnings)

target_link_libraries(engine_marketdata PUBLIC engine_core)
target_link_libraries(engine_marketdata PUBLIC simdjson::simdjson)
target_link_libraries(engine_marketdata PUBLIC OpenSSL::SSL)
target_link_libraries(engine_marketdata PUBLIC OpenSSL::Crypto)
target_link_libraries(engine_marketdata PUBLIC Boost::beast Boost::asio)


target_link_libraries(engine PRIVATE engine_core)


## SubDirectories
enable_testing()
add_subdirectory(tests)
add_subdirectory(bench)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../proto ${CMAKE_CURRENT_BINARY_DIR}/proto)
