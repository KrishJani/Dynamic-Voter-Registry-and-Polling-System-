cmake_minimum_required(VERSION 3.16)
project(HFTVoterRegistry VERSION 1.0.0 LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Compiler-specific options
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -march=native -flto")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -O0 -fsanitize=address -fsanitize=undefined")
endif()

# Find required packages
# OpenSSL is optional for baseline build (security features disabled)
# find_package(OpenSSL REQUIRED)
find_package(Threads REQUIRED)

# Include directories
# Allow includes written as "include/xxx.h" and "xxx.h"
include_directories(.)
include_directories(include)

# Source files
# Compile only implemented sources for a clean baseline build
set(SOURCES
    main.cpp
    src/voter_registry.cpp
    src/analytics_engine.cpp
)

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES})

# Link libraries
# Link only threads for the current baseline
target_link_libraries(${PROJECT_NAME} 
    Threads::Threads
)

# Compiler-specific optimizations
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_options(${PROJECT_NAME} PRIVATE
        $<$<CONFIG:Release>:-march=native>
        $<$<CONFIG:Release>:-mtune=native>
        $<$<CONFIG:Release>:-flto>
        $<$<CONFIG:Release>:-funroll-loops>
        $<$<CONFIG:Release>:-ffast-math>
    )
endif()

# Enable testing
enable_testing()

# Add custom targets
add_custom_target(benchmark
    COMMAND ${PROJECT_NAME} --benchmark
    DEPENDS ${PROJECT_NAME}
    COMMENT "Running performance benchmarks"
)

add_custom_target(test-all
    COMMAND ${PROJECT_NAME} --test-all
    DEPENDS ${PROJECT_NAME}
    COMMENT "Running comprehensive test suite"
)

add_custom_target(demo
    COMMAND ${PROJECT_NAME} --demo
    DEPENDS ${PROJECT_NAME}
    COMMENT "Running system demonstration"
)

# Installation
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
)

# CPack configuration
set(CPACK_PACKAGE_NAME "HFT Voter Registry")
set(CPACK_PACKAGE_VERSION "1.0.0")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "High-Frequency Trading Grade Voter Registry System")
set(CPACK_PACKAGE_VENDOR "Advanced C++ Developer")

include(CPack)
