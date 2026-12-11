
set(module HAL)
set(halIncDir
    ${CMAKE_SOURCE_DIR}/inc
    ${CMAKE_SOURCE_DIR}/inc/HAL
    ${CMAKE_SOURCE_DIR}/inc/Platform
    ${CMAKE_SOURCE_DIR}/inc/Util
)

add_library(${module} STATIC
    Device/DevManager.cc
    Drivers/Serial/ns16550A.cc
    Drivers/Intc/Plic.cc
    Drivers/Intc/Aplic.cc
    Drivers/Intc/Clint.cc
    Platform/QemuVirt.cc
)

target_include_directories(${module} PUBLIC ${halIncDir})

target_compile_options(${module} PRIVATE
    ${_64bitCommonOpts}
    ${specsFile}
)
