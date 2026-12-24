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

    Init/init.cc

    ${incBase}/Kernel/Sched/Task.hh
    ${incBase}/Kernel/Sched/ReadyQueue.hh
    ${incBase}/Kernel/Sched/Scheduler.hh
    ${incBase}/Kernel/Sched/WaitQueue.hh
    Sched/Task.cc
    Sched/ReadyQueue.cc
    Sched/Scheduler.cc
    Sched/WaitQueue.cc
    Sched/task_entry.S
)

target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE
    HAL
    Arch
)

target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE
    ${_64bitCommonOpts}
    ${specsFile}
)

# RVOS_BOOT_OPENSBI is defined in src/Arch (compile-time privilege path).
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

    # -nostdlib
    # -nostartfiles
    # -nodefaultlibs
    -T ${linkerPath}/qemu-virt_rv.ld
    ${linkExtra}
    -Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/${CMAKE_PROJECT_NAME}.map
)

SetupCodeChecks(${CMAKE_PROJECT_NAME})
RunInQEMU(${CMAKE_PROJECT_NAME} ${bios})

# GenerateASMFile(${CMAKE_PROJECT_NAME} "-dCS")
GenerateASMFile(${CMAKE_PROJECT_NAME} "-dC")

add_dependencies(${CMAKE_PROJECT_NAME} merge_compile_commands)
