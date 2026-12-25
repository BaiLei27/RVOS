/*
 * os_start.S — S-mode entry for QEMU -bios default (external OpenSBI).
 *
 * Only linked when RVOS_BOOT_OPENSBI=ON (Zephyr EXTERNAL_SBI / Linux S-mode).
 * OpenSBI protocol: a0 = hart id, a1 = DTB; already in S-mode.
 * Do not touch M-mode CSRs. Mode is a build choice, not a runtime flag.
 *
 * -bios none uses picolibc crt0 instead (separate build, RVOS_BOOT_OPENSBI=OFF).
 */
 /* DTB from OpenSBI a1. Defined here so tests can link os_start.S without Arch. */
.section .data
.align 3
.global g_bootDTB
.type g_bootDTB, @object
g_bootDTB:
    .dword 0
.size g_bootDTB, 8

.section .text.init.enter, "ax"
.global _start
.type _start, @function

_start:
    /* Mask S-mode interrupts until the kernel enables them. */
    csrci sstatus, 0x2

    /* Allow S-mode to read the time CSR (Linux head.S / OpenSBI hand-off). */
    li t0, 0x2
    csrw scounteren, t0

    /* Secondary harts: park until SMP bring-up exists. */
    bnez a0, .Lpark

    /* Preserve OpenSBI args across the C runtime setup. */
    mv s0, a0
    mv s1, a1

    /* gp first (RISC-V ABI / picolibc). */
    .option push
    .option norelax
    la gp, __global_pointer$
    .option pop

    /* tp = hartid (a0); S-mode must never csrr mhartid. */
    mv tp, s0

    /* Match picolibc crt0: set sstatus.FS so FP ops do not illegal-insn. */
    li t0, 0x2000
    csrs sstatus, t0
    csrwi fcsr, 0

    la sp, _stack_top

    /* .data: ROM LMA -> RAM VMA (picolibc layout). */
    la t0, _sidata
    la t1, _sdata
    la t2, _edata
1:
    bgeu t1, t2, 2f
    ld t3, 0(t0)
    sd t3, 0(t1)
    addi t0, t0, 8
    addi t1, t1, 8
    j 1b

2:
    la t0, _sbss
    la t1, _ebss
3:
    bgeu t0, t1, 4f
    sd zero, 0(t0)
    addi t0, t0, 8
    j 3b

4:
    la t0, __sbss_start
    la t1, __sbss_end
5:
    bgeu t0, t1, 6f
    sd zero, 0(t0)
    addi t0, t0, 8
    j 5b

6:
    /* Stash DTB pointer only (boot payload, not a privilege-mode flag). */
    la t0, g_bootDTB
    sd s1, 0(t0)

    call __libc_init_array
    call main

.Lpark:
    wfi
    j .Lpark

.size _start, . - _start
