set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

if(NOT DEFINED ARM_TOOLCHAIN_DIR)
    if(DEFINED ENV{ARM_TOOLCHAIN_DIR})
        set(ARM_TOOLCHAIN_DIR "$ENV{ARM_TOOLCHAIN_DIR}")
    endif()
endif()

set(TOOLCHAIN_PATHS "")
if(ARM_TOOLCHAIN_DIR)
    list(APPEND TOOLCHAIN_PATHS "${ARM_TOOLCHAIN_DIR}/bin")
endif()

find_program(CMAKE_C_COMPILER NAMES arm-none-eabi-gcc PATHS ${TOOLCHAIN_PATHS} REQUIRED)
find_program(CMAKE_CXX_COMPILER NAMES arm-none-eabi-g++ PATHS ${TOOLCHAIN_PATHS} REQUIRED)
find_program(CMAKE_ASM_COMPILER NAMES arm-none-eabi-gcc PATHS ${TOOLCHAIN_PATHS} REQUIRED)
find_program(CMAKE_OBJCOPY NAMES arm-none-eabi-objcopy PATHS ${TOOLCHAIN_PATHS} REQUIRED)
find_program(CMAKE_SIZE NAMES arm-none-eabi-size PATHS ${TOOLCHAIN_PATHS} REQUIRED)
find_program(CMAKE_STRIP NAMES arm-none-eabi-strip PATHS ${TOOLCHAIN_PATHS} REQUIRED)

# Host programs (python, cmake tools) must never be taken from a target sysroot
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)

option(HLM_USE_CCACHE "Use ccache compiler launcher when available" ON)
if(HLM_USE_CCACHE AND NOT CMAKE_C_COMPILER_LAUNCHER AND NOT CMAKE_CXX_COMPILER_LAUNCHER)
    find_program(CCACHE_PROGRAM ccache)
    if(CCACHE_PROGRAM)
        set(CMAKE_C_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
        set(CMAKE_CXX_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
    endif()
endif()

set(CMAKE_EXECUTABLE_SUFFIX_C .elf)
set(CMAKE_EXECUTABLE_SUFFIX_CXX .elf)

# Target-agnostic optimization flags
set(CMAKE_C_FLAGS_INIT "-fdata-sections -ffunction-sections -fstack-usage --specs=nano.specs")
set(CMAKE_CXX_FLAGS_INIT "-fdata-sections -ffunction-sections -fstack-usage --specs=nano.specs -fno-exceptions -fno-rtti -fno-use-cxa-atexit -fno-threadsafe-statics")
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
