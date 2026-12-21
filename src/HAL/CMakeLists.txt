
set(module HAL)

# Device/ Drivers/ MMIO/ Platform/ live under inc/HAL or inc (Platform/...),
# Concepts/ and ISingleton.hpp are reached via "Util/..." from the inc root.
set(halIncDir
    ${incBase}
    ${incBase}/HAL
)

# Board selection is a compile-time decision: each board supplies its own
# Platform/<board>/<Board>.{hh,cc} implementing the dts::board contract.
# Example: -DRVOS_BOARD=qemu/Virt (default) or -DRVOS_BOARD=qemu/SifiveU.
set(RVOS_BOARD "qemu/Virt" CACHE STRING "Target board path under Platform/ (e.g. qemu/Virt)")

add_library(${module} STATIC
    ${incBase}/HAL/Drivers/Intc/Plic.hh
    Drivers/Intc/Plic.cc

    ${incBase}/HAL/Drivers/Intc/Aplic.hh
    Drivers/Intc/Aplic.cc

    ${incBase}/HAL/Drivers/Intc/Clint.hh
    Drivers/Intc/Clint.cc

    ${incBase}/Util/CircBuffer.hpp
    ${incBase}/Util/ISingleton.hpp
    ${incBase}/Util/Concepts/DevCep.hh

    ${incBase}/HAL/Device/DevCRTP.hpp
    ${incBase}/HAL/Device/DevHandle.hpp
    ${incBase}/HAL/Device/Console.hpp
    Device/Console.cc

    # Device/DevManager.cc

    ${incBase}/HAL/Drivers/Serial/UartConfig.hh

    ${incBase}/HAL/Drivers/Serial/ns16550A.hh
    Drivers/Serial/ns16550A.cc

    ${incBase}/HAL/MMIO/MMIO.hpp
    ${incBase}/Platform/DevTrees.hh
    Platform/DevTrees.cc

    ${incBase}/Platform/Board.hh
    ${incBase}/Platform/${RVOS_BOARD}.hh
    Platform/${RVOS_BOARD}.cc
)

target_include_directories(${module} PUBLIC ${halIncDir})

target_compile_options(${module} PRIVATE
    ${_64bitCommonOpts}
    ${specsFile}
)
SetupCodeChecks(${module})
