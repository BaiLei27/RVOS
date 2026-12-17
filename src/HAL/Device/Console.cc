#include "Device/Console.hpp"

namespace dev {

LdiscAction LineDiscipline::Input(uint8_t c)
{
    Erased_= 0;

    switch(c) {
    case '\b':
    case 0x7FU: // DEL
        if(0U == Count_) {
            return LdiscAction::NONE;
        }
        --Count_;
        Erased_= 1;
        return LdiscAction::BACKSPACE;
    case 0x15U: // Ctrl+U: kill line
        if(0U == Count_) {
            return LdiscAction::NONE;
        }
        Erased_= Count_;
        Count_ = 0;
        Head_  = 0;
        return LdiscAction::KILL_LINE;
    default:
        break;
    }

    if(Count_ >= S_CAP) {
        return LdiscAction::NONE;
    }
    Buf_[(Head_ + Count_) % S_CAP]= c;
    ++Count_;
    return LdiscAction::ECHO;
}

std::optional<uint8_t> LineDiscipline::Read()
{
    if(0U == Count_) {
        return std::nullopt;
    }
    const uint8_t C= Buf_[Head_];
    Head_          = (Head_ + 1U) % S_CAP;
    --Count_;
    return C;
}

bool LineDiscipline::Empty() const
{
    return 0U == Count_;
}

size_t LineDiscipline::Erased() const
{
    return Erased_;
}

bool Console::HasBound() const
{
    return static_cast<bool>(Backing_);
}

void Console::SetPrompt(std::string_view prompt)
{
    Prompt_= prompt;
    if(!Prompt_.empty()) {
        Print(Prompt_);
    }
}

void Console::echoAction(LdiscAction action, uint8_t c)
{
    switch(action) {
    case LdiscAction::ECHO: PutChar(c); break;
    case LdiscAction::BACKSPACE:
        PutChar('\b');
        PutChar(' ');
        PutChar('\b');
        break;
    case LdiscAction::KILL_LINE:
        for(size_t i= 0; i < Ldisc_.Erased(); ++i) {
            PutChar('\b');
            PutChar(' ');
            PutChar('\b');
        }
        break;
    case LdiscAction::NONE:
    default:
        break;
    }
}

void Console::Intr(uint8_t raw)
{
    // Terminals send CR on Enter; normalize like xv6 consoleintr.
    const uint8_t C= ('\r' == raw) ? static_cast<uint8_t>('\n') : raw;

    const LdiscAction ACTION= Ldisc_.Input(C);
    echoAction(ACTION, C);

    // Enter completes a line: drop it for now (no shell yet) and redraw prompt.
    if('\n' == C && LdiscAction::ECHO == ACTION) {
        while(Ldisc_.Read().has_value()) {
        }
        if(!Prompt_.empty()) {
            Print(Prompt_);
        }
    }
}

int Console::PutChar(uint8_t c) const
{
    if(!Backing_) {
        return -1;
    }
    // Kernel output uses LF only; terminals expect CRLF.
    if('\n' == c) {
        Backing_.PutChar('\r');
    }
    return Backing_.PutChar(c);
}

std::optional<uint8_t> Console::ReadChar()
{
    return Ldisc_.Read();
}

void Console::put(std::string_view text) const
{
    Puts(text);
}

void Console::put(const char *pText) const
{
    if(nullptr != pText) {
        Puts(std::string_view { pText });
    }
}

void Console::put(char ch) const
{
    PutChar(static_cast<uint8_t>(ch));
}

void Console::put(Hex value) const
{
    putHex(value.value_);
}

void Console::put(Dec value) const
{
    putDec(value.value_);
}

void Console::putHex(uint64_t value) const
{
    constexpr char G_DIGITS[]= "0123456789abcdef";
    char buf[18]             = { '0', 'x' };
    for(int i= 0; i < 16; ++i) {
        buf[2 + i]= G_DIGITS[(value >> (60 - 4 * i)) & 0xFU];
    }
    Puts(std::string_view { buf, 18 });
}

void Console::putDec(uint64_t value) const
{
    char buf[20] {};
    int n= 0;
    if(0U == value) {
        buf[n++]= '0';
    } else {
        char tmp[20] {};
        int m= 0;
        while(0U != value) {
            tmp[m++]= static_cast<char>('0' + (value % 10U));
            value/= 10U;
        }
        while(m > 0) {
            buf[n++]= tmp[--m];
        }
    }
    Puts(std::string_view { buf, static_cast<std::string_view::size_type>(n) });
}

} // namespace dev
