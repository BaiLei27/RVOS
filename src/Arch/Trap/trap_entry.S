/*
 * S-mode trap entry, direct (non-vectored) stvec mode.
 *
 * On entry the hardware has already:
 *   - saved the interrupted PC into sepc
 *   - updated sstatus: SPIE = SIE, SIE = 0, SPP = previous privilege mode
 *
 * sscratch protocol (U-mode ready):
 *   S-mode: sscratch == 0
 *   U-mode: sscratch == &HartScratch { userSp, kernelSp, hartId, userT6 }
 *
 *   csrrw t6, sscratch, t6
 *     t6==0  → from kernel; restore t6, keep current sp
 *     t6!=0  → from user;   t6=&HartScratch, sscratch holds user t6
 */
.section .text.svec_table, "ax", @progbits
.align 4
.globl s_trap_vector_base

s_trap_vector_base:
    csrrw   t6, sscratch, t6
    bnez    t6, .Ltrap_from_user

    /* Kernel path: sscratch holds interrupted t6; restore it and clear scratch. */
    csrrw   t6, sscratch, zero

.Ltrap_save:
    addi    sp, sp, -256

    sd      ra,  0(sp)
    sd      gp,  16(sp)
    sd      tp,  24(sp)
    sd      t0,  32(sp)
    sd      t1,  40(sp)
    sd      t2,  48(sp)
    sd      a0,  72(sp)
    sd      a1,  80(sp)
    sd      a2,  88(sp)
    sd      a3,  96(sp)
    sd      a4,  104(sp)
    sd      a5,  112(sp)
    sd      a6,  120(sp)
    sd      a7,  128(sp)
    sd      t3,  216(sp)
    sd      t4,  224(sp)
    sd      t5,  232(sp)
    sd      t6,  240(sp)

    call    s_trap_handler

    ld      ra,  0(sp)
    ld      gp,  16(sp)
    ld      tp,  24(sp)
    ld      t0,  32(sp)
    ld      t1,  40(sp)
    ld      t2,  48(sp)
    ld      a0,  72(sp)
    ld      a1,  80(sp)
    ld      a2,  88(sp)
    ld      a3,  96(sp)
    ld      a4,  104(sp)
    ld      a5,  112(sp)
    ld      a6,  120(sp)
    ld      a7,  128(sp)
    ld      t3,  216(sp)
    ld      t4,  224(sp)
    ld      t5,  232(sp)
    ld      t6,  240(sp)

    addi    sp, sp, 256
    sret

/*
 * U→S stub: switch to kernel stack from HartScratch, then park.
 * Full GP save into a user TrapFrame lands with the process model.
 * Offsets must match arch::trap::HartScratch.
 */
.Ltrap_from_user:
    sd      sp, 0(t6)          /* userSp_ */
    csrr    t0, sscratch
    sd      t0, 24(t6)         /* userT6_ */
    ld      sp, 8(t6)          /* kernelSp_ */
    mv      a0, t6
    call    s_trap_from_user
1:
    j       1b
