cmake_minimum_required(VERSION 3.20)

if(NOT CMAKE_SYSTEM_NAME)
    set(CMAKE_SYSTEM_NAME Generic)
endif()
set(CMAKE_SYSTEM_PROCESSOR arm)

if(NOT CMAKE_C_COMPILER)
    find_program(ARM_NONE_EABI_GCC NAMES arm-none-eabi-gcc)
    if(NOT ARM_NONE_EABI_GCC)
        message(FATAL_ERROR
            "arm-none-eabi-gcc was not found in the PATH used by this CMake environment. "
            "For WSL, install it with 'sudo apt install gcc-arm-none-eabi'; "
            "or configure with Windows CMake and the Windows ARM GNU toolchain. "
            "Use a fresh build directory when switching between WSL and Windows."
        )
    endif()
    set(CMAKE_C_COMPILER "${ARM_NONE_EABI_GCC}" CACHE FILEPATH "ARM C compiler")
endif()

if(CMAKE_HOST_UNIX AND CMAKE_C_COMPILER MATCHES "\\.exe$")
    message(FATAL_ERROR
        "CMAKE_C_COMPILER points to a Windows executable, but this CMake is running in a Unix environment. "
        "Install the ARM GNU toolchain inside WSL or configure with Windows CMake, then use a fresh build directory."
    )
endif()

if(NOT CMAKE_ASM_COMPILER)
    set(CMAKE_ASM_COMPILER "${CMAKE_C_COMPILER}" CACHE FILEPATH "ARM assembler")
endif()

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

project(tiva_smart_home C ASM)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT CMAKE_OBJCOPY)
    find_program(CMAKE_OBJCOPY NAMES arm-none-eabi-objcopy REQUIRED)
endif()
if(NOT CMAKE_SIZE)
    find_program(CMAKE_SIZE NAMES arm-none-eabi-size REQUIRED)
endif()

set(LINKER_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/startup/tm4c123gh6pm.ld")
if(NOT EXISTS "${LINKER_SCRIPT}")
    message(FATAL_ERROR "The firmware linker script was not found: ${LINKER_SCRIPT}")
endif()

set(CPU_FLAGS
    -mcpu=cortex-m4
    -mthumb
    -mfpu=fpv4-sp-d16
    -mfloat-abi=hard
)

file(GLOB_RECURSE FIRMWARE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/startup/*.c"
)

set(FIRMWARE_TARGET "${PROJECT_NAME}.elf")
add_executable(${FIRMWARE_TARGET} ${FIRMWARE_SOURCES})
target_include_directories(${FIRMWARE_TARGET} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/inc"
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)
target_compile_options(${FIRMWARE_TARGET} PRIVATE
    ${CPU_FLAGS}
    -Wall
    -Wextra
    -O0
    -g3
    -ffunction-sections
    -fdata-sections
)
target_link_options(${FIRMWARE_TARGET} PRIVATE
    ${CPU_FLAGS}
    "-T${LINKER_SCRIPT}"
    -Wl,--gc-sections
    --specs=nosys.specs
    --specs=nano.specs
    "-Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.map"
)
set_property(TARGET ${FIRMWARE_TARGET} APPEND PROPERTY LINK_DEPENDS "${LINKER_SCRIPT}")

add_custom_command(TARGET ${FIRMWARE_TARGET} POST_BUILD
    COMMAND "${CMAKE_SIZE}" "$<TARGET_FILE:${FIRMWARE_TARGET}>"
    COMMAND "${CMAKE_OBJCOPY}" -O binary
        "$<TARGET_FILE:${FIRMWARE_TARGET}>"
        "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.bin"
    VERBATIM
)
