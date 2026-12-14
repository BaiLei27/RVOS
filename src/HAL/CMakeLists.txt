
set(module HAL)

# Device/ Drivers/ MMIO/ Platform/ live under inc/HAL or inc (Platform/...),
# Concepts/ and ISingleton.hpp are reached via "Util/..." from the inc root.
set(halIncDir
    ${incBase}
    ${incBase}/HAL
)

add_library(${module} STATIC
    Device/DevManager.cc
    Drivers/Serial/ns16550A.cc
)

target_include_directories(${module} PUBLIC ${halIncDir})

target_compile_options(${module} PRIVATE
    ${_64bitCommonOpts}
    ${specsFile}
)
SetupCodeChecks(${module})
