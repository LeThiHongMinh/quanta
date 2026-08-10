#include "itch/parser.hpp"

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

namespace itch {

namespace {

// --- Big-endian readers ---------------------------------------------------
// ITCH 5.0 is network byte order. We read field-by-field from a moving cursor
// rather than reinterpret-casting a packed struct, which would (a) be UB on
// alignment, and (b) require attribute packed + endian-swap anyway.

inline std::uint16_t rd_u16(const std::byte* p) noexcept {
    return static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>(p[0]) << 8) |
         static_cast<std::uint16_t>(p[1]));
}

inline std::uint32_t rd_u32(const std::byte* p) noexcept {
    return (static_cast<std::uint32_t>(p[0]) << 24) |
           (static_cast<std::uint32_t>(p[1]) << 16) |
           (static_cast<std::uint32_t>(p[2]) <<  8) |
            static_cast<std::uint32_t>(p[3]);
}

inline std::uint64_t rd_u48(const std::byte* p) noexcept {
    return (static_cast<std::uint64_t>(p[0]) << 40) |
           (static_cast<std::uint64_t>(p[1]) << 32) |
           (static_cast<std::uint64_t>(p[2]) << 24) |
           (static_cast<std::uint64_t>(p[3]) << 16) |
           (static_cast<std::uint64_t>(p[4]) <<  8) |
            static_cast<std::uint64_t>(p[5]);
}

inline std::uint64_t rd_u64(const std::byte* p) noexcept {
    return (static_cast<std::uint64_t>(p[0]) << 56) |
           (static_cast<std::uint64_t>(p[1]) << 48) |
           (static_cast<std::uint64_t>(p[2]) << 40) |
           (static_cast<std::uint64_t>(p[3]) << 32) |
           (static_cast<std::uint64_t>(p[4]) << 24) |
           (static_cast<std::uint64_t>(p[5]) << 16) |
           (static_cast<std::uint64_t>(p[6]) <<  8) |
            static_cast<std::uint64_t>(p[7]);
}

inline Stock rd_stock(const std::byte* p) noexcept {
    Stock s{};
    for (std::size_t i = 0; i < 8; ++i) {
        s[i] = static_cast<char>(p[i]);
    }
    return s;
}

// --- Per-message decoders -------------------------------------------------
// `body` points to the FIRST byte of the message (the type tag). Offsets
// below mirror the NASDAQ ITCH 5.0 spec tables exactly.

void decode_system_event(const std::byte* b, MessageHandler* h) {
    if (!h) return;
    SystemEvent m;
    m.stock_locate    = rd_u16(b + 1);
    m.tracking_number = rd_u16(b + 3);
    m.timestamp       = rd_u48(b + 5);
    m.event_code      = static_cast<char>(b[11]);
    h->on_system_event(m);
}

void decode_stock_directory(const std::byte* b, MessageHandler* h) {
    if (!h) return;
    StockDirectory m;
    m.stock_locate              = rd_u16(b + 1);
    m.tracking_number           = rd_u16(b + 3);
    m.timestamp                 = rd_u48(b + 5);
    m.stock                     = rd_stock(b + 11);
    m.market_category           = static_cast<char>(b[19]);
    m.financial_status          = static_cast<char>(b[20]);
    m.round_lot_size            = rd_u32(b + 21);
    m.round_lots_only           = static_cast<char>(b[25]);
    m.issue_classification      = static_cast<char>(b[26]);
    m.issue_subtype[0]          = static_cast<char>(b[27]);
    m.issue_subtype[1]          = static_cast<char>(b[28]);
    m.authenticity              = static_cast<char>(b[29]);
    m.short_sale_threshold      = static_cast<char>(b[30]);
    m.ipo_flag                  = static_cast<char>(b[31]);
    m.luld_reference_price_tier = static_cast<char>(b[32]);
    m.etp_flag                  = static_cast<char>(b[33]);
    m.etp_leverage_factor       = rd_u32(b + 34);
    m.inverse_indicator         = static_cast<char>(b[38]);
    h->on_stock_directory(m);
}

inline AddOrder read_add_order_base(const std::byte* b) {
    AddOrder m;
    m.stock_locate    = rd_u16(b + 1);
    m.tracking_number = rd_u16(b + 3);
    m.timestamp       = rd_u48(b + 5);
    m.order_ref       = rd_u64(b + 11);
    m.side            = static_cast<char>(b[19]);
    m.shares          = rd_u32(b + 20);
    m.stock           = rd_stock(b + 24);
    m.price           = rd_u32(b + 32);
    return m;
}

void decode_add_order(const std::byte* b, MessageHandler* h) {
    if (!h) return;
    h->on_add_order(read_add_order_base(b));
}

void decode_add_order_mpid(const std::byte* b, MessageHandler* h) {
    if (!h) return;
    AddOrderMPID m;
    m.base = read_add_order_base(b);
    for (std::size_t i = 0; i < 4; ++i) {
        m.attribution[i] = static_cast<char>(b[36 + i]);
    }
    h->on_add_order_mpid(m);
}

inline OrderExecuted read_order_executed_base(const std::byte* b) {
    OrderExecuted m;
    m.stock_locate    = rd_u16(b + 1);
    m.tracking_number = rd_u16(b + 3);
    m.timestamp       = rd_u48(b + 5);
    m.order_ref       = rd_u64(b + 11);
    m.executed_shares = rd_u32(b + 19);
    m.match_number    = rd_u64(b + 23);
    return m;
}

void decode_order_executed(const std::byte* b, MessageHandler* h) {
    if (!h) return;
    h->on_order_executed(read_order_executed_base(b));
}

void decode_order_executed_with_price(const std::byte* b, MessageHandler* h) {
    if (!h) return;
    OrderExecutedWithPrice m;
    m.base            = read_order_executed_base(b);
    m.printable       = static_cast<char>(b[31]);
    m.execution_price = rd_u32(b + 32);
    h->on_order_executed_with_price(m);
}

void decode_order_cancel(const std::byte* b, MessageHandler* h) {
    if (!h) return;
    OrderCancel m;
    m.stock_locate     = rd_u16(b + 1);
    m.tracking_number  = rd_u16(b + 3);
    m.timestamp        = rd_u48(b + 5);
    m.order_ref        = rd_u64(b + 11);
    m.cancelled_shares = rd_u32(b + 19);
    h->on_order_cancel(m);
}

void decode_order_delete(const std::byte* b, MessageHandler* h) {
    if (!h) return;
    OrderDelete m;
    m.stock_locate    = rd_u16(b + 1);
    m.tracking_number = rd_u16(b + 3);
    m.timestamp       = rd_u48(b + 5);
    m.order_ref       = rd_u64(b + 11);
    h->on_order_delete(m);
}

void decode_order_replace(const std::byte* b, MessageHandler* h) {
    if (!h) return;
    OrderReplace m;
    m.stock_locate       = rd_u16(b + 1);
    m.tracking_number    = rd_u16(b + 3);
    m.timestamp          = rd_u48(b + 5);
    m.original_order_ref = rd_u64(b + 11);
    m.new_order_ref      = rd_u64(b + 19);
    m.shares             = rd_u32(b + 27);
    m.price              = rd_u32(b + 31);
    h->on_order_replace(m);
}

void dispatch(MessageType t, std::span<const std::byte> body, MessageHandler* h) {
    const std::byte* b = body.data();
    switch (t) {
        case MessageType::SystemEvent:            decode_system_event(b, h);            break;
        case MessageType::StockDirectory:         decode_stock_directory(b, h);         break;
        case MessageType::AddOrder:               decode_add_order(b, h);               break;
        case MessageType::AddOrderMPID:           decode_add_order_mpid(b, h);          break;
        case MessageType::OrderExecuted:          decode_order_executed(b, h);          break;
        case MessageType::OrderExecutedWithPrice: decode_order_executed_with_price(b, h); break;
        case MessageType::OrderCancel:            decode_order_cancel(b, h);            break;
        case MessageType::OrderDelete:            decode_order_delete(b, h);            break;
        case MessageType::OrderReplace:           decode_order_replace(b, h);           break;
        default: break;  // counted only, not decoded
    }
}

}  // namespace

ParseResult parse_buffer(std::span<const std::byte> buf, MessageHandler* handler) {
    ParseResult out;
    const std::size_t n = buf.size();
    std::size_t i = 0;

    while (i + 2 <= n) {
        const std::uint16_t msg_len = rd_u16(buf.data() + i);
        // A zero-length frame is a defined keep-alive in some NASDAQ feeds;
        // treat as benign end-of-stream when seen in a file.
        if (msg_len == 0) {
            i += 2;
            continue;
        }
        if (i + 2 + msg_len > n) {
            out.ok = false;
            out.error = "truncated message: need " +
                std::to_string(msg_len) + " bytes at offset " +
                std::to_string(i + 2) + ", have " +
                std::to_string(n - i - 2);
            out.bytes_consumed = i;
            return out;
        }

        const std::byte* body = buf.data() + i + 2;
        const auto type_byte = static_cast<std::uint8_t>(body[0]);
        const auto t = static_cast<MessageType>(type_byte);

        out.counts.by_type[type_byte]++;
        out.counts.total++;

        if (handler) {
            handler->on_any(t, std::span<const std::byte>(body, msg_len));
        }
        dispatch(t, std::span<const std::byte>(body, msg_len), handler);

        i += 2 + msg_len;
    }

    out.bytes_consumed = i;
    return out;
}

ParseResult parse_file(const std::string& path, MessageHandler* handler) {
    ParseResult out;

    const int fd = ::open(path.c_str(), O_RDONLY);
    if (fd < 0) {
        out.ok = false;
        out.error = "open(" + path + "): " + std::strerror(errno);
        return out;
    }

    struct stat st{};
    if (::fstat(fd, &st) != 0) {
        out.ok = false;
        out.error = std::string("fstat: ") + std::strerror(errno);
        ::close(fd);
        return out;
    }

    if (st.st_size == 0) {
        ::close(fd);
        return out;  // empty file: counts all zero, ok
    }

    void* addr = ::mmap(nullptr, static_cast<std::size_t>(st.st_size),
                        PROT_READ, MAP_PRIVATE, fd, 0);
    if (addr == MAP_FAILED) {
        out.ok = false;
        out.error = std::string("mmap: ") + std::strerror(errno);
        ::close(fd);
        return out;
    }
    // Hint the kernel: we're going to do a single forward sequential pass.
    ::madvise(addr, static_cast<std::size_t>(st.st_size), MADV_SEQUENTIAL);

    out = parse_buffer(
        std::span<const std::byte>(static_cast<const std::byte*>(addr),
                                   static_cast<std::size_t>(st.st_size)),
        handler);

    ::munmap(addr, static_cast<std::size_t>(st.st_size));
    ::close(fd);
    return out;
}

}  // namespace itch
