#include "Device/Console.hpp"

namespace dev {

LdiscAction LineDiscipline::Input(uint8_t c)
{
    switch(c) {
    case '\b':
    case 0x7FU: // DEL
        if(0U == Count_) {
            return LdiscAction::NONE;
        }
        --Count_;
        return LdiscAction::BACKSPACE;
    case 0x15U: // Ctrl+U: kill line
        if(0U == Count_) {
            return LdiscAction::NONE;
        }
        Count_= 0;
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

int Console::PutChar(uint8_t c) const
{
    if(!Backing_) {
        return -1;
    }
    // Kernel output uses LF only; terminals expect CRLF.
    if('\n' == c) {
        (void)Backing_.PutChar('\r');
    }
    return Backing_.PutChar(c);
}

std::optional<uint8_t> Console::ReadChar()
{
    // Drain any edited bytes first.
    if(auto ch= Ldisc_.Read(); ch.has_value()) {
        return ch;
    }
    if(!Backing_) {
        return std::nullopt;
    }

    // Pull raw bytes and feed the line discipline until a byte is ready.
    for(;;) {
        auto raw= Backing_.ReadChar();
        if(!raw.has_value()) {
            return std::nullopt;
        }

        const LdiscAction ACTION= Ldisc_.Input(*raw);
        switch(ACTION) {
        case LdiscAction::ECHO:
            (void)PutChar(*raw);
            break;
        case LdiscAction::BACKSPACE:
            PutChar('\b');
            PutChar(' ');
            PutChar('\b');
            break;
        case LdiscAction::KILL_LINE:
            while(!Ldisc_.Empty()) {
                // Erase the whole line on the terminal.
                PutChar('\b');
                PutChar(' ');
                PutChar('\b');
                (void)Ldisc_.Read();
            }
            break;
        case LdiscAction::NONE:
        default:
            break;
        }

        if(auto edited= Ldisc_.Read(); edited.has_value()) {
            return edited;
        }
    }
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
