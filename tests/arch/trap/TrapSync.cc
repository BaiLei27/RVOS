#include <array>
#include <cstdlib>
#include <optional>
#include <print>
#include <string_view>

#include "Trap/Trap.hh"
#include "CSR/CSRManager.hh"

namespace trap {
int g_started= 0;

/** Deliberate sync exceptions; verify scause after handler returns via sret. */
class SyncTrapTest {
private:
    static constexpr uintptr_t G_FAULT_ADDRESS= 0x200;

    struct Case {
        std::string_view label_;
        std::optional<SyncException> expect_;
        void (*trigger_)();
        bool isNoTrapAllowed_; // QEMU/OpenSBI may retire the insn without an S-mode trap.
    };

    static const std::array<Case, 7> G_CASES; // defined after method declarations

public:
    static void RunAll();

private:
    [[nodiscard]] static uint64_t readScause();
    [[nodiscard]] static uint64_t readSepc();
    [[nodiscard]] static uint64_t readStval();
    [[nodiscard]] static uint64_t syncCauseCode(uint64_t scause);
    [[nodiscard]] static bool isInterrupt(uint64_t scause);

    static void triggerStoreAccessFault();
    static void triggerLoadAccessFault();
    static void triggerStoreMisaligned();
    static void triggerLoadMisaligned();
    static void triggerIllegalInst();
    static void triggerBreakpoint();
    static void triggerEcall();
    static void clearScause();

    [[nodiscard]] static bool runOne(const Case &tc);
};

const std::array<SyncTrapTest::Case, 7> SyncTrapTest::G_CASES {
    {
     { .label_= "store access fault", .expect_= SyncException::STORE_AMO_FAULT, .trigger_= triggerStoreAccessFault, .isNoTrapAllowed_= false },
     { .label_= "load access fault", .expect_= SyncException::LOAD_ACCESS_FAULT, .trigger_= triggerLoadAccessFault, .isNoTrapAllowed_= false },
     { .label_= "store addr misaligned", .expect_= SyncException::STORE_ADDR_MISALIGNED, .trigger_= triggerStoreMisaligned, .isNoTrapAllowed_= false },
     { .label_= "load addr misaligned", .expect_= SyncException::LOAD_ADDR_MISALIGNED, .trigger_= triggerLoadMisaligned, .isNoTrapAllowed_= false },
     { .label_= "illegal instruction", .expect_= SyncException::ILLEGAL_INST, .trigger_= triggerIllegalInst, .isNoTrapAllowed_= false },
     { .label_= "breakpoint", .expect_= SyncException::BREAKPOINT, .trigger_= triggerBreakpoint, .isNoTrapAllowed_= false },
     { .label_= "ecall S-mode", .expect_= SyncException::ECALL_FROM_S_MODE, .trigger_= triggerEcall, .isNoTrapAllowed_= true },
     }
}; // note: constexpr requires all members to be literal types

void RunSyncTests();

uint64_t SyncTrapTest::readScause()
{
    uint64_t value= 0;
    __asm__ volatile("csrr %0, scause" : "=r"(value));
    return value;
}

uint64_t SyncTrapTest::readSepc()
{
    uint64_t value= 0;
    __asm__ volatile("csrr %0, sepc" : "=r"(value));
    return value;
}

uint64_t SyncTrapTest::readStval()
{
    uint64_t value= 0;
    __asm__ volatile("csrr %0, stval" : "=r"(value));
    return value;
}

uint64_t SyncTrapTest::syncCauseCode(uint64_t scause)
{
    return scause & 0x7FFF'FFFF'FFFF'FFFF;
}

bool SyncTrapTest::isInterrupt(uint64_t scause)
{
    return (scause >> 63) != 0;
}

void SyncTrapTest::clearScause()
{
    __asm__ volatile("csrw scause, zero");
}

void SyncTrapTest::triggerStoreAccessFault()
{
    *reinterpret_cast<volatile int *>(G_FAULT_ADDRESS)= 100;
}

void SyncTrapTest::triggerLoadAccessFault()
{
    (void)*reinterpret_cast<volatile int *>(G_FAULT_ADDRESS);
}

void SyncTrapTest::triggerStoreMisaligned()
{
    // QEMU virt completes unaligned sw/ld; AMOs still require natural alignment.
    alignas(8) static std::uint8_t s_buffer[16] {};
    __asm__ volatile(
        "addi t0, %0, 2\n"
        "amoswap.w zero, zero, (t0)\n"
        :
        : "r"(s_buffer)
        : "memory", "t0");
}

void SyncTrapTest::triggerLoadMisaligned()
{
    alignas(8) static std::uint8_t s_buffer[16] {};
    uint64_t tmp= 0;
    __asm__ volatile(
        "addi t0, %0, 2\n"
        "lr.w %1, (t0)\n"
        : "=r"(tmp)
        : "r"(s_buffer)
        : "memory", "t0");
}

void SyncTrapTest::triggerIllegalInst()
{
    __asm__ volatile(".word 0x00000000");
}

void SyncTrapTest::triggerBreakpoint()
{
    __asm__ volatile("ebreak");
}

void SyncTrapTest::triggerEcall()
{
    __asm__ volatile("ecall");
}

bool SyncTrapTest::runOne(const Case &tc)
{
    clearScause();
    tc.trigger_();

    const uint64_t SCAUSE= readScause();
    const uint64_t CODE  = syncCauseCode(SCAUSE);
    const uint64_t SEPC  = readSepc();
    const uint64_t STVAL = readStval();

    if(0 == SCAUSE) {
        if(tc.isNoTrapAllowed_) {
            std::println("[{}] SKIP: platform retired the instruction without an S-mode trap", tc.label_);
            return true;
        }
        std::println("[{}] FAIL: expected a synchronous trap", tc.label_);
        return false;
    }

    if(isInterrupt(SCAUSE)) {
        std::println("[{}] FAIL: interrupt scause=0x{:x}", tc.label_, SCAUSE);
        return false;
    }

    bool isOk= !tc.expect_.has_value()
            || static_cast<uint64_t>(*tc.expect_) == CODE;

    std::println("[{}] {} scause={} ({}) sepc=0x{:x} stval=0x{:x}",
                 tc.label_,                                 // string_view safe, no null-term risk
                 isOk ? "OK" : "FAIL",                      // const char* literals are fine
                 CODE,                                      // decimal integer
                 trap::SupervisorTrap::ExceptionName(CODE), // returns string_view, safe
                 SEPC,                                      // hex with 0x prefix
                 STVAL);                                    // hex with 0x prefix

    if(tc.expect_.has_value() && !isOk) {
        auto expected= static_cast<uint64_t>(*tc.expect_); // extract once, avoid repeated cast
        std::println("  -> expected scause={} ({})",
                     expected,                                       // decimal integer
                     trap::SupervisorTrap::ExceptionName(expected)); // string_view safe
    }
    return isOk;
}

void SyncTrapTest::RunAll()
{
    int failed= 0;
    for(int i= 0; const auto &e: G_CASES) {
        std::println("=== S-mode trap test (case {}) ===", i);
        if(!runOne(e)) {
            ++failed;
        }
        ++i;
    }
    // runOne(G_Cases[2]);
    std::println("=== done ===");
    if(0 != failed) {
        std::println("FAIL: TrapSync ({} cases)", failed);
        std::exit(1);
    }
    std::println("PASS: TrapSync");
}

} // namespace trap

namespace {

// Kernel handleException() panics on these faults. TrapSync only needs to skip
// the insn and sret so the test can read scause; keep that policy in the test.
extern "C" void trapSyncResume()
{
    auto &csrMgr       = csr::Manager::Instance();
    const uint64_t EPC = csrMgr.ReadSEpc();
    const uint16_t HALF= *reinterpret_cast<const volatile uint16_t *>(EPC);
    csrMgr.WriteSEpc(EPC + ((0x3 == (HALF & 0x3)) ? 4 : 2));
}

extern "C" [[gnu::naked, gnu::aligned(4)]] void trapSyncVector()
{
    __asm__ volatile(
        "addi    sp, sp, -256\n"
        "sd      ra,  0(sp)\n"
        "sd      gp,  16(sp)\n"
        "sd      tp,  24(sp)\n"
        "sd      t0,  32(sp)\n"
        "sd      t1,  40(sp)\n"
        "sd      t2,  48(sp)\n"
        "sd      a0,  72(sp)\n"
        "sd      a1,  80(sp)\n"
        "sd      a2,  88(sp)\n"
        "sd      a3,  96(sp)\n"
        "sd      a4,  104(sp)\n"
        "sd      a5,  112(sp)\n"
        "sd      a6,  120(sp)\n"
        "sd      a7,  128(sp)\n"
        "sd      t3,  216(sp)\n"
        "sd      t4,  224(sp)\n"
        "sd      t5,  232(sp)\n"
        "sd      t6,  240(sp)\n"
        "call    trapSyncResume\n"
        "ld      ra,  0(sp)\n"
        "ld      gp,  16(sp)\n"
        "ld      tp,  24(sp)\n"
        "ld      t0,  32(sp)\n"
        "ld      t1,  40(sp)\n"
        "ld      t2,  48(sp)\n"
        "ld      a0,  72(sp)\n"
        "ld      a1,  80(sp)\n"
        "ld      a2,  88(sp)\n"
        "ld      a3,  96(sp)\n"
        "ld      a4,  104(sp)\n"
        "ld      a5,  112(sp)\n"
        "ld      a6,  120(sp)\n"
        "ld      a7,  128(sp)\n"
        "ld      t3,  216(sp)\n"
        "ld      t4,  224(sp)\n"
        "ld      t5,  232(sp)\n"
        "ld      t6,  240(sp)\n"
        "addi    sp, sp, 256\n"
        "sret\n");
}

void installTrapSyncVector()
{
    auto &csrMgr= csr::Manager::Instance();
    csrMgr.WriteSScratch(0);
    csrMgr.WriteSTvec(std::bit_cast<uint64_t>(&trapSyncVector));
}

} // namespace

int main()
{
    csr::Manager::Instance().StartSupervisorMode([] {
        if(csr::Manager::CPUid() == 0) {
            installTrapSyncVector();
            std::println("Hello, RVOS SupervisorTrap");
            trap::SyncTrapTest::RunAll();
            trap::g_started= 1;
            std::exit(0); // RunAll() exits non-zero on failure.
        }
        while(trap::g_started == 0)
            ;
        installTrapSyncVector();
        std::println("hart {} starting...", csr::Manager::CPUid());
    });
    return 0;
}
