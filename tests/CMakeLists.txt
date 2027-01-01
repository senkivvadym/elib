include(FetchContent)

FetchContent_Declare(
  Catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG        v3.16.1
)

FetchContent_MakeAvailable(Catch2)
target_compile_features(Catch2 PUBLIC cxx_std_17)

FetchContent_Declare(
  trompeloeil
  GIT_REPOSITORY https://github.com/rollbear/trompeloeil.git
  GIT_TAG        v50
)

FetchContent_MakeAvailable(trompeloeil)


add_executable(elib.test.unit
  host/elib.tweaks.hpp
  mock/assert.hpp
  mock/assert.cpp
  algorithm.cpp
  array.cpp
  aligned_storage.cpp
  timer.cpp
  stream.cpp
  stream_ext.cpp
  circular_buffer.cpp
  external.cpp
  scope.cpp
  event_loop.cpp
  task.cpp
  list.cpp
  spsc_queue.cpp
  error.cpp
)
add_executable(elib::test::unit ALIAS elib.test.unit)

set(HOST_TWEAKS_INCLUDE_PATH host)
target_include_directories(elib PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/${HOST_TWEAKS_INCLUDE_PATH}>
)
target_link_libraries(elib.test.unit PRIVATE elib::elib Catch2::Catch2WithMain trompeloeil::trompeloeil)

list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)
catch_discover_tests(elib.test.unit)