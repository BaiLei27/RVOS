set(incDir
    ${incBase}
    ${incBase}/Arch
    ${incBase}/HAL
)

add_executable(${CMAKE_PROJECT_NAME})

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE ${incDir})

target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    ${incBase}/Kernel/Kernel.hh
    Kernel.cc

    ${incBase}/Kernel/IRQ/Irq.hh
    IRQ/Irq.cc

    Init/init.cc

    ${incBase}/Kernel/Sched/Task.hh
    ${incBase}/Kernel/Sched/ReadyQueue.hh
    ${incBase}/Kernel/Sched/Scheduler.hh
    ${incBase}/Kernel/Sched/WaitQueue.hh
    Sched/Task.cc
    Sched/ReadyQueue.cc
    Sched/Scheduler.cc
    Sched/WaitQueue.cc
)

target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE
    HAL
    Arch
)

target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE
    ${_64bitCommonOpts}
    ${specsFile}
)

# Same boot contract as tests: entry, link address, and QEMU -bios.
ApplyBoot(${CMAKE_PROJECT_NAME})

target_link_options(${CMAKE_PROJECT_NAME} PRIVATE
    ${_64bitCommonOpts}
    ${specsFile}

    # -nostdlib
    # -nostartfiles
    # -nodefaultlibs
    -T ${linkerPath}/qemu-virt_rv.ld
    -Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/${CMAKE_PROJECT_NAME}.map
)

SetupCodeChecks(${CMAKE_PROJECT_NAME})
RunInQEMU(${CMAKE_PROJECT_NAME} BIOS ${RVOS_QEMU_BIOS})

# GenerateASMFile(${CMAKE_PROJECT_NAME} "-dCS")
GenerateASMFile(${CMAKE_PROJECT_NAME} "-dC")

add_dependencies(${CMAKE_PROJECT_NAME} merge_compile_commands)
