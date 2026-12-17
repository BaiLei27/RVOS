#include "Concepts/DevCep.hh"
#include "Device/Console.hpp"
#include "Drivers/Serial/ns16550A.hh"

NS16550A::NS16550A(uintptr_t base, uint16_t irq)
    : Serial(irq),
      Regs_(std::launder(reinterpret_cast<ns16x50::Regs *>(base))),
      PhysAddr_(base)
{
}

NS16550A::NS16550A(uintptr_t base, uint16_t irq, uint32_t clockHz): NS16550A(base, irq)
{
    ClockHz_= clockHz;
}

int NS16550A::Init()
{
    if(HasInit_) {
        return 0;
    }
    if(!Regs_) {
        return -1;
    }

    Regs_->ierDlm_.Write(0x00); // disable all interrupts
    this->applyUartConfig();
    configureFifo();

    HasInit_= true;
    return 0;
}

void NS16550A::Deinit()
{
    EnabledRxIRQ_= false;
    EnabledTxIRQ_= false;
    TxHead_= TxTail_= TxCount_= 0;
    Regs_->ierDlm_.Write(0x00U);
    HasInit_= false;
}

std::string_view NS16550A::Name()
{
    return "uart0";
}

std::optional<uint8_t> NS16550A::ReadChar()
{
    if(!isRxReady()) {
        return std::nullopt;
    }
    return Regs_->rthrDll_.Read();
}

int NS16550A::PutChar(uint8_t c)
{
    if(EnabledTxIRQ_) {
        if(!pushTxSoft(c)) {
            return -1;
        }
        kickTx();
        return 0;
    }

    // Polled path: wait until holding/FIFO can accept a byte.
    while(!isTxEmpty()) {
    }
    Regs_->rthrDll_.Write(c);
    return 0;
}

int NS16550A::SetConfig(const drv::uart::Config &cfg)
{
    if(cfg.baudRate_ == 0 || cfg.dataBits_ < 5 || cfg.dataBits_ > 8) {
        return -1;
    }

    Cfg_= cfg;
    if(HasInit_) {
        this->applyUartConfig();
        configureFifo();
    }
    return 0;
}

int NS16550A::Config(drv::uart::Config &cfg) const
{
    cfg= Cfg_;
    return 0;
}

void NS16550A::applyUartConfig()
{
    if(Cfg_.baudRate_ == 0 || ClockHz_ == 0) {
        return;
    }
    this->calcDivisor();
    this->setBaudRate();
    Regs_->lcr_.Write(buildLcr());
    restoreIer();

    using ns16x50::MCR;
    uint8_t mcr= MCR::OP2 | MCR::RTS | MCR::DTR; // OP2 required for IRQ output
    if(0x02 == Cfg_.flowControl_) {
        mcr|= MCR::AFCE;
    }
    Regs_->mcr_.Write(mcr);
}

void NS16550A::configureFifo()
{
    using ns16x50::FCR;
    if(!FifoEnabled_) {
        Regs_->iirFcr_.Write(0x00U);
        return;
    }
    // Enable both FIFOs, clear them, RX trigger at 8 bytes.
    Regs_->iirFcr_.Write(FCR::FIFOEN | FCR::RCVRCLR | FCR::XMITCLR | FCR::RCVR_TRIG_8);
}

void NS16550A::restoreIer()
{
    uint8_t ier= 0;
    if(EnabledRxIRQ_) {
        ier|= ns16x50::IER::RXEN | ns16x50::IER::RLSC;
    }
    if(EnabledTxIRQ_) {
        ier|= ns16x50::IER::TXEN;
    }
    Regs_->ierDlm_.Write(ier);
}

void NS16550A::EnableRxIRQ()
{
    EnabledRxIRQ_= true;
    if(HasInit_) {
        restoreIer();
    }
}

void NS16550A::EnableTxIRQ()
{
    EnabledTxIRQ_= true;
    if(HasInit_) {
        restoreIer();
        kickTx();
    }
}

void NS16550A::DisableIRQ()
{
    EnabledRxIRQ_= false;
    EnabledTxIRQ_= false;
    if(HasInit_) {
        Regs_->ierDlm_.Write(0x00U);
    }
}

bool NS16550A::pushTxSoft(uint8_t c)
{
    if(TxCount_ >= S_TX_SOFT_CAP) {
        return false;
    }
    TxSoft_[TxTail_]= c;
    TxTail_         = (TxTail_ + 1U) % S_TX_SOFT_CAP;
    ++TxCount_;
    return true;
}

void NS16550A::kickTx()
{
    if(0U == TxCount_ || !isTxEmpty()) {
        return;
    }
    // THRE means TX FIFO is empty — refill up to hardware depth.
    for(size_t n= 0; n < S_TX_FIFO_DEPTH && TxCount_ > 0; ++n) {
        Regs_->rthrDll_.Write(TxSoft_[TxHead_]);
        TxHead_= (TxHead_ + 1U) % S_TX_SOFT_CAP;
        --TxCount_;
    }
}

void NS16550A::handleThre()
{
    if(!EnabledTxIRQ_) {
        // Spurious THRE while TX IRQ disabled: IIR read already acknowledged it.
        return;
    }
    if(0U == TxCount_) {
        // Nothing left to send — clear TXEN to stop THRE storms.
        EnabledTxIRQ_= false;
        restoreIer();
        return;
    }
    kickTx();
}

void NS16550A::HandleIRQ()
{
    using ns16x50::IIR;

    const uint8_t IIR= Regs_->iirFcr_.Read();
    if(0U != (IIR & IIR::NO_IP)) {
        return;
    }

    switch(IIR & IIR::ID_MASK) {
    case IIR::ID_RDA:
    case IIR::ID_CTO:
        while(isRxReady()) {
            const auto CH= ReadChar();
            if(CH.has_value()) {
                dev::Console::Instance().Intr(*CH);
            }
        }
        break;
    case IIR::ID_RLS:
        (void)Regs_->lsr_.Read();
        break;
    case IIR::ID_MS:
        (void)Regs_->msr_.Read();
        break;
    case IIR::ID_THRE:
        handleThre();
        break;
    default:
        break;
    }
}

void NS16550A::setBaudRate()
{
    Regs_->lcr_.SetBits(ns16x50::LCR::DLAB); //	divisor latch enable
    Regs_->rthrDll_.Write(Divisor_ & 0xFFU); // LSB
    Regs_->ierDlm_.Write(Divisor_ >> 8);     // MSB
}

uint8_t NS16550A::buildLcr() const
{
    using ns16x50::LCR;
    uint8_t lcr= 0;

    switch(Cfg_.dataBits_) {
    case 5:  break;
    case 6:  lcr|= LCR::WLS1; break;
    case 7:  lcr|= LCR::WLS2; break;
    default: lcr|= LCR::WLS1 | LCR::WLS2; break; // 8 data bits
    }

    if(2 == Cfg_.stopBits_) {
        lcr|= LCR::STB;
    }

    switch(Cfg_.parity_) {
    case 1:  lcr|= LCR::PEN; break;            // odd
    case 2:  lcr|= LCR::PEN | LCR::EPS; break; // even
    default: break;                            // none
    }

    return lcr;
}

uint16_t NS16550A::calcDivisor()
{
    /*
     * calculate baud rate divisor. a variant of
     * (uint32_t)(pclk / (16.0 * baud_rate) + 0.5)
     */
    return (Divisor_= ((ClockHz_ + (Cfg_.baudRate_ << 3)) / Cfg_.baudRate_) >> 4);
}

bool NS16550A::isRxReady() const { return (Regs_->lsr_.Read() & ns16x50::LSR::DR) != 0x00; }

bool NS16550A::isTxEmpty() const { return (Regs_->lsr_.Read() & ns16x50::LSR::THE) != 0x00; }

ns16x50::Regs *NS16550A::Regs() const { return Regs_; }

static_assert(cep::SerialDevice<NS16550A>);
