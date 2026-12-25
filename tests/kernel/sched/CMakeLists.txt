# Scheduler regression + load tests (needs Arch trap/switch and Kernel sched sources).

set(SchedTestInc
    ${CMAKE_SOURCE_DIR}/inc
    ${CMAKE_SOURCE_DIR}/inc/Arch
    ${CMAKE_SOURCE_DIR}/inc/HAL
    ${CMAKE_SOURCE_DIR}/inc/Platform
    ${CMAKE_SOURCE_DIR}/tests/inc
)

set(SchedKernelSrc
    ${CMAKE_SOURCE_DIR}/src/Kernel/Sched/Task.cc
    ${CMAKE_SOURCE_DIR}/src/Kernel/Sched/ReadyQueue.cc
    ${CMAKE_SOURCE_DIR}/src/Kernel/Sched/Scheduler.cc
    ${CMAKE_SOURCE_DIR}/src/Kernel/Sched/WaitQueue.cc
    ${CMAKE_SOURCE_DIR}/src/Kernel/Sched/task_entry.S
)

if(RVTEST_SUPPORT_RV64)
    AddRISCVTst(Sched
        SOURCES
            Sched.cc
            ${SchedKernelSrc}
        MARCH rv64gc
        ABI lp64
        CMODEL medany
        INCLUDE_DIRS ${SchedTestInc}
        LINK_LIBS Arch HAL
    )
    set_tests_properties(Sched PROPERTIES TIMEOUT 90)
else()
    message(STATUS "Skipping scheduler tests (RV64 toolchain required)")
endif()
