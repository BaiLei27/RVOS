
set(module HAL)

# Device/ Drivers/ MMIO/ Platform/ live under inc/HAL or inc (Platform/...),
# Concepts/ and ISingleton.hpp under inc/Util.
set(halIncDir
    ${incBase}
    ${incBase}/HAL
    ${incBase}/Util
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
