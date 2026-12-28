cmake_minimum_required(VERSION 3.25...4.3)
project(elib VERSION 2.10.0 LANGUAGES CXX)

if(PROJECT_IS_TOP_LEVEL)
    if(MSVC)
        add_compile_options(/MP)
    endif()

    if(BUILDSYS_SANITIZER STREQUAL "MaxSan")
        if(MSVC)
            add_compile_options(
                "$<$<CONFIG:Debug>:/fsanitize=address>"
                "$<$<CONFIG:Debug>:/Zi>"
            )
            add_link_options("$<$<CONFIG:Debug>:/INCREMENTAL:NO>")
        elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
            add_compile_options(
                "$<$<CONFIG:Debug>:-fsanitize=address,undefined>"
                "$<$<CONFIG:Debug>:-fno-omit-frame-pointer>"
            )
            add_link_options("$<$<CONFIG:Debug>:-fsanitize=address,undefined>")
        endif()
    endif()
endif()

add_library(elib STATIC)
add_library(elib::elib ALIAS elib)

add_subdirectory(src)

if(PROJECT_IS_TOP_LEVEL)
    include(CTest)
    if(BUILD_TESTING)
        add_subdirectory(tests)
    endif()

    option(ELIB_BUILD_DOCS "Build Doxygen API documentation" OFF)
    if(ELIB_BUILD_DOCS)
        find_package(Doxygen REQUIRED)
        if(DOXYGEN_DOT_FOUND)
            set(ELIB_DOXYGEN_HAVE_DOT "YES")
        else()
            set(ELIB_DOXYGEN_HAVE_DOT "NO")
        endif()

        configure_file(
            "${CMAKE_CURRENT_SOURCE_DIR}/docs/Doxyfile.in"
            "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile"
            @ONLY
        )

        add_custom_target(docs
            COMMAND "${DOXYGEN_EXECUTABLE}" "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile"
            WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
            COMMENT "Generating Doxygen API documentation"
            VERBATIM
        )
    endif()
endif()


# CPack
set(CPACK_SOURCE_GENERATOR "TGZ;ZIP")
set(CPACK_SOURCE_IGNORE_FILES
    /.git/
    /.github/
    /build/
    /.*build.*/
    /\\\\.DS_Store
)
set(CPACK_VERBATIM_VARIABLES YES)
include(CPack)