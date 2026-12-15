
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

# Like Linux CONFIG_RISCV_M_MODE / Zephyr CONFIG_RISCV_S_MODE_EXTERNAL_SBI:
# privilege boot path is selected at configure time, not via a runtime flag.
option(RVOS_BOOT_OPENSBI "Boot via OpenSBI (-bios default, S-mode entry)" OFF)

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

if(RVOS_BOOT_OPENSBI)
    target_compile_definitions(${module} PUBLIC RVOS_BOOT_OPENSBI=1)
endif()

SetupCodeChecks(${module})
