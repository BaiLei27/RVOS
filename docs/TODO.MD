# [INST]

> Current status summary (updated 2026-12-26) — subproject `subprj/inst` (RVINST v0.9.3)
>
> **Done**
> * ISA/Regs: `InstFormat` (R/I/S/B/U/J/C/R4), `InstLayout` bitfield union (32-bit R/R4/A/FP/I/S/B/U/J + RVC CR/CI/CSS/CIW/CL/CS/CA/CB/CJ), field tables (`GetInstFields` / `RShape` / `CShape` / `IImmShape`), `OpcMap`, integer/FP register maps + unprivileged CSR table
> * Instruction tables: per-type `G_INST_TABLE` (`InstInfo{name_, XLEN_, keyID_, opcode_}`) with unified `PACK_KEY(payload, opc)`; RV32I/RV64I/RV128I + M/A/F/D/Q + C (RV32C/RV64C) + Zicsr/Zifencei + R4 FMAs
> * Decoder/Encoder: `Instruction` (binary/assembly ctors), `InstTypeFactory::CreateType`, `BiLookupTable` bidirectional key lookup, `IBaseInstType::Parse()` / `Assembly()`, `util::InputParse` (input classification, `ParseInt` with dec/hex/bin/octal + sign, `ParseMemOperand` `imm(reg)`), `util::Error` / `Expected_u`
> * Output: `OutputFormatter` (plain/colored/JSON), field table + bit-field diagram, `InstFormatView` bit labels, ABI/arch register names, per-instruction manual link
> * CLI: `decode` / `encode` / `repl` / `file` / `reg` / `list`, `--abi` / `--json` / `--save-history`, `LineEditor`, `InputHistoryMgr` persistence
> * GUI (GTKMM4): `RISCVInstWindow`, `InstFormatUI` (binary field / asm mnemonic widgets, hover highlight), `FileLoader`, `SettingsPanel`, `InstListPanel` (`InstCatalog`), `AboutWindow`
> * Build: shared `libRVINST_backend`, CLI + GUI frontends, `Logger` + `cmake` submodules, LTO, `fmt`/`tidy` targets, configure-time version/commit header
> * Tests: CTest `insts_suite` (605 CLI vectors in `tests/inst_sets.txt`: 511 impl + 94 todo), `file_io_suite`, `input_history_suite`
>
> **Not done**
> * Zfh / Zawrs / Zihintntl (listed as todo vectors), ELF/hex-dump disassembly, data-only plugin mechanism, direct Core unit tests, error-path coverage
>
> See `subprj/inst/README.md` for build, CLI and GUI usage.

---

### 0. Project initialization / infrastructure

* [x] Define the code structure and approximate directories — actually `inc/` + `src/` layered as `Core` / `Cli` / `Gui` / `ISA` / `Util`, `tests/` regression tests, `Logger` and `cmake` as git submodules

---

### 1. ISA description / metadata module

* [x] Define a data structure that describes one instruction format (R-type, I-type, S-type, B-type, U-type, J-type, and compressed C-type) (`InstFormat`, `InstLayout` union, `RShape`/`CShape`/`IImmShape`, `GetInstFields`/`GetRInstFields`/`GetCInstFields`/`GetIInstFields`)
* [x] Define a data structure that describes each instruction's opcode/funct3/funct7/funct2/etc, its format, and operand types (rd, rs1, rs2, imm, …) (`InstInfo` + `PACK_KEY`, per-format tables `RType`/`R4Type`/`IType`/`SType`/`BType`/`UType`/`JType`/`CType::G_INST_TABLE`; `InstFormatView` holds operand/field labels)
* [x] Prepare an instruction table / opcode database: write metadata for every base-ISA instruction (for example RV32I) (RV32I/RV64I/RV128I covering the R/I/S/B/U/J tables)
* [x] (Optional) Support ISA extensions: a mechanism that makes adding a new instruction easy (for example M, A, F, D, C, custom) (M/A/F/D/Q/C/Zicsr/Zifencei + R4 added; `InstTypeFactory` dispatches format by opcode)

---

### 2. Binary → Decode → Internal Representation (Decoder) module

* [x] Define an Internal Representation (IR) structure — including mnemonic (name), operand fields (rd, rs1, rs2, imm, …), ISA variant/extension, and original binary / bit-field info (`Instruction` + `IBaseInstType` subclasses: `InstAssembly_`, `InstBitsField_`, `Layout_`, `XLEN_`, `Key_`, `Name()`, `Manual()`)
* [x] Implement bit-field extraction helpers (mask + shift + sign-extend immediate) (`InstLayout` bitfield view + `SetBitsField`; immediate packing lives in each `*Type::Parse()`/`Assembly()`)
* [x] Implement the decode flow from the instruction table: raw 32-bit (or 16-bit for compressed) binary → opcode → matching entry → extract fields → fill the IR (`Instruction(uint32_t)` → `InstTypeFactory::CreateType` → `BiLookupTable` key lookup → `Parse()`/`Decode()`)
* [x] For a binary that cannot be decoded, return an “invalid / unknown / unsupported” status (`util::Expected_u` + `Error`; unknown encodings fall through to `unimp` / `InstFormat::UNKNOWN`)

---

### 3. Assembly Parser + Encoder module

* [x] Implement a simple assembly parser (tokenizer + parser): recognize mnemonic, register names (x0, x1... or ABI names), immediates (decimal / hex / signed / unsigned), and separators such as commas / parentheses (`util::InputParse`: `ClassifyInstInput`, `ParseInt`, `ParseMemOperand`, `TrimAsciiWs`; each `*Type::Parse()` parses operands)
* [x] Convert parsed assembly into the same Internal Representation (IR) — validate operand count and operand types against the instruction definition (`IBaseInstType` + `InstAssembly_`/`InstBitsField_`)
* [x] Generate binary from the IR — encode fields: rd/rs1/rs2 → bit positions, immediate → proper sign-extend + encoding, funct3/funct7/opcode bits → write (`IBaseInstType::Assembly()` returns `InstLayout`, `operator uint32_t()`)
* [x] Report errors for illegal / unsupported assembly (`util::Error` / `Expected_u`; the CLI prints the error and returns non-zero)

---

### 4. Output / formatting / user interface

* [x] Pretty-print IR → assembly (string) in standard RISC-V assembly format (`Disassembly_` / `operator std::string()`, `OutputFormatter`)
* [x] Output binary as hex / binary strings (for example `0x...`, `0b...`) (`Instruction::HexStr()` / `BinStr()`, `std::bitset<32>`)
* [x] Provide a command-line interface (CLI) — hex/bin → assembly; assembly → hex/bin; batch files / stdin / stdout (`cli::CliApp` / `Commands`: `decode`/`encode`/`repl`/`file`/`reg`/`list`, `--abi`/`--json`/`--save-history`; `file` is line-oriented text, not an ELF/binary stream)
* [x] (Optional) Provide a library API so decoder/encoder can be called from other programs (shared `libRVINST_backend`; both CLI and GUI link it)

---

### 5. Tests / verification / regression

* [x] Write unit tests: at least one instruction per format (R/I/S/B/U/J), and check decode → encode → decode round-trip consistency (`insts_suite` drives the CLI over `tests/inst_sets.txt`, with decode and encode vectors for R/I/S/B/U/J/C/R4; no standalone Core unit-test executable)
* [ ] Test edge cases: immediate min/max, negative immediates, register bounds (x0, x31), illegal binary / illegal assembly / unsupported instruction — whether they error correctly (the vector table already scatters boundary immediates; illegal input and error paths are not covered yet)
* [ ] (Optional) System-test against known RISC-V test cases / instruction-set suites if available

---

### 6. Extended features (optional / later)

* [x] Support the compressed instruction set (C-extension, 16-bit instructions) (RV32C/RV64C, `CType` + 9 `CShape`s)
* [x] Support more ISA extensions (M, A, F, D, custom) — extend the instruction table / metadata (M/A/F/D/Q/Zicsr/Zifencei/R4 done; Zfh, Zawrs, Zihintntl remain `todo` vectors)
* [ ] Support batch-mode / file-mode: read a binary stream / ELF / hex dump and emit a disassembly listing (only `file <path>` line-oriented text is supported)
* [x] Support annotated / formatted output (for example immediate decimal + hex, registers as ABI name + x-name) (`--abi` / GUI setting switches ABI names, field table includes detail, `--json` structured output, manual links)
* [ ] Support a custom / plugin mechanism — when a user adds a new opcode / custom extension, only a table + metadata is required, without changing core decode/encode logic (a new format still requires `InstTypeFactory` and `InstFormat`/`InstLayout` changes)
* [x] Performance work — if high-speed decode is needed (for example as a simulator / JIT frontend) (done: `std::flat_map` ordered lookup, self-contained `makeLookupTable`, fewer `InstCatalog` allocations)

---


### Key design notes

* RISC-V instruction encoding is highly varied (different formats, many immediate packings / sign-extends, mixed 16-bit + 32-bit compressed instructions) — the current tree already goes beyond “RV32I 32-bit only”: RV32/64/128I, M/A/F/D/Q, C (16-bit) and R4 are supported together.
* Assembly-parser robustness — register names (x0/x1… / ABI names) plus spaces / separators / immediate formats vary widely and need error handling (`util::InputParse` `ClassifyInstInput` auto-detects hex/binary/assembly, `ParseInt` accepts dec/hex/bin/octal and signs, `Expected_u` unifies error reporting).
* Immediate sign-extend / bit-field extract / pack — easy to get wrong; wrap as utility functions (`InstLayout` union owns the bitfield view; each `*Type` `Parse()`/`Assembly()` owns packing and sign-extend).
* Mapping from metadata (instruction table) to code must stay flexible so extensions are easy (each format has its own `G_INST_TABLE` + unified `PACK_KEY`; `BiLookupTable` supports name↔key lookup; a new format still needs new `InstFormat`/`InstLayout` members and factory dispatch).

---

# [RVOS++]

> Current status summary (updated 2026-12-26)
>
> **Done**
> * Boot: picolibc link/startup (text/data/bss/stack/heap) + UART early print
> * S-mode Trap: direct-mode stvec entry (`trap_entry.S`), dispatch (exception/interrupt), `SetTickHandler()` / `SetExternalIrqHook()` hooks, stack-local trap context, per-hart reschedule flag, U-mode sscratch frame layout
> * Interrupt/Timer: SSTC `stimecmp` timer + `sstatus/sie` interrupt toggles (`csr::Manager`), typed CSR enums + single-instruction templates, nestable interrupt save/restore critical section
> * HAL/Interrupt: PLIC / APLIC / CLINT drivers (`namespace drv`), device-tree node tables (`DevTrees`/`NodeTable`), board contract (`Board.hh`), compile-time board selection (`-DRVOS_BOARD`)
> * HAL/Console: `dev::Console` singleton over a type-erased `Handle` backend, `LineDiscipline` (backspace/kill-line), variadic `Printk` with `HEX`/`DEC`; prompt `rvos++> ` only echoes, no command parser
> * HAL/Serial: `drv::NS16550A` UART driver (polled + interrupt-driven RX/TX with soft FIFO), `namespace mmio` register wrapper, deducing-this `dev::Char`/`dev::Serial` bases, `util::CircBuffer`, `ISingleton`
> * Kernel/Sched: kernel-thread scheduler (priority preemptive, same-priority round-robin, cooperative tasks), static TCB + stack pool with canary, O(1) ready-queue bitmap, wait queues, tick-driven sleep/wake, deferred reschedule at trap exit, context switch (`switch.S`, `task_trampoline` in `Task.cc`)
> * Build: `fmt`/`tidy` cover HAL/Arch/Kernel and test targets; kernel and tests share the boot contract (`RVOS_BOOT_OPENSBI`); artifact name is `RVOS++`
> * Tests: picolibc smoke, UART, trap sync, scheduler regression/load suites
>
> **Not started**
> * Memory management (heap/allocator, MMU/paging), synchronization primitives (lock/semaphore/mutex), soft timers, syscalls, U-mode processes, SMP, shell commands
>
> See `docs/Development.md` for feature and interface details.

---

## 1. Boot (startup and basic runtime)
---
### 1.1 Boot and link

* [x] Linker script splits text/data/bss/stack/heap (picolibc + `src/Arch/Linker/qemu-virt_rv.ld`)
* [x] Startup symbols (picolibc `_start`; the OpenSBI path uses `os_start.S` instead)
* [x] `.data` copy and `.bss` zeroing (done by picolibc startup; the OpenSBI path is done by `os_start.S`)

### 1.2 Boot code (assembly)

* [x] `_start`: disable interrupts, init sp (done by picolibc startup)
* [ ] Set mtvec to the trap entry (M-mode trap unused; only S-mode stvec so far)
* [x] Switch to C: call `main()` → `Kernel::Instance().Run()`
* [x] Init UART for early print (`dts::board::BindConsole()` / `Kernel::init()`)

### 1.3 Boot-stage self-check

* [x] Task-stack overflow detection (`TaskPool` canary `0xC0DEC0DE`; kernel stack still unprotected)
* [ ] Kernel log-system init (currently prints directly via UART/`dev::Console`; `subprj/inst/Logger` is a separate GUI subproject)

---

# 2. Memory Management

---

A minimal RTOS memory module is usually split into static and dynamic regions:

## 2.1 Static memory

* [x] Static pool for global TCBs / kernel objects (`TaskPool`: 16 static slots)
* [x] Kernel-stack allocator (one independent stack per task, 4KB each in `TaskPool`)

### 2.2 Dynamic memory (heap)

* [ ] Minimal malloc/free (for example first-fit)
* [ ] Kernel allocator: `kalloc()` / `kfree()`
* [ ] Dynamic TCB creation
* [ ] Heap bounds checking (magic, guard word)

### 2.3 Advanced (optional)

* [ ] TLSF (O(1) allocator)
* [ ] Multi-region heap
* [ ] Memory stats: free/used, fragmentation

---

## 3. Context switch

---

This is a core kernel capability:

### 3.1 Task Context definition

* [x] Save registers: ra, sp, gp, tp, t0-t6, s0-s11, a0-a7 (`sched::Context` saves callee-saved ra/sp/s0-s11; caller-saved registers are held by the trap frame)
* [x] Define a context_t struct (`sched::Context`, 112 bytes)
* [x] Initial context constructor for task start (stack frame) (`TaskPool` seeding + `task_trampoline` in `Task.cc`)

### 3.2 Context-switch implementation

* [x] Write `context_switch(old_sp, new_sp)` assembly (`arch_ctx_switch` in `src/Arch/Ctx/switch.S`)
* [x] Save/restore all callee-saved registers (ABI contract)
* [x] Switch the stack pointer
* [x] Resume from the new task's epc (fresh tasks resume at `task_trampoline`)

### 3.3 Soft-trigger mechanism

* [x] Add a `pend_schedule()` function (`RequestResched()` sets per-hart `reschedPending_`)
* [x] Trigger a context switch from trap (software interrupt) (`ReschedHook` runs at trap exit)

---

## 4. Multitasking (Task Management)

---

### 4.1 TCB (Task Control Block)

* [x] sp, priority, state, tick, list nodes (global `Task`; context is `sched::Context`)
* [x] Task entry + argument handling (`task_trampoline` → `task_on_return`)

### 4.2 Task create and manage API

* [x] `task_create()` (`Scheduler::Create`)
* [x] `task_delete()` (`Scheduler::Exit` + idle-loop reap)
* [x] `task_yield()` (`Scheduler::Yield`; `Sleep(0)` currently returns without yielding)
* [x] `task_sleep(ticks)` (`Scheduler::Sleep` / `OnTick` wake)
* [ ] `task_suspend()/resume()`

### 4.3 Ready/Delay queues

* [x] Multi-priority ready queues (bitmap) (`ReadyQueue`: 32 levels + bitmap, O(1))
* [x] Delay queue (decrement by tick) (implemented as a `wakeTick_` scan in `Scheduler::OnTick`; no dedicated delay queue)

---

## 5. Trap (exception handling)

---

### 5.1 Trap entry (assembly)

* [x] Save registers (`trap_entry.S`: caller-saved + gp/tp, direct-mode stvec)
* [ ] Switch to a kernel stack (if used)
* [x] Jump to the C trap handler (`s_trap_handler` → `SupervisorTrap::OnTrap()`)

### 5.2 Trap dispatch

* [x] Exception-type dispatch (`handleException()`: ecall/breakpoint resume, others panic)
* [x] Interrupt-type dispatch (`handleInterrupt()`: timer / software / external)
* [x] trap → scheduler path (timer/software) (`RequestResched` + `ReschedHook` at trap exit)

### 5.3 Exception handling

* [x] Illegal-instruction panic
* [x] load/store fault report (`panic()` prints scause/sepc/stval, then halts)
* [ ] Use ecall as the syscall entry (currently only `sepc += 4` then return; no syscall dispatch)

---

## 6. Interrupt

---

### 6.1 M-mode interrupt control

* [x] sie/sstatus API (`csr::Manager`: `EnableTimerInterrupt`/`DisableTimerInterrupt` etc., single-instruction `csrrs/csrrc`)
* [x] Global interrupt toggle (`csr::Manager::EnableInterrupts()/DisableInterrupts()`, sstatus.SIE)
* [ ] Interrupt priority (simple M-mode is enough)

### 6.2 IRQ framework

* [x] irq_register(irqno, handler) (`irq::Registry::Register` / `Request`, 1..95)
* [x] irq_enable / irq_disable (`irq::Registry::Enable`/`Disable`; UART still uses `EnableRxIRQ`)
* [x] Default handler (`irq::Registry::Handle` prints `unhandled irq=` for unregistered IRQs)

### 6.3 Peripheral interrupt support

* [x] UART RX/TX (`drv::NS16550A::HandleIRQ` → `Console::Intr`, soft TX FIFO drain)
* [x] PLIC support (`Drivers/Intc/Plic`, also `Aplic`/`Clint`; `dts::board::ActiveIntc`)

---

## 7. Timer

---

### 7.1 CLINT / MTIME

* [x] Read time (`csr::Manager::ReadTime()` / `csrr time`)
* [x] Write stimecmp (SSTC, not mtimecmp: `SetStimecmpIntervalTicks()`)
* [x] Set the system tick (`Timer::INTERVAL_TICKS`, commented as ~1s at 1MHz)

### 7.2 Tick module

* [x] tick++ (`Kernel::onTimerTick()` → `TickCount_`, registered via `SupervisorTrap::SetTickHandler`)
* [x] Wake delayed tasks (`Scheduler::OnTick` wakes expired `wakeTick_`)
* [x] Notify the scheduler (pend_schedule) (`Scheduler::ReschedHook` via `RequestResched`)

### 7.3 Advanced

* [ ] Tickless support (optional)

---

## 8. Preemptive multitasking (Preemptive Scheduling)

---

### 8.1 Tick-driven scheduling

* [x] Tick interrupt triggers scheduling (`Kernel::onTimerTick` → `Scheduler::OnTick`)
* [x] Current task time slice exhausted → yield (same-priority round-robin, `S_DEFAULT_SLICE`)
* [x] Highest-priority task runs immediately (strict priority, deferred reschedule at trap exit)

### 8.2 Priority scheduler

* [x] Bitmap lookup of the highest-priority task (`std::countr_zero` on the ready bitmap)
* [x] O(1) scheduling
* [x] Multi-queue structure (32 priority FIFO levels)

### 8.3 Interrupt nesting and scheduling

* [x] Check whether scheduling is needed on interrupt exit (`reschedPending_` checked at trap exit)
* [ ] Implement nested interrupt depth

---

## 9. Task synchronization and locks (Synchronization)

---

### 9.1 Mutex

* [ ] Basic mutual exclusion
* [ ] Priority inheritance (handle priority inversion)

### 9.2 Semaphore

* [ ] Binary semaphore
* [ ] Counting semaphore

### 9.3 Event Group / Flags

* [ ] Wait on an event set
* [ ] OR/AND wait modes

### 9.4 IPC

* [ ] Message queue
* [ ] Mailbox
* [ ] RingBuffer (lock-free / critical-section version)

---

## 10. Soft Timer

---

### 10.1 Timer Wheel structure

* [ ] Soft-timer list
* [ ] Tick-driven

### 10.2 API

* [ ] swtimer_create()
* [ ] start/stop/reset
* [ ] Callback mechanism

---

## 11. System calls (Syscall)

---

### 11.1 ecall framework

* [ ] Optional user mode (if implemented)
* [ ] M-mode provides the service

### 11.2 Common syscalls

* [ ] sys_yield
* [ ] sys_sleep
* [ ] sys_get_tick
* [ ] sys_mutex / sys_sem etc. (kernel abstractions)

### 11.3 Syscall number table

* [ ] syscall vector
* [ ] Argument-passing ABI (a0-a7)

---

## 12. Other extension modules (optional)

---

* Software watchdog
* [x] Device-driver HAL (`dev::Handle`/`dev::Console`/`drv::NS16550A`/`mmio`/PLIC/APLIC/CLINT/deducing-this `dev::Char`/`dev::Serial`, device-tree `NodeTable`)
* [ ] Shell command line (`rvos++> ` prompt and echo exist; no command parser yet)
* Dynamic task loading
* VFS filesystem
* SMP support (multi-core RISC-V)

---

1. Boot
2. Memory management
3. Context switch
4. Multitasking
5. Trap
6. Interrupt
7. Timer
8. Preemptive scheduling
9. Synchronization (locks/semaphores/queues)
10. Soft timers
11. System calls
12. Extension modules (as the project needs)

---

[rvcodec]: https://luplab.gitlab.io/rvcodecjs/

---

RVOS
├── Arch
│    ├── riscv
│    └── csr
│
├── MMIO
│    └── Register access
│
├── Bus
│    ├── PlatformBus
│    ├── PCI
│    ├── VirtIO
│    └── I2C/SPI
│
├── Device
│    ├── Device
│    ├── Driver
│    └── Resource
│
├── Drivers
│    ├── UART
│    ├── GPIO
│    ├── TIMER
│    ├── PLIC
│    ├── CLINT
│    └── VirtIO
│
└── Kernel
     ├── IRQ
     ├── Scheduler
     └── Memory

RVOS
├── docs/
│   ├── architecture/
│   ├── memory/
│   ├── scheduler/
│   ├── interrupt/
│   ├── boot/
│   └── TODO.md
│
├── scripts/
│   ├── qemu/
│   ├── gdb/
│   ├── build/
│   └── python/
│
├── cmake/
│
├── arch/
│   └── riscv/
│       ├── boot/
│       │   ├── start.S
│       │   ├── trap.S
│       │   └── switch.S
│       │
│       ├── csr/
│       │   ├── csr.hh
│       │   └── csr.cc
│       │
│       ├── trap/
│       │   ├── trap.cc
│       │   ├── trap_frame.hh
│       │   └── irq.cc
│       │
│       ├── mmu/
│       │   ├── sv39.cc
│       │   ├── page_table.hh
│       │   └── tlb.cc
│       │
│       └── linker/
│           ├── qemu-virt.ld
│           └── kernel.ld
│
├── hal/
│   ├── mmio/
│   │   ├── mmio.hh
│   │   └── barrier.hh
│   │
│   ├── device/
│   │   ├── device.hh
│   │   ├── driver.hh
│   │   ├── resource.hh
│   │   └── manager.hh
│   │
│   ├── bus/
│   │   ├── platform/
│   │   ├── virtio/
│   │   ├── pci/
│   │   ├── spi/
│   │   └── i2c/
│   │
│   └── drivers/
│       ├── serial/
│       │   └── ns16550/
│       │       ├── uart.hh
│       │       └── uart.cc
│       │
│       ├── interrupt/
│       │   ├── plic/
│       │   └── clint/
│       │
│       ├── timer/
│       │
│       ├── gpio/
│       │
│       └── virtio/
│
├── kernel/
│   ├── init/
│   │   └── kernel_init.cc
│   │
│   ├── memory/
│   │   ├── page_allocator.cc
│   │   ├── kmalloc.cc
│   │   ├── slab.cc
│   │   └── heap.cc
│   │
│   ├── sched/
│   │   ├── scheduler.cc
│   │   ├── task.cc
│   │   └── context.cc
│   │
│   ├── irq/
│   │   ├── irq.cc
│   │   └── irq_domain.cc
│   │
│   ├── syscall/
│   │
│   └── panic/
│
├── lib/
│   ├── c/
│   ├── cpp/
│   ├── string/
│   ├── format/
│   └── container/
│
├── runtime/
│   ├── crt/
│   ├── init/
│   ├── syscalls/
│   └── picolibc/
│
├── platform/
│   └── qemu-virt/
│       ├── board.hh
│       ├── memory_map.hh
│       ├── platform.cc
│       └── config.hh
│
├── user/
│
├── tests/
│   ├── hal/
│   ├── kernel/
│   ├── memory/
│   ├── sched/
│   └── stl/
│
└── third_party/
