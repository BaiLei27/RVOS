
# [INST]

> Current status summary (updated 2026-12-24) — subproject `subprj/inst` (RVINST v0.9.3)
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

### 0. 项目初始化／基础设施

* [x] 定义代码结构，大致目录 — 实际为 `inc/` + `src/` 分层的 `Core` / `Cli` / `Gui` / `ISA` / `Util`，`tests/` 回归测试，`Logger` 与 `cmake` 作为 git submodule

---

### 1. ISA 描述 / 元数据模块

* [x] 定义一种数据结构，用于描述一种指令格式（R-type, I-type, S-type, B-type, U-type, J-type, 还有 compressed C-type 如果将来支持） (`InstFormat`, `InstLayout` union, `RShape`/`CShape`/`IImmShape`, `GetInstFields`/`GetRInstFields`/`GetCInstFields`/`GetIInstFields`)
* [x] 定义一种数据结构，用于描述每条指令的 opcode/funct3/funct7/funct2/etc，以及它所属的格式、操作数类型（rd, rs1, rs2, imm, …） (`InstInfo` + `PACK_KEY`，按格式分表 `RType`/`R4Type`/`IType`/`SType`/`BType`/`UType`/`JType`/`CType::G_INST_TABLE`，`InstFormatView` 维护操作数/字段标签)
* [x] 准备一个“指令表”（instruction table / opcode database）：把 base ISA（例如 RV32I）里所有 instruction 的元数据写入 (RV32I/RV64I/RV128I 覆盖 R/I/S/B/U/J 表)
* [x] （可选）支持扩展 ISA：定义机制容易添加新的 instruction（例如 M, A, F, D, C, custom） (M/A/F/D/Q/C/Zicsr/Zifencei + R4 已加入；`InstTypeFactory` 按 opcode 分派格式)

---

### 2. Binary → Decode → Internal Representation（Decoder）模块

* [x] 定义一个 Internal Representation（IR）结构 — 包含： mnemonic（名称）、operand fields（rd, rs1, rs2, imm, …）、ISA variant／extension、原始 binary / bit-fields 信息 (`Instruction` + `IBaseInstType` 子类：`InstAssembly_`, `InstBitsField_`, `Layout_`, `XLEN_`, `Key_`, `Name()`, `Manual()`)
* [x] 实现 bit-field 提取工具（mask + shift + sign-extend immediate） (`InstLayout` bitfield 视图 + `SetBitsField`；immediate 拼接在各 `*Type::Parse()/Assembly()` 内完成)
* [x] 根据 instruction table，实现 decode flow：从原始 32-bit（或 16-bit for compressed） binary → 确定 opcode → 匹配对应 entry → 提取 fields → 填充 IR (`Instruction(uint32_t)` → `InstTypeFactory::CreateType` → `BiLookupTable` 键查找 → `Parse()`/`Decode()`)
* [x] 对于无法 decode 的 binary，返回 “invalid / unknown / unsupported” 状态 (`util::Expected_u` + `Error`，未知编码落到 `unimp` / `InstFormat::UNKNOWN`)

---

### 3. Assembly Parser + Encoder 模块

* [x] 实现一个简单 assembly parser（tokenizer + parser）：识别 mnemonic、寄存器名（x0, x1... 或 ABI 名称）、立即数（decimal / hex / signed / unsigned）、逗号／括号等分隔符 (`util::InputParse`: `ClassifyInstInput`, `ParseInt`, `ParseMemOperand`, `TrimAsciiWs`; 各 `*Type::Parse()` 解析操作数)
* [x] 将 parsed assembly 转换为同样的 Internal Representation（IR）结构 — 验证 operand 数量、operand 类型是否与 instruction definition 匹配 (`IBaseInstType` + `InstAssembly_`/`InstBitsField_`)
* [x] 从 IR 生成 binary — 对 fields 进行 encode：rd／rs1／rs2 → bit-positions, immediate → proper sign-extend + encoding, funct3/funct7/opcode bits → 写入 (`IBaseInstType::Assembly()` 返回 `InstLayout`，`operator uint32_t()`)
* [x] 对于不合法／不支持的 assembly，报错 (`util::Error` / `Expected_u`，CLI 输出错误并返回非零)

---

### 4. 输出 / 格式化 / 用户接口

* [x] 为 IR → assembly（string）的 “pretty-print” 函数，以标准 RISC-V 汇编格式输出 (`Disassembly_` / `operator std::string()`，`OutputFormatter`)
* [x] 为 binary → hex / binary 字符串的输出函数（例如 `0x...`, `0b...`） (`Instruction::HexStr()` / `BinStr()`, `std::bitset<32>`)
* [x] 提供命令行接口（CLI） — 支持：给定 hex/bin → 输出 assembly；给定 assembly → 输出 hex/bin；批量处理文件／stdin／stdout (`cli::CliApp` / `Commands`: `decode`/`encode`/`repl`/`file`/`reg`/`list`，`--abi`/`--json`/`--save-history`；`file` 为逐行文本，非 ELF/二进制流)
* [x] （可选）提供库接口（API）：使得 decoder/encoder 能被别的程序调用 (共享库 `libRVINST_backend`，CLI 与 GUI 均链接)

---

### 5. 测试 / 验证 / 回归

* [x] 编写单元测试：对每种 format（R/I/S/B/U/J）都至少一个 instruction，测试 decode → encode → decode round-trip 是否一致 (`insts_suite` 驱动 CLI 跑 `tests/inst_sets.txt`，含 R/I/S/B/U/J/C/R4 的 decode 与 encode 双向向量；无独立 Core 单元测试可执行文件)
* [ ] 测试边缘情况：immediate 最大／最小值、负立即数、寄存器边界（x0, x31）、非法 binary／非法 assembly／unsupported instruction → 是否正确报错／处理 (向量表已散布边界立即数；非法输入与错误路径尚未覆盖)
* [ ] （可选）使用已知的 RISC-V 测试用例／指令集测试集（如果有的话）做系统测试

---

### 6. 扩展功能（可选 / 后期）

* [x] 支持压缩指令集（C-extension，16-bit instructions） (RV32C/RV64C，`CType` + 9 种 `CShape`)
* [x] 支持更多 ISA 扩展（M, A, F, D, custom） — 需要扩充 instruction table / metadata (M/A/F/D/Q/Zicsr/Zifencei/R4 已完成；Zfh、Zawrs、Zihintntl 仍为 `todo` 向量)
* [ ] 支持 batch-mode / file-mode：读入一个二进制流／ELF／hex dump，输出 disassembly listing (仅支持 `file <path>` 逐行文本)
* [x] 支持带注释的输出／格式化（例如 immediate 的十进制 + hex，寄存器用 ABI 名称 + x-name 双写） (`--abi`/GUI 设置切换 ABI 名，字段表含 detail，`--json` 结构化输出，manual 链接)
* [ ] 支持自定义／插件机制 —— 用户自己添加新 opcode / custom extension 时，只需给表 + metadata，无需改 core decode/encode 逻辑 (新增格式仍需改 `InstTypeFactory` 与 `InstFormat`/`InstLayout`)
* [x] 性能优化 —— 若需要高速 decode（比如作为仿真／JIT 前端） (已做：`std::flat_map` 排序查表、`makeLookupTable` 自包含、削减 `InstCatalog` 分配)

---


### 关键设计

* RISC-V 指令 encoding 非常多样（不同格式, immediate 各种拼接／sign-extend, compressed instructions 16-bit + 32-bit 混合） — 现状已超出“仅 RV32I 32-bit”：同时支持 RV32/64/128I、M/A/F/D/Q、C（16-bit）与 R4。
* assembly parser 的鲁棒性 — 注册名字 (x0/x1… / ABI 名称) + 空格 / 分隔符 /立即数格式多样，需要做好 error handling (`util::InputParse` 的 `ClassifyInstInput` 自动识别 hex/binary/assembly，`ParseInt` 支持 dec/hex/bin/octal 与符号，`Expected_u` 统一报错)。
* immediate 的 sign-extend／bit-field抽取／拼装 — 容易出错，建议封装为 utility 函数 (`InstLayout` union 负责位域视图，各 `*Type` 的 `Parse()`/`Assembly()` 负责拼接与符号扩展)。
* 从元数据 (instruction table) 到 code 的 mapping 要设计得灵活，使扩展容易 (每格式独立 `G_INST_TABLE` + `PACK_KEY` 统一键，`BiLookupTable` 支持 name↔key 双向查找；新格式需新增 `InstFormat`/`InstLayout` 成员与工厂分派)。

---

# [RVOS++]

> Current status summary (updated 2026-12-24)
>
> **Done**
> * Boot: picolibc link/startup (text/data/bss/stack/heap) + UART early print
> * S-mode Trap: direct-mode stvec entry (`trap_entry.S`), dispatch (exception/interrupt), `SetTickHandler()` / `SetIRQHandler()` hooks, stack-local trap context, per-hart reschedule flag, U-mode sscratch frame layout
> * Interrupt/Timer: SSTC `stimecmp` timer + `sstatus/sie` interrupt toggles (`CSRManager`), typed CSR enums + single-instruction templates, nestable interrupt save/restore critical section
> * HAL/Interrupt: PLIC / APLIC / CLINT drivers, device-tree node tables (`DevTrees`/`NodeTable`), board contract (`Board.hh`), compile-time board selection (`-DRVOS_BOARD`)
> * HAL/Console: `dev::Console` singleton over a type-erased `Handle` backend, `LineDiscipline` (backspace/kill-line), variadic `Printk` with `HEX`/`DEC`
> * HAL/Serial: NS16550A UART driver (polled + interrupt-driven RX/TX with soft FIFO), MMIO register wrapper, deducing-this `Char`/`Serial` bases, `util::CircBuffer`, `util::ISingleton`
> * Kernel/Sched: kernel-thread scheduler (priority preemptive, same-priority round-robin, cooperative tasks), static TCB + stack pool with canary, O(1) ready queue bitmap, wait queues, tick-driven sleep/wake, deferred reschedule at trap exit, context switch (`switch.S`, `task_entry.S`)
> * Build: `fmt`/`tidy` code-check targets cover HAL/Arch/Kernel and test targets; unified boot contract (`RVOS_BOOT_OPENSBI`) shared by kernel and tests
> * Tests: picolibc smoke, UART, trap sync, scheduler regression/load suites
>
> **Not started**
> * Memory management (heap/allocator, MMU/paging), synchronization primitives (lock/semaphore/mutex), soft timers, syscalls, U-mode processes, SMP
>
> See `docs/Development.md` for feature and interface details.

---

## 1.Boot（启动与基本运行环境）
---
### 1.1 启动与链接（）

* [x] Linker script text/data/bss/stack/heap (picolibc + `src/Arch/Linker/qemu-virt_rv.ld`)
* [x] Startup symbols (picolibc `_start`)
* [x] .data copy & .bss zeroing (done by picolibc startup)

### 1.2 启动代码（汇编）

* [x] `_start`: disable interrupts, init sp (done by picolibc startup)
* [ ] Set mtvec to trap entry (M-mode trap unused; only S-mode stvec so far)
* [x] Switch to C: call `main()` → `Kernel::Instance().Run()`
* [x] Init UART for early print (`g_uart0` / `Kernel::init()`)

### 1.3 Boot 阶段自检

* [x] Stack overflow detection for task stacks (`TaskPool` canary 0xC0DEC0DE; kernel stack still unprotected)
* [ ] Kernel log system init (currently prints directly via UART; `subprj/inst/Logger` is a separate GUI subproject)

---

# 2. 内存管理（Memory Management）

---

最小 RTOS 内存模块，一般分静态区和动态区：

## 2.1 静态内存

* [x] 管理全局 TCB / 内核对象的静态内存池 (`TaskPool`: 16 static slots)
* [x] 内核栈分配器（每任务一个独立栈, 4KB per task in `TaskPool`）

### 2.2 动态内存（heap）

* [ ] 最小 malloc/free（如 first-fit）
* [ ] 内核级分配器：`kalloc()` / `kfree()`
* [ ] TCB 动态创建支持
* [ ] heap 区越界检测（magic、guard word）

### 2.3 高级（可选）

* [ ] TLSF（O(1) 分配器）
* [ ] 多区域 heap
* [ ] 内存统计：剩余/已用、碎片率

---

## 3. 上下文（Context）切换

---

这是内核核心能力：

### 3.1 Task Context 定义

* [x] 保存寄存器：ra、sp、gp、tp、t0-t6、s0-s11、a0-a7 (`sched::Context` saves callee-saved ra/sp/s0-s11; caller-saved are held by the trap frame)
* [x] 定义 context_t 结构体 (`sched::Context`, 112 bytes)
* [x] 任务启动初始上下文构造器（stack frame） (`TaskPool` seeding + `task_trampoline` in `task_entry.S`)

### 3.2 上下文切换实现

* [x] 编写 `context_switch(old_sp, new_sp)` 汇编 (`arch_ctx_switch` in `src/Arch/Ctx/switch.S`)
* [x] 保存/恢复所有 callee-saved（ABI 保证）
* [x] 切换栈指针
* [x] 从新任务的 epc 继续执行 (fresh tasks resume at `task_trampoline`)

### 3.3 Soft-trigger 机制

* [x] 添加 `pend_schedule()` 函数 (`RequestResched()` sets per-hart `reschedPending_`)
* [x] 在 trap 中触发上下文切换（软件中断） (`ReschedHook` invoked at trap exit)

---

## 4. 多任务（Task Management）

---

### 4.1 TCB（Task Control Block）

* [x] sp、priority、state、tick、链表节点 (`sched::Task`)
* [x] Task entry + 参数处理 (`task_trampoline` → `task_on_return`)

### 4.2 任务创建与管理 API

* [x] `task_create()` (`Scheduler::Create`)
* [x] `task_delete()` (`Task::Exit` + reap from idle loop)
* [x] `task_yield()` (`Scheduler::Yield` / `Sleep(0)`)
* [x] `task_sleep(ticks)` (`Scheduler::Sleep` / `OnTick` wake)
* [ ] `task_suspend()/resume()`

### 4.3 Ready/Delay 队列

* [x] 多优先级就绪队列（bitmap） (`ReadyQueue`: 32 levels + bitmap, O(1))
* [x] 延时队列（按 tick 递减） (implemented as `wakeTick_` scan in `Scheduler::OnTick`, no dedicated delay queue)

---

## 5. Trap（异常处理）

---

### 5.1 Trap 入口（汇编）

* [x] Save registers (`trap_entry.S`: caller-saved + gp/tp, direct-mode stvec)
* [ ] Switch to kernel stack (if used)
* [x] Jump to C trap handler (`s_trap_handler` → `SupervisorTrap::OnTrap()`)

### 5.2 Trap 分发

* [x] Exception type dispatch (`handleException()`: ecall/breakpoint resume, others panic)
* [x] Interrupt type dispatch (`handleInterrupt()`: timer / software / external)
* [x] trap → scheduler path (timer software) (`RequestResched` + `ReschedHook` at trap exit)

### 5.3 异常处理

* [x] Illegal instruction panic
* [x] load/store fault report (`panic()` prints scause/sepc/stval, then halts)
* [ ] ecall as syscall entry (currently only `sepc += 4` then returns, no syscall dispatch)

---

## 6. 中断（Interrupt）

---

### 6.1 M 模式中断控制

* [x] sie/sstatus API (`CSRManager`: `EnableTimerInterrupt`/`DisableTimerInterrupt` etc., single-instruction `csrrs/csrrc`)
* [x] Global interrupt toggle (`CSRManager::EnableInterrupts()/DisableInterrupts()`, sstatus.SIE)
* [ ] Interrupt priority (simple M-mode is enough)

### 6.2 IRQ 框架

* [x] irq_register(irqno, handler) (`SupervisorTrap::SetIRQHandler`, 0..31)
* [x] irq_enable / irq_disable (`Serial::EnableRxIRQ`/`EnableTxIRQ`/`DisableIRQ`)
* [x] 默认处理程序 (`handleExternal` prints "unhandled irq=" for unregistered IRQs)

### 6.3 外设中断支持

* [x] UART RX/TX (`NS16550A::HandleIRQ` → `Console::Intr`, soft TX FIFO drain)
* [x] PLIC 支持 (`Drivers/Intc/Plic`, also `Aplic`/`Clint`; `dts::board::ActiveIntc`)

---

## 7. 定时器（Timer）

---

### 7.1 CLINT / MTIME

* [x] time read (`CSRManager::ReadTime()` / `csrr time`)
* [x] stimecmp write (SSTC, not mtimecmp: `SetStimecmpIntervalTicks()`)
* [x] Set system tick (`Timer::INTERVAL_TICKS`, ~1s under QEMU)

### 7.2 Tick 模块

* [x] tick++ (`Kernel::OnTimerTick()` → `TickCount_`, registered via `SupervisorTrap::SetTickHandler`)
* [x] Wake delayed tasks (`Scheduler::OnTick` wakes expired `wakeTick_`)
* [x] Notify scheduler (pend_schedule) (`Scheduler::ReschedHook` via `RequestResched`)

### 7.3 高级

* [ ] 支持 tickless（可选）

---

## 8. 抢占式多任务（Preemptive Scheduling）

---

### 8.1 Tick 驱动调度

* [x] tick 中断触发调度 (`Kernel::OnTimerTick` → `Scheduler::OnTick`)
* [x] 当前任务时间片耗尽 → yield (round-robin at same priority, `S_DEFAULT_SLICE`)
* [x] 最高优先级任务立即运行 (strict priority, deferred reschedule at trap exit)

### 8.2 优先级调度器

* [x] bitmap 查找最高优先级任务 (`std::countr_zero` on ready bitmap)
* [x] O(1) 调度
* [x] 多队列结构 (32 priority FIFO levels)

### 8.3 中断嵌套与调度

* [x] 中断退出时检查是否需要调度 (`reschedPending_` checked at trap exit)
* [ ] 实现 nested interrupt depth

---

## 9. 任务同步与锁（Synchronization）

---

### 9.1 Mutex

* [ ] 基本互斥
* [ ] 优先级继承（处理优先级反转）

### 9.2 Semaphore

* [ ] 二值信号量
* [ ] 计数信号量

### 9.3 Event Group / Flags

* [ ] 等待事件集合
* [ ] OR/AND 等等待模式

### 9.4 IPC

* [ ] 消息队列
* [ ] Mailbox
* [ ] RingBuffer（无锁/临界区版）

---

## 10. 软件定时器（Soft Timer）

---

### 10.1 Timer Wheel 结构

* [ ] 软件定时器链表
* [ ] 基于 tick 驱动

### 10.2 API

* [ ] swtimer_create()
* [ ] start/stop/reset
* [ ] 回调函数机制

---

## 11. 系统调用（Syscall）

---

### 11.1 ecall 框架

* [ ] 用户态可选（若实现）
* [ ] M-mode 提供服务

### 11.2 常用系统调用

* [ ] sys_yield
* [ ] sys_sleep
* [ ] sys_get_tick
* [ ] sys_mutex / sys_sem 等（内核抽象）

### 11.3 系统调用号表

* [ ] syscall vector
* [ ] 参数传递 ABI（a0-a7）

---

## 12. 其他扩展模块（可选）

---

* 软件 watchdog
* [x] Device driver HAL (`DevHandle`/`Console`/`NS16550A`/`MMIO`/PLIC/APLIC/CLINT/deducing-this `Char`/`Serial`, device-tree `NodeTable`)
* Shell 命令行
* 动态任务加载
* VFS 文件系统
* SMP 支持（多核 RISC-V）

---

1. Boot
2. 内存管理
3. 上下文切换
4. 多任务
5. Trap
6. 中断
7. 定时器
8. 抢占式调度
9. 同步（锁/信号量/队列）
10. 软件定时器
11. 系统调用
12. 扩展模块（根据项目需求）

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
