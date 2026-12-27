# tests/ — bare-metal integration tests (QEMU virt + picolibc)
include(CTest)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/RISCV_XLEN.cmake)

RiscvDetectMultilib(RVTEST_SUPPORT_RV32 RVTEST_SUPPORT_RV64)

if(RVTEST_SUPPORT_RV64 AND RVTEST_SUPPORT_RV32)
    message(STATUS "Test toolchain: RV32-gc + RV64-gc")
elseif(RVTEST_SUPPORT_RV64)
    message(STATUS "Test toolchain: RV64-gc only")
elseif(RVTEST_SUPPORT_RV32)
    message(STATUS "Test toolchain: RV32-gc only")
endif()

set(RVOS_TST_INC
    ${CMAKE_SOURCE_DIR}/inc
    ${CMAKE_SOURCE_DIR}/inc/Arch
    ${CMAKE_SOURCE_DIR}/inc/HAL
    ${CMAKE_SOURCE_DIR}/inc/Platform
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

set(RVOS_TST_TARGETS)

# Shared RV64 QEMU test: common includes, ABI, and tests-target registration.
function(AddRvosRv64Tst target)
    if(NOT RVTEST_SUPPORT_RV64)
        message(STATUS "Skipping ${target} (RV64 toolchain required)")
        return()
    endif()

    set(oneValueArgs TIMEOUT)
    set(multiValueArgs SOURCES LINK_LIBS INCLUDE_DIRS)
    cmake_parse_arguments(ARG "" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    AddRISCVTst(${target}
        SOURCES ${ARG_SOURCES}
        MARCH rv64gc
        ABI lp64
        CMODEL medany
        INCLUDE_DIRS ${RVOS_TST_INC} ${ARG_INCLUDE_DIRS}
        LINK_LIBS ${ARG_LINK_LIBS}
    )

    if(ARG_TIMEOUT)
        set_tests_properties(${target} PROPERTIES TIMEOUT ${ARG_TIMEOUT})
    endif()

    set(RVOS_TST_TARGETS ${RVOS_TST_TARGETS} ${target} PARENT_SCOPE)
endfunction()

function(AddRvosPicolibcTst target)
    set(oneValueArgs MARCH ABI CMODEL XLEN)
    set(multiValueArgs SOURCES)
    cmake_parse_arguments(ARG "" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    if(ARG_MARCH MATCHES "rv32")
        if(NOT RVTEST_SUPPORT_RV32)
            message(STATUS "Skipping ${target} (RV32 toolchain unsupported)")
            return()
        endif()
    elseif(NOT RVTEST_SUPPORT_RV64)
        message(STATUS "Skipping ${target} (RV64 toolchain unsupported)")
        return()
    endif()

    AddRISCVTst(${target}
        SOURCES ${ARG_SOURCES}
        MARCH ${ARG_MARCH}
        ABI ${ARG_ABI}
        CMODEL ${ARG_CMODEL}
    )

    if(ARG_XLEN)
        target_compile_definitions(${target} PRIVATE RVTEST_EXPECT_XLEN=${ARG_XLEN})
    endif()

    set(RVOS_TST_TARGETS ${RVOS_TST_TARGETS} ${target} PARENT_SCOPE)
endfunction()

# Picolibc / C++ STL toolchain smoke tests (no HAL dependency).
AddRvosPicolibcTst(picolibc_tst_c32
    SOURCES picolibc/hw.c
    MARCH rv32gc
    ABI ilp32f
    XLEN 32
)
AddRvosPicolibcTst(picolibc_tst_cc32
    SOURCES picolibc/hw.cc picolibc/uart.cc
    MARCH rv32gc
    ABI ilp32f
)
AddRvosPicolibcTst(picolibc_tst_c64
    SOURCES picolibc/hw.c
    MARCH rv64gc
    ABI lp64
    CMODEL medany
    XLEN 64
)
AddRvosPicolibcTst(picolibc_tst_cc64
    SOURCES picolibc/hw.cc picolibc/uart.cc
    MARCH rv64gc
    ABI lp64
    CMODEL medany
)

AddRvosRv64Tst(uart0
    SOURCES hal/drv/uart0.cc
    LINK_LIBS HAL
)

AddRvosRv64Tst(TrapSync
    SOURCES arch/trap/TrapSync.cc
    LINK_LIBS Arch HAL
)

AddRvosRv64Tst(Sched
    SOURCES
        kernel/sched/Sched.cc
        ${CMAKE_SOURCE_DIR}/src/Kernel/Sched/Task.cc
        ${CMAKE_SOURCE_DIR}/src/Kernel/Sched/ReadyQueue.cc
        ${CMAKE_SOURCE_DIR}/src/Kernel/Sched/Scheduler.cc
        ${CMAKE_SOURCE_DIR}/src/Kernel/Sched/WaitQueue.cc
    LINK_LIBS Arch HAL
    TIMEOUT 90
)

AddRvosRv64Tst(IRQ
    SOURCES
        kernel/IRQ/irq.cc
        ${CMAKE_SOURCE_DIR}/src/Kernel/IRQ/Irq.cc
    LINK_LIBS Arch HAL
)

add_custom_target(tests
    COMMENT "Build all test executables (use 'ctest' or 'cmake --build . -t run-<target>')"
)

if(RVOS_TST_TARGETS)
    add_dependencies(tests ${RVOS_TST_TARGETS})
endif()
