cmake_minimum_required(VERSION 3.15)
# A Conan build passes the version on the command line. Standalone builds can do the same.
set(TEXTPARSE_CORE_VERSION "0.1.0")
if(TEXTPARSE_VERSION)
  string(REGEX MATCH "^[0-9]+[.][0-9]+[.][0-9]+" TEXTPARSE_CORE_VERSION "${TEXTPARSE_VERSION}")
endif()
project(textparse VERSION "${TEXTPARSE_CORE_VERSION}"
  DESCRIPTION "Exact, allocation-free parsing of text into typed values"
  LANGUAGES CXX
)

# With a plain cmake invocation the toolchain first loads during project().
if(NOT TEXTPARSE_VERSION)
  set(TEXTPARSE_VERSION "${PROJECT_VERSION}")
endif()

option(COVERAGE "Generate coverage data" OFF)
option(SANITIZE "Enable 'sanitize' compiler flag" OFF)
option(PROFILE "Enable profile information" OFF)
option(PKG_CONFIG "Enable installation of pkgconfig file" OFF)
option(TEXTPARSE_BUILD_TESTS "Build unit tests (requires GTest)" ON)
option(TEXTPARSE_BUILD_EXAMPLES "Build examples" ON)

# A shared library on Windows exports every symbol: the sources carry no export annotations.
set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)

# Include common compile flag
include(cmake/compile_flags.cmake)
include(GNUInstallDirs)

# The feature-test macro can describe integer overloads alone. Check both floating overloads at link time.
include(CheckCXXSourceCompiles)
check_cxx_source_compiles([=[
  #include <charconv>
  int main() {
    float f{};
    double d{};
    const char p[] = "1";
    const auto a = std::from_chars(p, p + 1, f, std::chars_format::general);
    const auto b = std::from_chars(p, p + 1, d, std::chars_format::general);
    return a.ptr == b.ptr ? 0 : 1;
  }
]=] TEXTPARSE_HAS_FLOAT_FROM_CHARS)
if(NOT TEXTPARSE_HAS_FLOAT_FROM_CHARS)
  message(FATAL_ERROR "libtextparse requires a C++23 standard library with std::from_chars for float and double")
endif()

find_package(libsolace CONFIG REQUIRED)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

# Configure the project:
if(PKG_CONFIG)
  file(RELATIVE_PATH TEXTPARSE_PREFIX_RELATIVE "${CMAKE_INSTALL_FULL_LIBDIR}/pkgconfig" "${CMAKE_INSTALL_PREFIX}")
  configure_file(lib${PROJECT_NAME}.pc.in lib${PROJECT_NAME}.pc @ONLY)
endif()

# ---------------------------------
# Build project dependencies
# ---------------------------------
add_subdirectory(src)

# Test and example targets are EXCLUDE_FROM_ALL themselves. Their directories must not be: the Visual Studio
# generator leaves targets of an EXCLUDE_FROM_ALL directory out of the top-level solution, so
# `cmake --build --target test_textparse` can not find them.
if (TEXTPARSE_BUILD_TESTS)
  enable_testing()
  add_subdirectory(test)
endif()

if (TEXTPARSE_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()

# Install include headers
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

# Install pkgconfig descriptor
if (PKG_CONFIG)
  install(FILES ${CMAKE_CURRENT_BINARY_DIR}/lib${PROJECT_NAME}.pc
      DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)
endif()

# ---------------------------------
# Show build configuration status:
# ---------------------------------
message(STATUS "BUILD_TYPE: ${CMAKE_BUILD_TYPE}")
message(STATUS "CXXFLAGS: ${CMAKE_CXX_FLAGS}")
message(STATUS "SANITIZE: ${SANITIZE}")
message(STATUS "COVERAGE: ${COVERAGE}")
