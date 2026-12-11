set(incDir
    ${CMAKE_SOURCE_DIR}/inc
    ${CMAKE_SOURCE_DIR}/inc/Arch
    ${CMAKE_SOURCE_DIR}/inc/HAL
    ${CMAKE_SOURCE_DIR}/inc/Kernel
    ${CMAKE_SOURCE_DIR}/inc/Platform
    ${CMAKE_SOURCE_DIR}/inc/Util
)

add_executable(${CMAKE_PROJECT_NAME})

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE ${incDir})

target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    Kernel.cc
    Init/init.cc
)

target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE HAL)
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE Arch)

target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE
    ${_64bitCommonOpts}
    ${specsFile}
)

# RVOS_BOOT_OPENSBI: boot behind OpenSBI (-bios default) instead of directly
# in M-mode (-bios none). Swaps the picolibc startfile for os_start.S, moves
# the image to 0x80200000, and selects the S-mode boot path at runtime.
option(RVOS_BOOT_OPENSBI "Boot via OpenSBI (-bios default, S-mode entry)" OFF)

set(bios "none")
set(linkExtra "")

if(RVOS_BOOT_OPENSBI)
    set(bios "default")
    target_sources(${CMAKE_PROJECT_NAME} PRIVATE ${bootPath}/os_start.S)
    # OpenSBI occupies low DRAM; place the image after it.
    list(APPEND linkExtra -nostartfiles -Wl,--defsym=__flash=0x80200000)
endif()

target_link_options(${CMAKE_PROJECT_NAME} PRIVATE
    ${_64bitCommonOpts}
    ${specsFile}
    -T ${linkerPath}/qemu-virt_rv.ld
    ${linkExtra}
    -Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/${CMAKE_PROJECT_NAME}.map
)

SetupCodeChecks(${CMAKE_PROJECT_NAME})
RunInQEMU(${CMAKE_PROJECT_NAME})
# GenerateASMFile(${CMAKE_PROJECT_NAME} "-dCS")
GenerateASMFile(${CMAKE_PROJECT_NAME} "-dC")

add_dependencies(RVOS merge_compile_commands)
