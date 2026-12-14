
set(module Arch)
# Only paths this module actually includes: CSR/ Trap/ (Arch),
# Concepts/ ISingleton are reached via "Util/..." from the inc root.
# Platform/ is reached via "-I inc" (Platform/...).
set(incArch
    ${incBase}
    ${incBase}/Arch
    ${incBase}/HAL
)

set(bootPath ${CMAKE_CURRENT_LIST_DIR}/Boot CACHE PATH "boot entry directory")
set(linkerPath ${CMAKE_CURRENT_LIST_DIR}/Linker CACHE PATH "Linker script directory")

add_library(${module} STATIC
    CSR/CSRManager.cc
    Trap/Trap.cc
    Trap/trap_entry.S
)
target_include_directories(${module} PRIVATE ${incArch})

target_compile_options(${module} PRIVATE
    ${_64bitCommonOpts}
    ${specsFile}
)
SetupCodeChecks(${module})
