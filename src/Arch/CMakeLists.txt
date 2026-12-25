
set(module Arch)

# Only paths this module actually includes: CSR/ Trap/ (Arch), Device/ (HAL),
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

# Shared by the kernel and tests so one configure produces one boot contract.
# CACHE INTERNAL: subdirectory set() would otherwise stay invisible to siblings.
set(RVOS_QEMU_BIOS "none" CACHE INTERNAL "QEMU -bios matching RVOS_BOOT_OPENSBI")
if(RVOS_BOOT_OPENSBI)
    set(RVOS_QEMU_BIOS "default" CACHE INTERNAL "QEMU -bios matching RVOS_BOOT_OPENSBI")
endif()

# Apply the configure-time boot path to a kernel or test executable.
# OpenSBI: os_start.S, no picolibc crt0, payload at 0x80200000.
# -bios none: keep picolibc crt0 at 0x80000000.
function(ApplyBoot target)
    if(NOT RVOS_BOOT_OPENSBI)
        return()
    endif()

    target_sources(${target} PRIVATE ${bootPath}/os_start.S)
    target_link_options(${target} PRIVATE
        -nostartfiles
        -Wl,--defsym=__flash=0x80200000
    )
endfunction()

add_library(${module} STATIC
    ${incBase}/Arch/Ctx/SchedContext.hh
    Ctx/switch.S

    ${incBase}/Arch/CSR/CSRManager.hh
    CSR/CSRManager.cc

    ${incBase}/Arch/Trap/Trap.hh
    ${incBase}/Arch/Trap/TrapFrame.hh
    Trap/Trap.cc
    Trap/trap_entry.S
)
target_include_directories(${module} PRIVATE ${incArch})

# Trap output goes through dev::Console, so Arch depends on HAL.
target_link_libraries(${module} PUBLIC HAL)

target_compile_options(${module} PRIVATE
    ${_64bitCommonOpts}
    ${specsFile}
)

if(RVOS_BOOT_OPENSBI)
    target_compile_definitions(${module} PUBLIC RVOS_BOOT_OPENSBI=1)
endif()

SetupCodeChecks(${module})
