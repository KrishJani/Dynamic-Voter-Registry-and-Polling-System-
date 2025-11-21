#!/bin/bash

# HFT Voter Registry Build Script
# This script builds the comprehensive C++ project with all advanced features

set -e  # Exit on any error

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
PURPLE='\033[0;35m'
CYAN='\033[0;36m'
NC='\033[0m' # No Color

# Project configuration
PROJECT_NAME="HFTVoterRegistry"
BUILD_DIR="build"
INSTALL_DIR="install"
CMAKE_BUILD_TYPE="Release"

# Function to print colored output
print_status() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

print_header() {
    echo -e "${PURPLE}================================${NC}"
    echo -e "${PURPLE}$1${NC}"
    echo -e "${PURPLE}================================${NC}"
}

# Function to check dependencies
check_dependencies() {
    print_header "Checking Dependencies"
    
    # Check for C++20 compiler
    if command -v g++ &> /dev/null; then
        GCC_VERSION=$(g++ -dumpversion | cut -d. -f1)
        if [ "$GCC_VERSION" -lt 10 ]; then
            print_error "GCC version 10+ required for C++20 support. Found: $GCC_VERSION"
            exit 1
        fi
        print_success "GCC $GCC_VERSION found (C++20 compatible)"
    elif command -v clang++ &> /dev/null; then
        CLANG_VERSION=$(clang++ --version | grep -o '[0-9]\+\.[0-9]\+' | head -1 | cut -d. -f1)
        if [ "$CLANG_VERSION" -lt 12 ]; then
            print_error "Clang version 12+ required for C++20 support. Found: $CLANG_VERSION"
            exit 1
        fi
        print_success "Clang $CLANG_VERSION found (C++20 compatible)"
    else
        print_error "No C++20 compatible compiler found. Please install GCC 10+ or Clang 12+"
        exit 1
    fi
    
    # Check for CMake
    if command -v cmake &> /dev/null; then
        CMAKE_VERSION=$(cmake --version | head -1 | cut -d' ' -f3)
        print_success "CMake $CMAKE_VERSION found"
    else
        print_error "CMake not found. Please install CMake 3.16+"
        exit 1
    fi
    
    # Check for OpenSSL
    if pkg-config --exists openssl; then
        OPENSSL_VERSION=$(pkg-config --modversion openssl)
        print_success "OpenSSL $OPENSSL_VERSION found"
    else
        print_warning "OpenSSL not found via pkg-config. Will attempt to find via CMake"
    fi
    
    # Check for required system libraries
    if [ "$(uname)" == "Linux" ]; then
        if ldconfig -p | grep -q libssl; then
            print_success "OpenSSL libraries found"
        else
            print_warning "OpenSSL libraries not found in system"
        fi
    fi
    
    print_success "Dependency check completed"
}

# Function to create directory structure
create_directories() {
    print_header "Creating Directory Structure"
    
    mkdir -p "$BUILD_DIR"
    mkdir -p "$INSTALL_DIR"
    mkdir -p "src"
    mkdir -p "include"
    mkdir -p "tests"
    mkdir -p "docs"
    mkdir -p "scripts"
    mkdir -p "config"
    
    print_success "Directory structure created"
}

# Function to configure build
configure_build() {
    print_header "Configuring Build"
    
    cd "$BUILD_DIR"
    
    # Configure with CMake
    cmake .. \
        -DCMAKE_BUILD_TYPE="$CMAKE_BUILD_TYPE" \
        -DCMAKE_INSTALL_PREFIX="../$INSTALL_DIR" \
        -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
        -DHFT_VOTER_ENABLE_TESTS=ON \
        -DHFT_VOTER_ENABLE_BENCHMARKS=ON \
        -DHFT_VOTER_ENABLE_SIMD=ON \
        -DHFT_VOTER_ENABLE_NUMA=ON \
        -DHFT_VOTER_ENABLE_OPENSSL=ON
    
    if [ $? -eq 0 ]; then
        print_success "CMake configuration successful"
    else
        print_error "CMake configuration failed"
        exit 1
    fi
    
    cd ..
}

# Function to build the project
build_project() {
    print_header "Building Project"
    
    cd "$BUILD_DIR"
    
    # Get number of CPU cores for parallel build
    NPROC=$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)
    
    print_status "Building with $NPROC parallel jobs..."
    
    make -j"$NPROC"
    
    if [ $? -eq 0 ]; then
        print_success "Build completed successfully"
    else
        print_error "Build failed"
        exit 1
    fi
    
    cd ..
}

# Function to run tests
run_tests() {
    print_header "Running Tests"
    
    cd "$BUILD_DIR"
    
    # Run unit tests
    print_status "Running unit tests..."
    ctest --output-on-failure -R "unit"
    
    # Run integration tests
    print_status "Running integration tests..."
    ctest --output-on-failure -R "integration"
    
    # Run performance benchmarks
    print_status "Running performance benchmarks..."
    ctest --output-on-failure -R "benchmark"
    
    cd ..
    
    print_success "All tests completed"
}

# Function to install the project
install_project() {
    print_header "Installing Project"
    
    cd "$BUILD_DIR"
    
    make install
    
    if [ $? -eq 0 ]; then
        print_success "Installation completed successfully"
    else
        print_error "Installation failed"
        exit 1
    fi
    
    cd ..
}

# Function to generate documentation
generate_docs() {
    print_header "Generating Documentation"
    
    # Generate API documentation using Doxygen (if available)
    if command -v doxygen &> /dev/null; then
        print_status "Generating API documentation with Doxygen..."
        doxygen Doxyfile 2>/dev/null || print_warning "Doxygen documentation generation failed"
    else
        print_warning "Doxygen not found. Skipping API documentation generation"
    fi
    
    # Generate performance reports
    print_status "Generating performance reports..."
    if [ -f "$BUILD_DIR/$PROJECT_NAME" ]; then
        "$BUILD_DIR/$PROJECT_NAME" --benchmark > "docs/performance_report.txt" 2>&1 || true
        "$BUILD_DIR/$PROJECT_NAME" --demo > "docs/demo_output.txt" 2>&1 || true
    fi
    
    print_success "Documentation generation completed"
}

# Function to create package
create_package() {
    print_header "Creating Package"
    
    cd "$BUILD_DIR"
    
    # Create source package
    cpack --config CPackSourceConfig.cmake
    
    # Create binary package
    cpack --config CPackConfig.cmake
    
    cd ..
    
    print_success "Package creation completed"
}

# Function to run demo
run_demo() {
    print_header "Running Demo"
    
    if [ -f "$BUILD_DIR/$PROJECT_NAME" ]; then
        print_status "Starting comprehensive demo..."
        "$BUILD_DIR/$PROJECT_NAME" --demo
        print_success "Demo completed successfully"
    else
        print_error "Executable not found. Please build the project first."
        exit 1
    fi
}

# Function to clean build
clean_build() {
    print_header "Cleaning Build"
    
    if [ -d "$BUILD_DIR" ]; then
        rm -rf "$BUILD_DIR"
        print_success "Build directory cleaned"
    fi
    
    if [ -d "$INSTALL_DIR" ]; then
        rm -rf "$INSTALL_DIR"
        print_success "Install directory cleaned"
    fi
}

# Function to show help
show_help() {
    echo "HFT Voter Registry Build Script"
    echo ""
    echo "Usage: $0 [OPTIONS]"
    echo ""
    echo "Options:"
    echo "  --help, -h          Show this help message"
    echo "  --clean             Clean build and install directories"
    echo "  --deps              Check dependencies only"
    echo "  --configure         Configure build only"
    echo "  --build             Build project only"
    echo "  --test              Run tests only"
    echo "  --install           Install project only"
    echo "  --docs              Generate documentation only"
    echo "  --package           Create packages only"
    echo "  --demo              Run demo only"
    echo "  --debug             Build in debug mode"
    echo "  --release           Build in release mode (default)"
    echo ""
    echo "Examples:"
    echo "  $0                  # Full build process"
    echo "  $0 --clean          # Clean everything"
    echo "  $0 --build --test   # Build and test only"
    echo "  $0 --demo           # Run demo only"
}

# Main execution
main() {
    print_header "HFT Voter Registry Build System"
    print_status "Starting build process..."
    
    # Parse command line arguments
    while [[ $# -gt 0 ]]; do
        case $1 in
            --help|-h)
                show_help
                exit 0
                ;;
            --clean)
                clean_build
                exit 0
                ;;
            --deps)
                check_dependencies
                exit 0
                ;;
            --configure)
                create_directories
                configure_build
                exit 0
                ;;
            --build)
                build_project
                exit 0
                ;;
            --test)
                run_tests
                exit 0
                ;;
            --install)
                install_project
                exit 0
                ;;
            --docs)
                generate_docs
                exit 0
                ;;
            --package)
                create_package
                exit 0
                ;;
            --demo)
                run_demo
                exit 0
                ;;
            --debug)
                CMAKE_BUILD_TYPE="Debug"
                shift
                ;;
            --release)
                CMAKE_BUILD_TYPE="Release"
                shift
                ;;
            *)
                print_error "Unknown option: $1"
                show_help
                exit 1
                ;;
        esac
    done
    
    # Full build process
    check_dependencies
    create_directories
    configure_build
    build_project
    run_tests
    install_project
    generate_docs
    create_package
    
    print_header "Build Process Complete"
    print_success "HFT Voter Registry System built successfully!"
    print_status "Executable: $BUILD_DIR/$PROJECT_NAME"
    print_status "Installation: $INSTALL_DIR/"
    print_status "Documentation: docs/"
    print_status "Packages: $BUILD_DIR/*.tar.gz"
    
    echo ""
    print_status "To run the demo: $0 --demo"
    print_status "To run tests: $0 --test"
    print_status "To clean: $0 --clean"
}

# Run main function
main "$@"
