/*
 * task_trampoline: first resume target of a fresh kernel thread.
 *
 * Scheduler::Create seeds a task's sched::Context with ra = task_trampoline,
 * sp = stack top, s0 = Entry. arch_ctx_switch restores that context and
 * `ret`s here with s0 still holding Entry, so the thread starts with a clean
 * stack and interrupts on.
 *
 * A thread entry must never return; if it does, task_on_return exits it.
 */
.section .text, "ax", @progbits
.globl task_trampoline
.align 2

task_trampoline:
    csrsi   sstatus, 2          /* set SIE: fresh thread runs preemptible */
    jalr    s0                  /* call the thread entry; s0 seeded by Create */
    call    task_on_return      /* Entry returned: treat as exit */
1:
    j       1b
