# RVOS++ Development Documentation

> For the current codebase (C++23 / RISC-V RV64 / picolibc). Updated: 2026-12-26
> Companion docs: `docs/TODO.MD` (roadmap & progress), `docs/Naming_conventions.md` (naming conventions)
> Repository: https://github.com/BaiLei27/RVOS

---

## 1. Project Overview

RVOS++ is a minimal bare-metal operating system for RISC-V (QEMU virt), written in modern C++ (C++23).

| Item | Value |
| ---- | ----- |
| Language | C++23 (`CMAKE_CXX_STANDARD 23`), assembly `.S` |
| Target | `riscv64`, `-march=rv64gc -mabi=lp64 -mcmodel=medany` |
| Runtime | picolibc (`picolibcpp.specs` provides `_start` and the C library) |
| Virtual platform | QEMU `virt` (`-M virt -m 1G -smp 1`); RAM base `0x80000000` |
| Build | CMake >= 3.20 + Ninja/Make + RISC-V bare-metal toolchain >= 12.0 |
| Board selection | compile-time `-DRVOS_BOARD=qemu/Virt` (default) or `qemu/SifiveU` |
| Artifact | CMake project `RVOS++`; kernel image `build-*/src/Kernel/RVOS++` |

Source layout:

```
inc/
  Arch/CSR/CSRManager.hh        S-mode CSR singleton (typed CSR enums + templates, namespace csr)
  Arch/Trap/Trap.hh             S-mode trap dispatch (stateless, hook registry, namespace trap)
  Arch/Trap/TrapFrame.hh        GpFrame / HartScratch layouts for trap entry
  Arch/Ctx/SchedContext.hh      callee-saved register set for a context switch (namespace sched)
  HAL/Device/DevHandle.hpp      type-erased device port (concept-driven thunks, namespace dev)
  HAL/Device/DevCRTP.hpp        Char CRTP helper + Serial IRQ base (namespace dev)
  HAL/Device/Console.hpp        system console + LineDiscipline + Printk (namespace dev)
  HAL/Drivers/Intc/             Plic.hh / Aplic.hh / Clint.hh (namespace drv)
  HAL/Drivers/Serial/           ns16550A.hh / UartConfig.hh (driver in namespace drv)
                                ISerial.hh is legacy dead code (still includes missing Device/IChar.hh)
  HAL/MMIO/MMIO.hpp             register read/write wrapper (namespace mmio: MMIO / PMMIO)
  HAL/Bus/IBus.hh               legacy skeleton, unused
  Kernel/Kernel.hh              kernel bring-up singleton (global namespace)
  Kernel/IRQ/Irq.hh             external IRQ registry (namespace irq)
  Kernel/Sched/                 Task.hh / ReadyQueue.hh / Scheduler.hh / WaitQueue.hh (global)
  Platform/Board.hh             board bring-up contract
  Platform/DevTrees.hh          device-tree node model + NodeTable<Id,N>
  Platform/qemu/Virt.hh         QEMU virt node table
  Platform/qemu/SifiveU.hh      QEMU sifive_u node table (alt board)
  Util/ISingleton.hpp           CRTP singleton base
  Util/CircBuffer.hpp           fixed-capacity ring buffer (namespace util)
  Util/Concepts/DevCep.hh       device capability concepts (namespace cep)
  Util/Concepts/BusCep.hh       bus concept (unused, namespace hal::concepts)
src/
  Arch/CSR/CSRManager.cc
  Arch/Trap/Trap.cc, trap_entry.S
  Arch/Ctx/switch.S             callee-saved context switch
  Arch/Boot/asm_start.S, os_start.S   (os_start.S used under RVOS_BOOT_OPENSBI)
  HAL/Device/Console.cc
  HAL/Drivers/Intc/Plic.cc, Aplic.cc, Clint.cc
  HAL/Drivers/Serial/ns16550A.cc
  HAL/Platform/DevTrees.cc
  HAL/Platform/qemu/Virt.cc, SifiveU.cc
  Kernel/Kernel.cc, IRQ/Irq.cc, Init/init.cc
  Kernel/Sched/Task.cc, ReadyQueue.cc, Scheduler.cc, WaitQueue.cc
tests/
  arch/trap/TrapSync.cc         S-mode synchronous exception tests
  hal/drv/uart0.cc              NS16550A integration tests
  kernel/sched/Sched.cc         scheduler regression + load tests
  picolibc/                     toolchain smoke tests (hw.c / hw.cc / uart.cc)
  inc/Checks.hpp                tst::Checks helper
```

---

## 2. Build & Run

```shell
Arch=$(uname -m)
cmake -B build-${Arch} -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build-${Arch} -v
```

Options:

- `-DenableTests=ON` — build the bare-metal integration tests (`tests/`, needs an RV64 toolchain; run with `ctest`). Default is `OFF`.
- `-DRVOS_BOARD=qemu/SifiveU` — select the alternate board (default `qemu/Virt`).
- `-DRVOS_BOOT_OPENSBI=ON` — boot as an OpenSBI payload (S-mode entry) instead of `-bios none` (M→S `mret`).
  Kernel and tests share this flag: same `_start`, link address, QEMU `-bios`, and `ctest`.
- `-DenableINST=ON` / `-DenableASM=ON` — optional sub-projects (instruction tools, asm scratch).

Outputs: `build-${Arch}/src/Kernel/RVOS++` (kernel image) + `RVOS++.map` (linker map).
Builds enable LTO by default (`CMAKE_INTERPROCEDURAL_OPTIMIZATION ON`).

Linker layout (`src/Arch/Linker/qemu-virt_rv.ld`): flash 64M, RAM at `0x84200000` size 256M, stack 1M, heap min 16M.
`-bios none` loads at `0x80000000`; OpenSBI payload is linked at `0x80200000` via `ApplyBoot()`.

Run on QEMU (auto-detects RV32/RV64 and `-bios` from the ELF entry, unless `QEMU_BIOS` is set):

```shell
scripts/shell/qemu_run.sh build-*/src/Kernel/RVOS++
# or via cmake target
cmake --build build-${Arch} -t run-RVOS++
```

Debug: `scripts/shell/qemu_debug.sh <elf>` or `cmake --build build-${Arch} -t dbg-RVOS++`
(starts QEMU with `-s -S` and attaches lldb/gdb on `:1234`).

Code checks (optional, needs `clang-format` / `clang-tidy`):

```shell
cmake --build build-${Arch} -t fmt     # clang-format over HAL/Arch/Kernel/tests sources
cmake --build build-${Arch} -t tidy    # clang-tidy
```

`fmt` collects the `SOURCES` of every target that calls `SetupCodeChecks()` plus every
`AddRISCVTst()` test target; alt-board sources are formatted via a non-building custom target.

---

## 3. Boot Flow

```
picolibc `_start` (M-mode: disable interrupts, init sp, copy .data, zero .bss)
  └─> main()                          src/Kernel/Init/init.cc
        └─> Kernel::Instance().Run()  src/Kernel/Kernel.cc
              │ 1. init(): boardInit() -> BindIntc() + BindConsole() -> Printk ready
              │ 2. register tick / external-IRQ / resched hooks on SupervisorTrap
              │ 3. SupervisorTrap::Init()        // stvec = vector base, sscratch = 0
              │ 4. csr::Manager::StartSupervisorMode(supervisorMain)
              │       M-mode: MPP=S, MEPC=entry, paging off (SATP=0),
              │       delegate medeleg/mideleg=ALL, SIE(SEIE|STIE),
              │       PMP all physical memory, SSTC timer (stimecmp), tp=hartid
              │       └─> mret into S-mode
              └─> S-mode supervisorMain()
                    init board INTC for this hart
                    irq::Registry::Request(UART IRQ, onUartIRQ)
                    enable the UART RX IRQ
                    enable global S-mode interrupts
                    print banner + prompt (`rvos++> `)
                    create demo kernel threads, start the scheduler
                    (Start() parks the boot context forever; idle reaps DEAD and wfi)
```

Key points:

- **M-mode runs only once for the transition** (`-bios none` path); under `-bios default` the kernel is already in S-mode and `StartSupervisorMode()` just calls the entry.
- **The trap vector must be installed before enabling interrupts.**
- **Console is bound before UART Init**: `BindConsole()` binds first, so a fault during init still prints through `panic()`.
- **The timer interrupt drives the tick**: `stimecmp = time + INTERVAL_TICKS` in M-mode; after entering S-mode a trap fires every period.
- **UART RX is interrupt-driven**: the board INTC claims the UART IRQ, `irq::Registry` dispatches it to the registered UART callback.
- **The scheduler starts after init**: `Scheduler::Start()` creates the idle task and never returns to the boot context.

---

## 4. Modules (functional overview)

### 4.1 Kernel (`inc/Kernel/Kernel.hh`, `src/Kernel/Kernel.cc`)

Bring-up singleton: performs board init (INTC + console bind), wires the timer / UART / reschedule
hooks into the trap subsystem, installs the trap vector, transitions to S-mode, prints the boot banner,
creates the demo kernel threads and hands the CPU to the scheduler.

| Interface | Description |
| ---- | ---- |
| `int Run()` | Entry: init → register hooks → install trap vector → `StartSupervisorMode`, then starts the scheduler |
| `supervisorMain()` (static) | S-mode entry: INTC hart init, `irq::Registry::Request` UART, UART RX IRQ, banner, demo threads, scheduler |
| `onTimerTick()` / `onUartIRQ()` (static, `noexcept`) | Tick callback on `SupervisorTrap`; UART IRQ callback on `irq::Registry` |

External device IRQs are registered through `irq::Registry` (`inc/Kernel/IRQ/Irq.hh`): `Request(irq, handler)` stores the callback and unmasks the line on the current hart. Adding a device is register + device-side IRQ enable; Trap only forwards `scause` supervisor-external to `Handle()`.

| Interface | Description |
| ---- | ---- |
| `Register(irq, handler)` / `Unregister(irq)` | Store or drop an ISR callback |
| `Enable(irq, priority=1)` / `Disable(irq)` | Unmask / mask the line on this hart |
| `Request(irq, handler, priority=1)` | Register and enable in one step |
| `Handle(hart)` | Claim, dispatch, complete; unhandled IRQs print and complete |
| `HasHandler(irq)` | True when a callback is stored |

`onTimerTick()` increments kernel `TickCount_` and calls `Scheduler::OnTick()`. Demo threads are
`demoTaskA` (priority 16, `Sleep(1)`) and `demoTaskB` (priority 15, `Sleep(2)`).

### 4.2 Arch/CSR — `csr::Manager`

Singleton wrapping M/S/U CSR access. CSR addresses are typed enums constrained by a concept, so
reads/writes/set/clear are single-instruction templates with no runtime switch; M-mode CSRs are
excluded from compilation under OpenSBI boot. Also owns the privilege transition into S-mode,
interrupt enable/disable helpers (including a nestable save/restore critical section), and the
Sstc periodic timer arming.

| Interface | Description |
| ---- | ---- |
| `template<xCSR C> Read()` / `Write(v)` / `SetBits(mask)` / `ClearBits(mask)` | Typed CSR access, single `csrr/csrw/csrrs/csrrc` |
| `StartSupervisorMode(entry)` | M→S transition via `mret` (or direct call under OpenSBI) |
| `EnableInterrupts()` / `DisableInterrupts()` | Global S-mode interrupt toggle (`sstatus.SIE`) |
| `SaveAndDisableInterrupts()` / `RestoreInterrupts(saved)` | Nestable critical section (returns previous SIE state) |
| `EnableTimerInterrupt()` / `DisableTimerInterrupt()` | S-mode timer interrupt toggle (`sie.STIE`) |
| `SetStimecmpIntervalTicks()` | Arm the next SSTC timer period |
| `ReadTime()` | Read the `time` CSR |
| `CPUid()` / `MHartId()` | Hart id from `tp` (do not read `mhartid` from S-mode) |

### 4.3 Arch/Trap — `trap::SupervisorTrap`

Stateless S-mode trap subsystem: installs the trap vector, captures a per-trap CSR snapshot on the
interrupted stack (never a shared member, since a task may switch away inside a handler), dispatches
interrupts and exceptions, and holds the hook registry (tick handler, external-IRQ hook, reschedule hook)
plus a per-hart reschedule flag. External interrupts are handed to `irq::Registry::Handle`, which
claims from the board INTC, runs the registered handler and completes the IRQ. Exceptions either
advance past breakpoint/ecall or panic.
The assembly entry saves caller-saved registers, calls the C handler and restores on `sret`;
U-mode entries use the `sscratch` swap and land in a placeholder panic path.

| Interface | Description |
| ---- | ---- |
| `Init()` | Install stvec (direct mode) and clear `sscratch`; call before enabling IRQs |
| `OnTrap()` | C-level trap entry: capture snapshot, dispatch interrupt/exception, run resched hook at exit |
| `SetTickHandler(handler)` | Register the timer tick callback (`void(*)() noexcept`) |
| `SetExternalIrqHook(handler)` | Register the external-IRQ dispatcher (`void(*)(uint32_t hart) noexcept`) |
| `SetReschedHook(handler)` / `RequestResched()` | Register / defer the reschedule at next trap exit |
| `ArmUserScratch(scratch)` | U-mode sscratch protocol |
| `ExceptionName(code)` / `InterruptName(code)` | Cause code → name |

Hook shapes are plain `void(*)() noexcept` function pointers. The per-trap snapshot type is `trap::Context`.

### 4.4 Arch/Ctx — context switch

Callee-saved integer register set (`sched::Context`) and the assembly switch routine. The switch
saves the current context, restores the target context, and resumes at the restored return address.
Callers must run with interrupts disabled for the duration of the switch.

| Interface | Description |
| ---- | ---- |
| `sched::Context` | Callee-saved set (`ra`, `sp`, `s0`–`s11`, 112 bytes) |
| `arch_ctx_switch(from, to)` | Write the running context into `from`, restore `to`, resume at its return address |

### 4.5 Kernel/Sched — kernel-thread scheduler

Single-hart, priority-preemptive kernel-thread scheduler (Phase 1: no MMU, no process model).
`Task` / `TaskPool` / `ReadyQueue` / `WaitQueue` / `Scheduler` currently live in the global namespace.

- **`Task` / `TaskPool`** — kernel-thread control block plus a fixed static TCB + stack pool (no heap).
  Each slot has a stack-overflow canary; exited tasks are reaped back to free slots by the idle loop.
  A new task is seeded to resume at the trampoline, enable interrupts, and enter the thread function.
  Pool size 16, 4KB stack per slot.
- **`ReadyQueue`** — one FIFO ready queue per priority plus a ready bitmap; O(1) highest-priority pick.
  Lower numeric priority is higher. 32 levels.
- **`WaitQueue`** — intrusive FIFO waiter list for block/wake; all state transitions stay in the scheduler.
- **`Scheduler`** — singleton holding the task pool, ready queue, and current/idle pointers.
  Policy: strict priority; same-priority round-robin; a task may be marked cooperative (never tick-preempted).
  Provides create, start, yield, tick sleep, block/unblock, wait/wake one or all, exit, and dead-task reap.
  IRQ handlers request a deferred reschedule at trap exit; a thread-context wakeup switches immediately
  when the woken task outranks the caller. Schedule decisions run inside a CSR critical section.

**`Scheduler`**

| Interface | Description |
| ---- | ---- |
| `Create(entry, priority, name, preemptible=true)` | Reserve a pool slot and make a READY task; `nullptr` when the pool is full |
| `Start()` | Create the idle task and switch to the highest-priority ready task; does not return |
| `OnTick()` | Tick accounting, wake expired sleepers, request preemption when warranted |
| `Reschedule()` / `ReschedHook()` | Deferred decision point at trap exit; switches only if needed |
| `Yield()` / `Sleep(ticks)` | Yield the CPU / sleep for N ticks (`ticks==0` returns immediately, does not yield) |
| `Block()` / `Unblock(task)` | Block the current task / make a task READY |
| `Wait(queue)` / `WakeOne(queue)` / `WakeAll(queue)` | Block on a `WaitQueue` / wake one or all waiters |
| `Exit()` / `ReapDead()` | Terminate the current task / recycle DEAD slots to FREE |
| `Current()` / `TickCount()` | Running task / scheduler tick count |
| `IsStacksOk()` | True when every live task stack still holds its canary |

**`Task` / `TaskPool` / `ReadyQueue` / `WaitQueue`**

| Interface | Description |
| ---- | ---- |
| `Task` | TCB: `name_`, `context_`, `state_`, `priority_`, `wakeTick_`, `sliceLeft_`, `preemptible_`, ready/wait links |
| `TaskPool::Alloc()` / `StackTop(slot)` | Reserve a FREE slot / aligned stack top |
| `ArmCanary(slot)` / `IsCanaryOk(slot)` / `IsAllCanariesOk()` | Stack-overflow canary management |
| `TaskPool::ReapDead()` | Recycle DEAD slots to FREE |
| `ReadyQueue::Push(task)` / `PopHighest()` | Enqueue / take the highest-priority head (bitmap, O(1)) |
| `ReadyQueue::HighestPriority()` | Highest ready priority; `S_PRIO_LEVELS` when empty |
| `WaitQueue::Push(task)` / `Pop()` | Append a waiter / detach the oldest waiter |

### 4.6 HAL/Device

- **`dev::Handle`** — type-erased device port. Wraps an object with function-pointer thunks generated from
  device concepts, exposing only the capabilities the wrapped object actually has (lifecycle, char stream,
  serial config). Not a device base class.
- **`dev::Console`** — system console singleton and character device. Holds a type-erased backend handle
  (the board UART), a line discipline for input editing (backspace, kill-line, backed by a ring buffer),
  and a prompt. Provides character I/O, variadic formatted print that returns a byte count, the UART RX
  interrupt path (CR→LF, edit, echo), and prompt handling. Kernel/trap output always goes through here,
  never a named UART IP. The current prompt is `rvos++> `; a completed input line is echoed then dropped
  (no command parser yet).
- **`dev::Char` / `dev::Serial`** — `Char` is a CRTP helper: any driver that implements `PutChar` gets
  string output via deducing-this. `Serial` is the board UART IRQ surface (IRQ line, RX/TX IRQ toggles,
  interrupt handler) without naming the UART IP.

**`dev::Handle`**

| Interface | Description |
| ---- | ---- |
| `Init()` / `Deinit()` | Lifecycle forward |
| `Name()` | Device name |
| `ReadChar()` / `PutChar(c)` | Character stream (when the wrapped type is a char device) |
| `SetConfig(cfg)` / `Config(cfg)` | Serial configuration (when the wrapped type is configurable) |
| `IsCharDevice()` / `IsSerialDevice()` | Capability queries |

**`dev::Console` / `dev::Char` / `dev::Serial`**

| Interface | Description |
| ---- | ---- |
| `Console::Bind(backing)` | Bind a lifecycle + char device as the backend |
| `Console::HasBound()` | Whether a backend is bound |
| `Console::SetPrompt(prompt)` | Show the prompt now and again after each completed input line |
| `Console::PutChar(c)` / `ReadChar()` | Console character I/O |
| `Console::Printk(args...)` | Variadic formatted print; returns bytes written or -1 |
| `Console::Intr(raw)` | UART RX interrupt path: CR→LF, edit, echo |
| `Char::Puts(text)` | String-put via deducing-this over `PutChar` |
| `Serial::IRQ()` / `EnableRxIRQ()` / `EnableTxIRQ()` / `DisableIRQ()` / `HandleIRQ()` | IRQ line, IRQ control, interrupt handler |

### 4.7 HAL/Drivers/Serial — `drv::NS16550A`

16550A UART driver over a typed MMIO register block. Uses a software TX ring buffer on top of the
hardware FIFO; supports baud / data-bits / parity / stop-bits / flow-control configuration, and the
IRQ surface (RX pushes into the console, TX drains the software FIFO). Config lives in a plain
`drv::uart::Config` value struct. Satisfies the serial device capability concept. `Name()` is static.

| Interface | Description |
| ---- | ---- |
| `Init()` / `Deinit()` | Init/close (idempotent) |
| `Name()` | Device name |
| `ReadChar()` / `PutChar(c)` | Char read/write (software TX FIFO on `PutChar`) |
| `SetConfig(cfg)` / `Config(cfg)` | Baud / data-bits / parity / stop-bits / flow-control |
| `EnableRxIRQ()` / `EnableTxIRQ()` / `DisableIRQ()` | IRQ control |
| `HandleIRQ()` | IRQ handler: RX pushes to console, TX drains the software FIFO |

### 4.8 HAL/Drivers/Intc

External interrupt controllers, each constructed from a device-tree node: PLIC (QEMU virt default),
AIA APLIC, and CLINT (mtime / mtimecmp / msip). They share a per-hart init/enable/disable/claim/
complete shape; CLINT additionally exposes the timer counter and software-interrupt bit. Hart
arguments are `uint32_t`. The board selects which chip is active. Types live in `namespace drv`.

| Interface | Description |
| ---- | ---- |
| `Plic` / `Aplic`: `Init()` / `Deinit()` / `Name()` | Chip lifecycle |
| `InitHart(hart)` | Per-hart init (threshold, etc.) |
| `Enable(hart, irq, priority=1)` / `Disable(hart, irq)` | IRQ enable / disable for a hart |
| `Claim(hart)` / `Complete(hart, irq)` | Claim the pending IRQ / signal completion |
| `MaxIRQ()` | Highest supported IRQ number |
| `Clint`: `ReadMtime()` | Read the timer counter |
| `Clint`: `WriteMtimecmp(hart, value)` / `SetMsip(hart, pending)` | Timer compare / software interrupt bit |

### 4.9 HAL/MMIO

Type-safe memory-mapped register wrapper. Two forms: one holding the register value inline (used
inside a register-block struct) and one constructed from an address. Every access is volatile so
the compiler cannot elide it; operations cover read/write, bit set/clear/toggle, single-bit set/reset,
and assignment/read sugar. Types live in `namespace mmio`.

| Interface | Description |
| ---- | ---- |
| `mmio::MMIO<T>` / `mmio::PMMIO<T>` | Inline-value register / address-based register wrapper |
| `Read()` / `Write(val)` | Volatile read / write |
| `SetBits(mask)` / `ClearBits(mask)` / `ToggleBits(mask)` | Bit operations |
| `Set(pos)` / `Reset(pos)` | Set / clear a single bit |
| `operator=(T)` / `operator T()` | Assignment / read sugar |
| `mmio::Read<T>(addr)` / `Write(addr, val)` / `SetBits(addr, mask)` / `ClearBits(addr, mask)` | Free-function register access |

### 4.10 Platform

- **Board contract** — board-independent bring-up surface: the board's device-node table, lazy device
  instances behind abstract types (UART, PLIC/APLIC/CLINT), the active external IRQ chip, INTC init,
  and console bind (bind then init the UART, returning the driver status). Upper layers never name a
  concrete UART IP.
- **Device trees** — a plain memory-mapped device node record plus a fixed-size, id-indexed node table
  with constexpr lookups; board-specific node tables for QEMU virt and sifive_u.

Board selection is compile-time; each board supplies its own implementation of the board contract.

| Interface | Description |
| ---- | ---- |
| `dts::board::Nodes()` | The board's device-node table |
| `Uart0()` / `Plic0()` / `Aplic0()` / `Clint0()` | Lazy device instances (construct on first use) |
| `ActiveIntc()` | Active external IRQ chip (`drv::Plic &` on both current boards) |
| `BindIntc()` / `BindConsole()` | Init the board INTC / bind and init the console UART (returns init status) |
| `NodeTable<Id,N>`: `GET` / `BASE` / `SIZE` / `IRQ` / `CLOCK` / `ALL` | Constexpr node-table lookups |
| `dts::Find(nodes, name)` / `FindByCompatible(nodes, compatible)` | First matching node or `nullptr` |

### 4.11 Util

- **`ISingleton<T>`** — CRTP singleton base with deleted copy/move; for truly unique global singletons only
  (not per-hart instance pools).
- **`util::CircBuffer<T,N>`** — fixed-capacity ring buffer with inline storage (no dynamic allocation).
  Supports push/pop, drop-newest (backspace-style), clear, front peek, empty/full/size/space.
  Logically removed elements do not run destructors — prefer trivial types.

| Interface | Description |
| ---- | ---- |
| `ISingleton<T>::Instance()` | Unique instance accessor |
| `CircBuffer::Push(value)` | Append an element; false when full |
| `Pop()` / `PopBack()` | Remove the oldest element / drop the newest (backspace) |
| `Clear()` | Logically clear the buffer |
| `Front()` / `IsEmpty()` / `Full()` / `Size()` / `Space()` | Peek and capacity queries |

### 4.12 Tests

| Target | Content |
| ---- | ---- |
| `picolibc_tst_c*` / `picolibc_tst_cc*` | Toolchain smoke tests (C / C++ STL / early UART print), RV32 and RV64 |
| `uart0` | NS16550A integration tests (init, name, IRQ, char I/O, config, LCR/MCR, deinit) |
| `TrapSync` | S-mode synchronous exception tests (store/load fault, misaligned, illegal inst, breakpoint, ecall) |
| `Sched` | Scheduler tests (ready queue, create/preempt, priority, round-robin, cooperative, sleep/wake, unblock, wait queue, exit/reap, stack canary) |
| `Irq` | External IRQ registry tests (reject bad irq, register/unregister, virtio/PCI irq numbers) |

Tests are added with `AddRISCVTst()`: it builds an executable, runs it under QEMU via `ctest`,
registers it for `fmt`, and follows `RVOS_BOOT_OPENSBI` for RV64 targets the same way as the kernel.
RV32 picolibc smoke tests stay on the picolibc / `-bios none` path.

---

## 5. Key Runtime Flows

### 5.1 Timer tick + scheduler

```
SSTC timer expires (sie.STIE=1 and sstatus.SIE=1)
  └─> trap entry -> SupervisorTrap::OnTrap()
        ├─ capture stack-local trap context
        ├─ handleInterrupt(SUPERVISOR_TIMER)
        │     ├─ re-arm next period (stimecmp)
        │     └─ tick handler: Kernel tick count++ -> Scheduler::OnTick()
        │           ├─ wake expired sleepers
        │           ├─ decrement running task's time slice
        │           └─ request deferred reschedule if policy demands
        ├─ at trap exit: honour resched flag -> Scheduler::Reschedule()
        │     └─ pick highest-priority ready task, switch context if needed
        └─ restore sepc/sstatus from the stack frame -> sret
```

### 5.2 External (UART RX) interrupt

```
UART raises RX IRQ -> board INTC pending
  └─> trap entry -> OnTrap() -> handleInterrupt(SUPERVISOR_EXTERNAL)
        └─ irq::Registry::Handle(hart)
              ├─ intc.Claim(hart) -> IRQ number
              ├─ dispatch registered handler -> kernel UART callback
              │     └─ driver HandleIRQ() -> Console::Intr() (CR→LF, edit, echo)
              └─ intc.Complete(hart, IRQ)
```

### 5.3 Synchronous exception

```
ecall / ebreak / illegal inst ... -> trap entry -> OnTrap()
  └─> handleException()
        ├─ BREAKPOINT / ECALL -> sepc += 4 -> resume
        └─ others -> panic (print scause/sepc/stval, then wfi loop)
```

### 5.4 Context switch

```
scheduler picks next task (interrupts masked)
  └─> save current callee-saved context, restore next context
        ├─ resumed task returns from its previous switch call
        └─ fresh task resumes at the trampoline: enable interrupts, enter thread function
```

---

## 6. Coding Conventions

- Follow `docs/Naming_conventions.md` for names, types, member suffixes and comments.
- Prefer modern constructs: concept constraints, `std::bit_cast` / `std::to_underlying`, deducing-this, `ISingleton` for singletons.
- Headers `.hh`/`.hpp`, implementations `.cc`; RISC-V inline assembly is confined to the CSR/MMIO wrappers and the trap/context-switch entry.
- Include roots are `inc`, `inc/HAL`, `inc/Arch`; Util headers are reached as `"Util/..."` from the `inc` root.
- Run `cmake --build <builddir> -t fmt` before committing.

---

## 7. Known Limitations & Next Steps

- No MMU / user processes: tasks are kernel threads sharing one address space; the U-mode trap path is a placeholder panic.
- No dynamic memory allocator (only stack/heap regions from the linker script); tasks and stacks come from fixed static pools (`TaskPool`: 16 slots, 4KB each, no heap).
- Single-core focus: per-hart trap state (`g_hartState`) exists, but tick/IRQ/resched hooks and the scheduler are module-level globals.
- No nested interrupt depth accounting; only a nestable SIE save/restore critical section (`SaveAndDisableInterrupts` / `RestoreInterrupts`).
- External IRQs go through `irq::Registry` (`Register` / `Request` / `Enable` / `Disable`); only UART0 is requested at boot.
- Legacy skeletons remain: `ISerial.hh` (includes a non-existent `Device/IChar.hh`, dead code pending removal), `IBus.hh`, `BusCep.hh`.
- `src/Arch/Boot/os_start.S` is used by the kernel and RV64 tests under `-DRVOS_BOOT_OPENSBI`; the `-bios none` build uses picolibc `_start`.
- Scheduler gaps: no `Suspend` / `Resume`; no FP context (context switch saves integer callee-saved regs only, `sstatus.FS` unused); sleeping tasks are woken by a full pool scan in `OnTick` (no dedicated delay queue); kernel stack is unprotected (only task stacks have a canary); task stacks are fixed at 4KB with no guard page. `Sleep(0)` currently returns immediately; yielding requires `Yield()`.
- No synchronization primitives (mutex/semaphore/event/IPC), no soft timers, no syscalls yet; `Sleep` is tick-based with no finer timer.
- `Kernel::supervisorMain()` still runs demo threads (`demoTaskA` / `demoTaskB`) to exercise the scheduler; the console prompt only echoes, with no shell commands.
- Namespaces are only partly unified: `csr` / `dev` / `drv` / `mmio` / `trap` / `sched` exist, but `Kernel`, `Scheduler` and `Task` remain global.
