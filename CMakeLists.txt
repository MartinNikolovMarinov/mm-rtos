cmake_minimum_required(VERSION 3.21)
project(mm_rtos VERSION 0.0.1 LANGUAGES C ASM)

# Target executables

set(kernel kernel)

# Standard Requirements:

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON) # gnu/clang specific language extensions are allowed
set(CMAKE_EXPORT_COMPILE_COMMANDS ON) # Generates compile_commands.json

# Find necessary tools:

find_program(LLVM_OBJCOPY
    NAMES llvm-objcopy
    DOC "Required to convert the kernel ELF executable into a raw bootable binary image."
    REQUIRED
)

# Include CMake helper modules:

set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

include(Logger)

init_logger("[MAIN]")

# ---------------------------------------- Begin Helper Functions ------------------------------------------------------

function(require_option)
    foreach(VAR IN LISTS ARGN)
        if(NOT DEFINED ${VAR} OR "${${VAR}}" STREQUAL "")
            message(FATAL_ERROR "${VAR} must be defined and non-empty")
        endif()
    endforeach()
endfunction()

function(create_exe target)
    add_executable(${target})

    set_target_properties(${target} PROPERTIES SUFFIX ".elf" C_STANDARD 23)

    # Common compiler options
    target_compile_options(${target} PRIVATE
        # Selects the instructions and CPU appropriate tuning.
        -mcpu=${MM_CPU}
        # Do not assume a standard library hosted environment.
        -ffreestanding
        # Stack protection can insert a guard value into a function's stack frame and check it before returning.
        # TODO: A __stack_chk_fail stack protector function can be implemented at some point.
        -fno-stack-protector
        # PIC supports code that can run at different load addresses, commonly used for shared libraries.
        # The kernel currently has a fixed layout linked and loaded at specific address.
        -fno-pic
        # Restricts generated code to general-purpose registers, avoiding the floating-point/NEON register bank.
        # TODO: Configure access to SIMD register bank.
        -mgeneral-regs-only
    )

    if (${MM_DEBUG})
        target_compile_options(${target} PRIVATE -g -O0 -Wall -Wextra)
    else()
        target_compile_options(${target} PRIVATE -g -O2 -Wall -Wextra)
    endif()

    # Add the binary directory in the include path
    target_include_directories(${target} PRIVATE
        ${CMAKE_CURRENT_BINARY_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )

    target_compile_definitions(${target} PRIVATE
        "MM_DEBUG=$<BOOL:${MM_DEBUG}>"
        "MM_EXECUTABLE_DIR=\"${CMAKE_CURRENT_BINARY_DIR}\""
        "MM_DATA_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/data\""
        "MM_RUNNING_IN_QEMU=$<BOOL:${MM_RUNNING_IN_QEMU}>"
    )
endfunction()

# ---------------------------------------- End Helper Functions --------------------------------------------------------

# ---------------------------------------- Begin Options ---------------------------------------------------------------

require_option(
    MM_BOARD
    MM_CPU
    MM_ISA
    MM_PROCESSOR_ARCH
    MM_SOC
    MM_RUNNING_IN_QEMU
)

if(NOT CMAKE_BUILD_TYPE OR CMAKE_BUILD_TYPE STREQUAL "Release")
    set(MM_DEBUG OFF)
else()
    set(MM_DEBUG ON)
endif()

# Print Selected Options:
log_info("---------------------------------------------")
log_info("Configured from preset:        ${CONFIGURED_FROM_PRESET}")
log_info("Project Version:               ${PROJECT_VERSION}")
log_info("C Version:                     ${CMAKE_C_STANDARD}")
log_info("Compiler:                      ${CMAKE_C_COMPILER_ID}")
log_info("Compiler Version:              ${CMAKE_C_COMPILER_VERSION}")
log_info("Debug:                         ${MM_DEBUG}")
log_info("QEMU flag:                     ${MM_RUNNING_IN_QEMU}")
log_info("TARGET Board:                  ${MM_BOARD}")
log_info("TARGET CPU:                    ${MM_CPU}")
log_info("TARGET Instruction Set:        ${MM_ISA}")
log_info("TARGET Processor Architecture: ${MM_PROCESSOR_ARCH}")
log_info("TARGET SOC:                    ${MM_SOC}")
log_info("---------------------------------------------")

# ---------------------------------------- End Options -----------------------------------------------------------------

# ---------------------------------------- Begin Declare Targets -------------------------------------------------------

create_exe(${kernel})
target_sources(${kernel} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel.c
    ${CMAKE_CURRENT_SOURCE_DIR}/boot.S

    ${CMAKE_CURRENT_SOURCE_DIR}/src/uart.c

    # TODO: Put the assembly sandbox behind a development flag.
    ${CMAKE_CURRENT_SOURCE_DIR}/src/asm_sandbox/01.add.S
)
target_link_options(${kernel} PRIVATE
    -fuse-ld=lld # use llvm linker
    -nostdlib
    "-Wl,-T,${CMAKE_CURRENT_SOURCE_DIR}/linker.ld"
)
set_property(TARGET ${kernel} APPEND PROPERTY LINK_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/linker.ld"
)

# ---------------------------------------- End Declare Targets ---------------------------------------------------------

# ---------------------------------------- Begin Custom Commands -------------------------------------------------------

# Generate a raw binary kernel image from the ELF; rebuild when the kernel changes.
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/kernel8.img"
    COMMAND "${LLVM_OBJCOPY}" -O binary "$<TARGET_FILE:kernel>" "${CMAKE_CURRENT_BINARY_DIR}/kernel8.img"
    DEPENDS ${kernel}
    VERBATIM
)
# Include image generation in the default build:
add_custom_target(kernel_image ALL
    DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/kernel8.img"
)

# ---------------------------------------- End Custom Commands ---------------------------------------------------------

