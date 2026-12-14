# RVOS Development Documentation

> For the current codebase (C++23 / RISC-V / picolibc). Updated: 2026-12-21
> Companion docs: `docs/TODO.MD` (roadmap & progress), `docs/Naming_conventions.md` (naming conventions)
> Repository: https://github.com/BaiLei27/RVOS

---

## 1. Project Overview

RVOS is a minimal operating system for RISC-V (QEMU virt), written in modern C++ (C++23) and running bare-metal.

| Item | Value |
| ---- | ----- |
| Language | C++23 (`CMAKE_CXX_STANDARD 23`), assembly `.S` |
| Target | `riscv64`, `-march=rv64gc -mabi=lp64d -mcmodel=medany` |
| Runtime | picolibc (`picolibcpp.specs` provides `_start` and the C library) |
| Virtual platform | QEMU `virt`, 1 CPU (`-smp 1`), DDR @ `0x80000000` |
| Build | CMake >= 3.20 + Ninja/Make + RISC-V bare-metal toolchain >= 12.0 |
| Board selection | compile-time `-DRVOS_BOARD=qemu/Virt` (default) or `qemu/SifiveU` |

Source layout (actual directories):

```
inc/
  Arch/CSR/CSRManager.hh        S-mode CSR access singleton (typed CSR enum + templates)
  Arch/Trap/Trap.hh             S-mode trap dispatch (per-hart pool)
  Arch/Trap/TrapFrame.hh        GpFrame / HartScratch layouts for trap entry
  HAL/Device/DevHandle.hpp      type-erased device port (concept-driven thunks)
  HAL/Device/DevCRTP.hpp        Char CRTP helper + Serial IRQ base
  HAL/Device/Console.hpp        system console + LineDiscipline + Printk
  HAL/Drivers/Intc/             Plic.hh / Aplic.hh / Clint.hh (external IRQ chips)
  HAL/Drivers/Serial/           NS16550A.hh / ISerial.hh (legacy) / UartConfig.hh
  HAL/MMIO/MMIO.hpp             register read/write wrapper (MMIO / PMMIO)
  HAL/Bus/IBus.hh               (skeleton, unused)
  Kernel/Kernel.hh              kernel singleton
  Platform/Board.hh             board bring-up contract (board-independent)
  Platform/DevTrees.hh          device-tree node model + NodeTable<Id,N>
  Platform/qemu/Virt.hh         QEMU virt node table
  Platform/qemu/SifiveU.hh      QEMU sifive_u node table (alt board)
  Util/ISingleton.hpp           CRTP singleton base
  Util/CircBuffer.hpp           fixed-capacity ring buffer
  Util/Concepts/DevCep.hh       device capability concepts
  Util/Concepts/BusCep.hh       bus concept (unused)
src/
  Arch/CSR/CSRManager.cc
  Arch/Trap/Trap.cc, trap_entry.S
  Arch/Boot/asm_start.S, os_start.S   (startup; OpenSBI path uses os_start.S)
  HAL/Device/Console.cc
  HAL/Drivers/Intc/Plic.cc, Aplic.cc, Clint.cc
  HAL/Drivers/Serial/ns16550A.cc
  HAL/Platform/DevTrees.cc
  HAL/Platform/qemu/Virt.cc, SifiveU.cc
  Kernel/Kernel.cc, Init/init.cc
tests/
  arch/trap/TrapSync.cc         S-mode synchronous exception tests
  hal/drv/uart0.cc              NS16550A integration tests
  inc/Checks.hpp                tst::Checks helper
  picolibc/                     toolchain smoke tests (hw.c / hw.cc / uart.cc)
```

---

## 2. Build & Run

```shell
Arch=$(uname -m)
cmake -B build-${Arch} -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build-${Arch} -v
```

Options:

- `-DenableTests=ON` — build the bare-metal integration tests (`tests/`, needs an RV64 toolchain; run with `ctest`).
- `-DRVOS_BOARD=qemu/SifiveU` — select the alternate board (default `qemu/Virt`).
- `-DRVOS_BOOT_OPENSBI=ON` — boot as an OpenSBI payload (S-mode entry) instead of `-bios none` (M→S `mret`).

Outputs: `build-${Arch}/src/Kernel/RVOS` (kernel image) + `RVOS.map` (linker map).

Run on QEMU:

```shell
qemu-system-riscv64 -M virt -m 1G -nographic -smp 1 -bios none -kernel build-*/src/Kernel/RVOS
# or via cmake target
cmake --build build-${Arch} -t run-RVOS
```

Debug: `cmake --build build-${Arch} -t dbg-RVOS` (starts `-s -S` + gdb remote `:1234`).

Code checks (optional, needs `clang-format` / `clang-tidy`):

```shell
cmake --build build-${Arch} -t fmt     # clang-format over HAL/Arch/Kernel/tests sources
cmake --build build-${Arch} -t tidy    # clang-tidy
```

`fmt` collects the `SOURCES` of every target that calls `SetupCodeChecks()` (HAL, Arch, Kernel) plus every `AddRISCVTst()` test target. Alt-board sources (`SifiveU`) are listed under a non-building `HALAltBoards` custom target so they are formatted even when not compiled.

---

## 3. Boot Flow

```
picolibc `_start` (M-mode: disable interrupts, init sp, copy .data, zero .bss)
  └─> main()                         src/Kernel/Init/init.cc
        └─> Kernel::Instance().Run() src/Kernel/Kernel.cc
              │ 1. init(): boardInit() -> BindIntc() + BindConsole() -> Printk banner
              │ 2. SupervisorTrap::SetTickHandler(onTimerTick)
              │ 3. SupervisorTrap::SetIRQHandler(Uart0().IRQ(), onUartIRQ)
              │ 4. SupervisorTrap::Init()          // stvec = s_trap_vector_base, sscratch = 0
              │ 5. CSRManager::StartSupervisorMode(supervisorMain)
              │       M-mode: MPP=S, MEPC=entry, paging off (SATP=0),
              │       delegate medeleg/mideleg=ALL, SIE(SEIE|STIE),
              │       PMP all physical memory, SSTC timer (stimecmp), tp=hartid
              │       └─> mret into S-mode
              └─> S-mode supervisorMain()
                    ActiveIntc().InitHart(hart) + Enable(hart, uart irq)
                    Uart0().EnableRxIRQ()
                    EnableInterrupts()           // sstatus.SIE = 1
                    print banner + prompt, for(;;) wfi
```

Key points:

- **M-mode runs only once for the transition** (`-bios none` path): PMP/delegation/timer setup is centralized in `StartSupervisorMode()`; under `-bios default` the kernel is already in S-mode and `StartSupervisorMode()` just calls the entry.
- **The trap vector must be installed before enabling interrupts**: `SupervisorTrap::Init()` runs before `EnableInterrupts()`.
- **Console is bound before UART Init**: `BindConsole()` binds the driver first, so a fault during init still prints through `panic()`.
- **The timer interrupt drives the tick**: `initializeTimer()` sets `stimecmp = time + INTERVAL_TICKS` in M-mode; after entering S-mode with interrupts enabled, a trap fires every period.
- **UART RX is interrupt-driven**: the PLIC/APLIC claims the UART IRQ, `SupervisorTrap` dispatches it to `Kernel::onUartIRQ()` → `Uart0().HandleIRQ()` → `Console::Intr()`.

---

## 4. Modules & Interfaces

### 4.1 Kernel (`inc/Kernel/Kernel.hh`, `src/Kernel/Kernel.cc`)

Singleton (`ISingleton<Kernel>`). Members: `TickCount_`, `Ready_`.

| Interface | Description |
| ---- | ---- |
| `int Run()` | Entry: `init()` -> register tick/IRQ hooks -> install trap vector -> `StartSupervisorMode` (never returns) |
| `static void supervisorMain()` | S-mode entry: init/ENABLE intc + UART RX IRQ, print banner, `wfi` idle loop |
| `static void onTimerTick() noexcept` | Timer tick callback: `TickCount_++` |
| `static void onUartIRQ() noexcept` | UART RX IRQ callback: `Uart0().HandleIRQ()` |

### 4.2 Arch/CSR — `arch::csr::Manager` (`inc/Arch/CSR/CSRManager.hh`)

Singleton (`ISingleton<Manager>`), wraps S/M/U CSR access. CSR constants are typed enums (`UReg` / `SReg` / `MReg`) constrained by `xCSR`; reads/writes are single-instruction templates.

**Public interface**

| Interface | Description |
| ---- | ---- |
| `template<xCSR C> uint64_t Read()` / `void Write(uint64_t)` | Typed CSR read/write |
| `template<xCSR C> void SetBits(uint64_t)` / `ClearBits(uint64_t)` | `csrrs` / `csrrc` |
| `ReadSStatus/ReadSEpc/ReadSCause/ReadSTval/ReadTime()` | Read the corresponding S-mode CSR |
| `static uint64_t MHartId()` | Hart id from `tp` (do not `csrr mhartid` from S-mode) |
| `WriteSStatus/WriteSEpc/WriteSTvec/WriteSScratch(uint64_t)` | Write S-mode CSR |
| `void SetStimecmpIntervalTicks()` | `stimecmp = time + INTERVAL_TICKS` (SSTC periodic timer) |
| `static bool IsFromSupervisorMode/IsFromUserMode(uint64_t sstatus)` | Trap origin from SPP bit |
| `static uint64_t CPUid()` | Read `tp` to get the current hartid |
| `void EnableInterrupts()/DisableInterrupts()` | Global S-mode interrupt toggle (sstatus.SIE) |
| `void EnableTimerInterrupt()/DisableTimerInterrupt()` | S-mode timer interrupt toggle (sie.STIE) |
| `[[noreturn]] void StartSupervisorMode(void (*pEntry)())` | M→S transition (or direct call under OpenSBI) |

**Private templates**: `Read<C>` / `Write<C>` / `SetBits<C>` / `ClearBits<C>` (single `csrr`/`csrw`/`csrrs`/`csrrc`). To access a new CSR, add it to the matching enum and call the template — no runtime switch.

**Key enums**: `UReg` (CYCLE…INSTRETH), `SReg` (SSTATUS…STIMECMP), `MReg` (MSTATUS…PMPADDR0), `MStatusMPP`, `SStatus`, `SIe`, `SAtp`, `MEdeleg`, `MIdeleg`, `MEnvcfg`, `MCounteren`, `Timer` (`INTERVAL_TICKS=1'000'000`), `PMP`.

### 4.3 Arch/Trap — `arch::trap::SupervisorTrap` (`inc/Arch/Trap/Trap.hh`, `src/Arch/Trap/Trap.cc`)

S-mode trap dispatch, **per-hart instance pool** (up to `G_MAX_HARTS=8`), selected via `tp`/`CPUid()`. Each instance holds the trap context: `SCause_` (union, bit63 = interrupt flag), `Epc_`, `SStatus_`, `STval_`, `HartId_`.

**Public interface**

| Interface | Description |
| ---- | ---- |
| `static SupervisorTrap &Current() noexcept` | Instance for the current hart |
| `static SupervisorTrap &ForHart(uint64_t hartId)` | Instance for a given hart (clamped to 0) |
| `void OnTrap()` | C-level trap entry (called by `s_trap_handler`), dispatches interrupt/exception, writes back sepc only when changed |
| `static void Init()` | Install stvec (direct mode, points to `s_trap_vector_base` in `trap_entry.S`) and clear sscratch |
| `static void ClearScratch()` / `static void ArmUserScratch(HartScratch&)` | sscratch protocol for U-mode (0 in S-mode, `&HartScratch` in U-mode) |
| `static void SetTickHandler(void (*)() noexcept)` | Register the timer tick callback |
| `static void SetIRQHandler(uint16_t irq, void (*)() noexcept)` | Register an external IRQ handler (0..31) |
| `static std::string_view ExceptionName(uint64_t)` / `InterruptName(uint64_t)` | Code → name |

**Enums**: `SyncException` (INST_ADDR_MISALIGNED…HARDWARE_ERROR), `InterruptCause` (SUPERVISOR_SOFTWARE/TIMER/EXTERNAL, COUNTER_OVERFLOW).

**Trap assembly entry** (`src/Arch/Trap/trap_entry.S`, direct-mode stvec):
saves caller-saved regs (`ra/gp/tp/t0-t6/a0-a7`) into a `GpFrame` -> `call s_trap_handler` -> restore -> `sret`. U-mode entries use the `sscratch` swap and land in `s_trap_from_user` (placeholder panic until a process frame path exists). Layouts are in `TrapFrame.hh` (`GpFrame`, `HartScratch`).

**Exception/interrupt semantics**:
- Interrupts: TIMER -> `SetStimecmpIntervalTicks()` + tick callback; EXTERNAL -> `handleExternal()` (claim from `ActiveIntc()`, dispatch `g_irqHandlers[irq]`, complete); SOFTWARE / COUNTER_OVERFLOW -> print.
- Exceptions: BREAKPOINT / ECALL (S/U) -> `Epc_ += 4` (resume); all others -> `panic()` (prints scause/sepc/stval, then `wfi` loop).

### 4.4 HAL/Device (`inc/HAL/Device/`)

**`dev::Handle` (`DevHandle.hpp`)** — type-erased device port. Constructed via `Handle(D &impl)` which generates function-pointer thunks driven by `cep::*` concepts. Exposes only the capabilities the wrapped object has.

| Interface | Description |
| ---- | ---- |
| `int Init()/void Deinit()` | Lifecycle |
| `std::string_view Name()` | Device name |
| `std::optional<uint8_t> ReadChar()/int PutChar(uint8_t)` | Character stream |
| `int SetConfig(const drv::uart::Config&)/int Config(drv::uart::Config&)` | Serial config |
| `bool IsCharDevice()/IsSerialDevice()` | Capability query |
| `explicit operator bool()` | Validity |

**`dev::Console` (`Console.hpp`)** — system console singleton (`ISingleton<Console>`, also a `Char`). Holds a `Handle Backing_` (the board UART), a `LineDiscipline`, and a prompt. Kernel/trap output goes here, never to a concrete UART IP.

| Interface | Description |
| ---- | ---- |
| `template<D> void Bind(D&)` | Bind a lifecycle + char device (usually the board UART) |
| `bool HasBound() const` | Backend bound? |
| `void SetPrompt(std::string_view)` | Prompt shown now and after each input line |
| `void Intr(uint8_t raw)` | UART RX IRQ path: CR→LF, edit, echo |
| `int PutChar(uint8_t) const` / `std::optional<uint8_t> ReadChar()` | Char I/O |
| `template<Args...> int Printk(Args&&...) const` | Variadic formatted print (returns bytes written, or -1) |

Format helpers: `HEX(v)` / `DEC(v)` pick the numeric base; plain integers print decimal. `LineDiscipline` does backspace / Ctrl+U kill-line editing over a `util::CircBuffer`.

**`Serial` (`DevCRTP.hpp`)** — UART-class IRQ base (`Char` + virtual IRQ surface). `Serial&` is used only by board/kernel IRQ wiring without naming the UART IP. `Char` provides `Puts(this Self&&, string_view)` via deducing-this.

| `Serial` interface | Description |
| ---- | ---- |
| `virtual uint16_t IRQ() const` | IRQ line |
| `virtual void EnableRxIRQ()/EnableTxIRQ()/DisableIRQ()` | IRQ control |
| `virtual void HandleIRQ()` | IRQ handler (driver-specific) |

**Concepts (`inc/Util/Concepts/DevCep.hh`)**: `DeviceLifecycle` (`Init/Deinit/Name`), `CharReadable` (`ReadChar`), `CharWritable` (`PutChar`), `CharDevice`, `SerialConfigurable` (`SetConfig`/`Config`), `SerialDevice`, `BlockDevice`. `BusCep.hh`: `hal::concepts::Bus`.

### 4.5 HAL/Drivers/Serial — NS16550A (`inc/HAL/Drivers/Serial/ns16550A.hh`)

`class NS16550A final : public Serial`, a 16550A UART driver based on the `MMIO<uint8_t>` register block `ns16x50::Regs` (rthrDll_/ierDlm_/iirFcr_/lcr_/mcr_/lsr_/msr_/scr_). Uses a `util::CircBuffer<uint8_t,64>` software TX FIFO on top of the 16-byte hardware FIFO.

| Interface | Description |
| ---- | ---- |
| `NS16550A(uintptr_t base, uint16_t irq)` / `(base, irq, uint32_t clockHz)` | Construct (with clock frequency) |
| `int Init()/void Deinit()` | Init/close (idempotent) |
| `static std::string_view Name()` | Device name |
| `ns16x50::Regs *Regs() const` | Raw register access |
| `std::optional<uint8_t> ReadChar()/int PutChar(uint8_t)` | Char read/write |
| `int SetConfig(const drv::uart::Config&)/int Config(drv::uart::Config&) const` | Baud/data-bits/parity config |
| `void EnableRxIRQ()/EnableTxIRQ()/DisableIRQ()/HandleIRQ() override` | IRQ surface (RX: push to console; TX: drain soft FIFO) |

Satisfies `static_assert(cep::SerialDevice<NS16550A>)`.

**Config structs (`UartConfig.hh`)**: `drv::uart::Config{baudRate_, dataBits_, stopBits_, parity_, flowControl_}`; `drv::hw::Config{cfg_, base_, irq_, clockHz_}`.

### 4.6 HAL/Drivers/Intc (`inc/HAL/Drivers/Intc/`)

External interrupt controllers, each constructed from a `dts::Node`.

| Class | Interface (common) | Notes |
| ---- | ---- | ---- |
| `Plic` (`Plic.hh`) | `Init/Deinit`, `static Name()`, `InitHart(hart)`, `Enable(hart, irq, priority=1)`, `Disable(hart, irq)`, `Claim(hart)`, `Complete(hart, irq)`, `MaxIRQ()` | RISC-V PLIC (QEMU virt) |
| `Aplic` (`Aplic.hh`) | same shape as `Plic` | RISC-V AIA APLIC (`-machine virt,aia=aplic`) |
| `Clint` (`Clint.hh`) | `Init/Deinit`, `static Name()`, `ReadMtime()`, `WriteMtimecmp(hart, value)`, `SetMsip(hart, pending)` | M-mode timer/software interrupts |

`dts::board::ActiveIntc()` returns the board-selected chip (PLIC for both current boards).

### 4.7 HAL/MMIO (`inc/HAL/MMIO/MMIO.hpp`)

Register wrapper: `MMIO<T>` (value member, used inside a register-block object) and `PMMIO<T>` (constructed from an address).

| Interface | Description |
| ---- | ---- |
| `T Read()/void Write(T)` | Read/write (volatile, cannot be optimized away) |
| `void SetBits(T)/ClearBits(T)/ToggleBits(T)` | Bit operations |
| `void Set(pos)/Reset(pos)` | Set/clear a single bit |
| `operator=(T)` / `operator T()` | Assignment/read sugar |
| `Addr()` | Underlying address/value pointer |

### 4.8 Platform (`inc/Platform/`)

- **`Board.hh`** — board bring-up contract (`dts::board`): `Nodes()`, `Uart0()`/`Plic0()`/`Aplic0()`/`Clint0()` (lazy accessors), `ActiveIntc()`, `BindIntc()`, `BindConsole()`. Upper layers never name a concrete UART IP.
- **`DevTrees.hh`** — `dts::Node{name_, compatible_, base_, size_, clockHz_, irq_}` and `NodeTable<Id,N>` with `GET/BASE/SIZE/IRQ/CLOCK/ALL`; `Find()` / `FindByCompatible()`.
- **`qemu/Virt.hh`** — `dts::qemu::virt::G_NODES` (`NodeId`: UART0/VIRTIO/CLINT/PLIC/APLIC_S). UART0 @ `0x10000000`, IRQ 10, clock 1843200.
- **`qemu/SifiveU.hh`** — `dts::sifive::u::G_NODES` (`NodeId`: UART0/UART1/CLINT/PLIC).

Board selection is a compile-time decision (`RVOS_BOARD`); each board supplies `Platform/<board>.{hh,cc}` implementing the `dts::board` contract.

### 4.9 Util (`inc/Util/`)

- **`ISingleton<T>` (`ISingleton.hpp`)** — CRTP singleton base. Derive: `class Foo : public ISingleton<Foo>`; construct with `explicit Foo(Access a) : ISingleton<Foo>(a) {}` (or `using ISingleton<Foo>::ISingleton;`). `Instance()` returns the unique instance; copy/move are deleted. **Note: only for truly unique global singletons, not per-hart instance pools (e.g. `SupervisorTrap`).**
- **`CircBuffer<T,N>` (`CircBuffer.hpp`)** — fixed-capacity ring buffer with inline storage (no dynamic allocation). `Push`/`Pop`/`PopBack`/`Clear`/`Front`/`IsEmpty`/`Full`/`Size`/`Space`. Logically-removed elements do not run destructors — prefer trivial types.

### 4.10 Tests

| Target/file | Content |
| ---- | ---- |
| `tests/arch/trap/TrapSync.cc` | S-mode synchronous exception tests (store/load fault, misaligned, illegal inst, breakpoint, ecall), entered via `StartSupervisorMode` |
| `tests/hal/drv/uart0.cc` | NS16550A integration tests (Init/Name/IRQ/IO/config/LCR/MCR/Deinit) |
| `tests/inc/Checks.hpp` | `tst::Checks`: `Check(cond, msg)` / formatted `Check` / `Report` / `Exit` |
| `tests/picolibc/` | Toolchain smoke tests (`hw.c` / `hw.cc` / `uart.cc`); early UART print |

Tests are added with `AddRISCVTst()` (see `tests/cmake/RISCV_XLEN.cmake`), which builds an executable, runs it under QEMU via `ctest`, and registers it for `fmt`.

---

## 5. Key Runtime Flows

### 5.1 Timer tick flow

```
SSTC timer expires (sie.STIE=1 and sstatus.SIE=1)
  └─> stvec -> trap_entry.S (save context; SIE already cleared by hardware)
        └─> s_trap_handler (extern "C")
              └─> SupervisorTrap::Current().OnTrap()
                    ├─ read scause/sepc/stval/sstatus
                    ├─ handleInterrupt(SUPERVISOR_TIMER)
                    │     ├─ CSRManager::SetStimecmpIntervalTicks()   // re-arm next period
                    │     └─ g_tickHandler() -> Kernel::onTimerTick()  // TickCount_++
                    └─ sepc unchanged, no write-back
  └─> sret (hardware restores SIE) -> back to wfi
```

### 5.2 External (UART RX) interrupt flow

```
UART raises RX IRQ -> PLIC pending
  └─> trap_entry.S -> s_trap_handler -> OnTrap()
        └─> handleInterrupt(SUPERVISOR_EXTERNAL) -> handleExternal()
              ├─ intc.Claim(hart) -> IRQ number
              ├─ g_irqHandlers[IRQ]()  -> Kernel::onUartIRQ() -> Uart0().HandleIRQ()
              │       └─ ReadChar loop -> Console::Intr() (CR→LF, edit, echo)
              └─ intc.Complete(hart, IRQ)
```

### 5.3 Synchronous exception flow

```
ecall/ebreak/illegal inst ... -> trap_entry.S -> s_trap_handler -> OnTrap()
  └─> handleException()
        ├─ BREAKPOINT / ECALL (S/U) -> sepc += 4 -> write back sepc -> sret to continue
        └─ others -> panic() (print scause/sepc/stval, then wfi loop)
```

---

## 6. Coding Conventions

- Follow `docs/Naming_conventions.md` for names, types, member suffixes, comments (classes UpCamelCase, members `Xxx_`, constants `UPPER_CASE`, pointer prefix `p`, bool prefix `Is/Has/Can/En`, etc.).
- Prefer modern constructs in new code: concept constraints, `std::bit_cast`/`std::to_underlying`, deducing-this (P0847), `ISingleton` for singletons.
- Headers `.hh`/`.hpp`, implementations `.cc`; RISC-V inline assembly is confined to the CSR/MMIO wrappers and trap entry.
- Include roots are `inc`, `inc/HAL`, `inc/Arch`; Util headers are reached as `"Util/..."` from the `inc` root (no `inc/Util` include root).
- Run `cmake --build <builddir> -t fmt` before committing; `fmt` covers HAL/Arch/Kernel and the test targets.

---

## 7. Known Limitations & Next Steps

- No task/scheduler: a `wfi` idle loop with tick counting; no context switch, ready queue, synchronization primitives, soft timers, or syscalls yet.
- U-mode trap path is a placeholder (`s_trap_from_user` panics); no user processes.
- Only the UART RX IRQ is wired through the interrupt controller; no generic IRQ registration framework beyond `SetIRQHandler`.
- No dynamic memory allocator (only stack/heap regions from the linker script).
- Legacy virtual interfaces (`ISerial`, `IBus`) and `BusCep.hh` remain as unused skeletons; `ISerial.hh` includes a non-existent `Device/IChar.hh` and is dead code pending removal.
- `src/Arch/Boot/os_start.S` is only used under `-DRVOS_BOOT_OPENSBI`; the default `-bios none` path uses picolibc `_start`.
- Multi-hart notes: `SupervisorTrap` is a per-hart instance pool, but the tick/IRQ callbacks are module-level globals (valid for single-core).
