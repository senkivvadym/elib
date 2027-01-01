set(ELIB_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")

target_sources(
    elib
    PRIVATE
        elib/time/system_clock.cpp
        elib/time/timer.cpp

    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS ${ELIB_INCLUDE_DIR}
        FILES
            elib/algorithm.hpp
            elib/array.hpp
            elib/callback.hpp
            elib/circular_buffer.hpp
            elib/error.hpp
            elib/expected.hpp
            elib/function_ref.hpp
            elib/inplace_function.hpp
            elib/inplace_vector.hpp
            elib/optional.hpp
            elib/span.hpp
            elib/memory.hpp
            elib/config.hpp
            elib/stream.hpp
            elib/data/stream_ext.hpp
            elib/utility.hpp
            elib/time/core_clock.hpp
            elib/time/deadline_timer.hpp
            elib/time/elapsed_timer.hpp
            elib/time/system_clock.hpp
            elib/time/timer.hpp
            elib/scope.hpp
            elib/event_loop.hpp
            elib/assert.hpp
            elib/task.hpp
            elib/list.hpp
            elib/spsc_queue.hpp
)

target_compile_features(elib PUBLIC cxx_std_17 c_std_17)
set_target_properties(elib PROPERTIES
    CXX_STANDARD_REQUIRED           ON
    C_STANDARD_REQUIRED             ON
    CXX_EXTENSIONS                  OFF # Use -std=c++17 instead of -std=gnu++17
    VERIFY_INTERFACE_HEADER_SETS    ON
)

# Set compiler options
if(MSVC)
    target_compile_options(elib PRIVATE
        /W4 /WX /permissive- /diagnostics:classic
    )
elseif(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_options(elib PRIVATE
        -Wall -Wextra -Wpedantic -Werror -Wshadow
        -Wuninitialized -Wundef -Wconversion -Wsign-conversion
        -Wunused -Wdouble-promotion
    )
    if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        target_compile_options(elib PRIVATE
            -Weverything -Wno-c++98-compat
        )
    endif()
endif()

# install:
include(GNUInstallDirs)

install(
    TARGETS elib
    EXPORT elib-targets
    FILE_SET HEADERS
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# Install vendored third-party headers (and bundled licenses) referenced by public wrapper headers
install(
    DIRECTORY elib/external
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/elib
)

install(
    EXPORT elib-targets
    FILE elibTargets.cmake
    NAMESPACE elib::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/elib
)

include(CMakePackageConfigHelpers)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/elibConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

configure_package_config_file(
    "${PROJECT_SOURCE_DIR}/cmake/elibConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/elibConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/elib
)

install(
    FILES
        "${CMAKE_CURRENT_BINARY_DIR}/elibConfig.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/elibConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/elib
)