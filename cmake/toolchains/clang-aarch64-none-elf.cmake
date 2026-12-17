# Clang cross-toolchain for a bare-metal AArch64 kernel.
# Usage:
#   cmake --preset clang-debug
#   cmake --preset clang-release

set(CMAKE_C_COMPILER clang CACHE STRING "C compiler" FORCE)
set(CMAKE_CXX_COMPILER clang++ CACHE STRING "C++ compiler" FORCE)
set(CMAKE_ASM_COMPILER clang CACHE STRING "ASM compiler" FORCE)

# Set the target before project() performs compiler and platform detection.
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR aarch64)
set(CMAKE_C_COMPILER_TARGET aarch64-none-elf)
set(CMAKE_CXX_COMPILER_TARGET aarch64-none-elf)
set(CMAKE_ASM_COMPILER_TARGET aarch64-none-elf)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# Prefer LLVM binutils when available...

# LLVM's AR wrapper allows LLVM to create, modify and extract archives.
find_program(LLVM_AR NAMES llvm-ar)
if(LLVM_AR)
    set(CMAKE_AR "${LLVM_AR}" CACHE FILEPATH "Archiver" FORCE)
else()
    message(WARNING "clang-aarch64-none-elf toolchain: llvm-ar not found; using CMake default archiver.")
endif()

# LLVM's ranlib wrapper allows LLVM to generates an index to the contents of an archive and store it in the archive.
find_program(LLVM_RANLIB NAMES llvm-ranlib)
if(LLVM_RANLIB)
    set(CMAKE_RANLIB "${LLVM_RANLIB}" CACHE FILEPATH "Ranlib" FORCE)
else()
    message(WARNING "clang-aarch64-none-elf toolchain: llvm-ranlib not found; using CMake default ranlib.")
endif()

# LLVM's nm wrapper allows LLVM to list symbols from object files.
find_program(LLVM_NM NAMES llvm-nm)
if(LLVM_NM)
    set(CMAKE_NM "${LLVM_NM}" CACHE FILEPATH "nm" FORCE)
else()
    message(WARNING "clang-aarch64-none-elf toolchain: llvm-nm not found; using CMake default nm.")
endif()
