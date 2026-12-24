cmake_minimum_required(VERSION 3.25)
project(elib_consumer LANGUAGES CXX)

enable_testing()

find_package(elib REQUIRED)

# Compile a minimal executable linking against the installed elib::elib target.
add_executable(consumer main.cpp)
target_compile_definitions(consumer PRIVATE ELIB_USER_ERROR_HANDLER)
target_link_libraries(consumer PRIVATE elib::elib)
add_test(NAME consumer_smoke COMMAND consumer)

# Dynamically discover all first-party public headers from the source tree
# (excluding vendored headers) and verify each one is installed and self-contained
# when resolved strictly through the installed elib::elib target.
set(ELIB_PUBLIC_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../include"
    CACHE PATH "Path to elib's source include directory used to enumerate expected public headers")

file(GLOB_RECURSE ELIB_PUBLIC_HEADERS
    CONFIGURE_DEPENDS
    RELATIVE "${ELIB_PUBLIC_INCLUDE_DIR}"
    "${ELIB_PUBLIC_INCLUDE_DIR}/elib/*.h"
)
list(FILTER ELIB_PUBLIC_HEADERS EXCLUDE REGEX "^elib/external/")
list(SORT ELIB_PUBLIC_HEADERS)

list(LENGTH ELIB_PUBLIC_HEADERS ELIB_PUBLIC_HEADER_COUNT)
if(ELIB_PUBLIC_HEADER_COUNT EQUAL 0)
    message(FATAL_ERROR "No public headers found under '${ELIB_PUBLIC_INCLUDE_DIR}/elib'")
endif()

set(ELIB_HEADER_CHECK_DIR "${CMAKE_CURRENT_BINARY_DIR}/header_checks")
set(ELIB_HEADER_CHECK_SOURCES "")

foreach(_header IN LISTS ELIB_PUBLIC_HEADERS)
    string(REPLACE "/" "__" _safe_name "${_header}")
    set(_tu "${ELIB_HEADER_CHECK_DIR}/${_safe_name}.cpp")
    file(WRITE "${_tu}" "#include <${_header}>\n")
    list(APPEND ELIB_HEADER_CHECK_SOURCES "${_tu}")
endforeach()

add_library(elib_installed_header_checks OBJECT ${ELIB_HEADER_CHECK_SOURCES})
target_compile_definitions(elib_installed_header_checks PRIVATE ELIB_USER_ERROR_HANDLER)
target_link_libraries(elib_installed_header_checks PRIVATE elib::elib)
