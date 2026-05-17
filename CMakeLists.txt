cmake_minimum_required(VERSION 3.16)
project(OrderMatchingEngine VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(MSVC)
    set(CMAKE_CXX_FLAGS_RELEASE "/O2 /DNDEBUG /EHsc")
else()
    set(CMAKE_CXX_FLAGS_RELEASE "-O3 -march=native -DNDEBUG")
endif()

add_executable(orderbook
    src/main.cpp
    src/OrderBook.cpp
    src/MatchingEngine.cpp
    src/Benchmark.cpp
)

target_include_directories(orderbook PRIVATE ${PROJECT_SOURCE_DIR}/include)
