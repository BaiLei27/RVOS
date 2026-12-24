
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
SetupCodeChecks(${module})
