cmake_minimum_required(VERSION 3.20)

project(currency_dashboard_backend LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# System dependencies. Versions are pinned in README.md (Ubuntu 24.04 packages
# or vcpkg ports); the minimum versions accepted here are the ones the backend
# is written and tested against.
find_package(OpenSSL 3.0 REQUIRED)
find_package(LibXml2 2.9.13 REQUIRED)

include(FetchContent)

# cpp-httplib is header-only. Turn off optional compression backends so the
# build does not pull in zlib/brotli/zstd that the backend does not use.
set(HTTPLIB_REQUIRE_OPENSSL ON CACHE BOOL "" FORCE)
set(HTTPLIB_USE_OPENSSL_IF_AVAILABLE ON CACHE BOOL "" FORCE)
set(HTTPLIB_USE_ZLIB_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
set(HTTPLIB_USE_BROTLI_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
set(HTTPLIB_USE_ZSTD_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
set(HTTPLIB_COMPILE OFF CACHE BOOL "" FORCE)
set(HTTPLIB_TEST OFF CACHE BOOL "" FORCE)
set(HTTPLIB_INSTALL OFF CACHE BOOL "" FORCE)

# Exact source versions of the header-only libraries are fixed by GIT_TAG.
FetchContent_Declare(
  cpp_httplib
  GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
  GIT_TAG v0.72.0
  GIT_SHALLOW TRUE
)
FetchContent_Declare(
  nlohmann_json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG v3.11.3
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(cpp_httplib nlohmann_json)

add_executable(currency_dashboard_backend
  main.cpp
  rates.cpp
  cbrClient.cpp
  history.cpp
)

target_link_libraries(currency_dashboard_backend PRIVATE
  httplib::httplib
  OpenSSL::SSL
  OpenSSL::Crypto
  LibXml2::LibXml2
  nlohmann_json::nlohmann_json
)

if(WIN32)
  target_link_libraries(currency_dashboard_backend PRIVATE ws2_32 crypt32)
endif()

if(MSVC)
  target_compile_options(currency_dashboard_backend PRIVATE /W4 /permissive-)
else()
  target_compile_options(currency_dashboard_backend PRIVATE -Wall -Wextra -Wpedantic)
endif()
