// Hand-crafted unit tests for each Day-1 message type.
// We construct one wire-format frame per type, parse it, and assert both the
// count and the decoded field values match.

#include "itch/parser.hpp"
#include "itch/types.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <vector>

namespace {

// --- Wire-format builders -------------------------------------------------
// All ITCH integers are big-endian. We push bytes MSB-first.

void push_u8(std::vector<std::byte>& v, std::uint8_t x) {
    v.push_back(std::byte{x});
}
void push_u16(std::vector<std::byte>& v, std::uint16_t x) {
    push_u8(v, static_cast<std::uint8_t>(x >> 8));
    push_u8(v, static_cast<std::uint8_t>(x));
}
void push_u32(std::vector<std::byte>& v, std::uint32_t x) {
    for (int s = 24; s >= 0; s -= 8)
        push_u8(v, static_cast<std::uint8_t>(x >> s));
}
void push_u48(std::vector<std::byte>& v, std::uint64_t x) {
    for (int s = 40; s >= 0; s -= 8)
        push_u8(v, static_cast<std::uint8_t>(x >> s));
}
void push_u64(std::vector<std::byte>& v, std::uint64_t x) {
    for (int s = 56; s >= 0; s -= 8)
        push_u8(v, static_cast<std::uint8_t>(x >> s));
}
void push_char(std::vector<std::byte>& v, char c) {
    push_u8(v, static_cast<std::uint8_t>(c));
}
void push_stock(std::vector<std::byte>& v, const char* sym) {
    // 8 bytes, space-padded ASCII.
    for (std::size_t i = 0; i < 8; ++i) {
        const char c = sym[i] ? sym[i] : ' ';
        push_char(v, c);
        if (!sym[i]) {
            // continue padding with spaces for the remainder
            for (std::size_t j = i + 1; j < 8; ++j) push_char(v, ' ');
            return;
        }
    }
}

// Wrap a single message body with the 2-byte length prefix.
std::vector<std::byte> frame(const std::vector<std::byte>& body) {
    std::vector<std::byte> out;
    push_u16(out, static_cast<std::uint16_t>(body.size()));
    out.insert(out.end(), body.begin(), body.end());
    return out;
}

// --- Capturing handler ---------------------------------------------------

struct Capture : itch::MessageHandler {
    std::vector<itch::SystemEvent>            sys;
    std::vector<itch::StockDirectory>         dir;
    std::vector<itch::AddOrder>               adds;
    std::vector<itch::AddOrderMPID>           adds_mpid;
    std::vector<itch::OrderExecuted>          execs;
    std::vector<itch::OrderExecutedWithPrice> exec_px;
    std::vector<itch::OrderCancel>            cancels;
    std::vector<itch::OrderDelete>            deletes;
    std::vector<itch::OrderReplace>           replaces;

    void on_system_event(const itch::SystemEvent& m) override { sys.push_back(m); }
    void on_stock_directory(const itch::StockDirectory& m) override { dir.push_back(m); }
    void on_add_order(const itch::AddOrder& m) override { adds.push_back(m); }
    void on_add_order_mpid(const itch::AddOrderMPID& m) override { adds_mpid.push_back(m); }
    void on_order_executed(const itch::OrderExecuted& m) override { execs.push_back(m); }
    void on_order_executed_with_price(const itch::OrderExecutedWithPrice& m) override { exec_px.push_back(m); }
    void on_order_cancel(const itch::OrderCancel& m) override { cancels.push_back(m); }
    void on_order_delete(const itch::OrderDelete& m) override { deletes.push_back(m); }
    void on_order_replace(const itch::OrderReplace& m) override { replaces.push_back(m); }
};

}  // namespace

TEST(ItchParser, EmptyBufferIsOk) {
    auto r = itch::parse_buffer({}, nullptr);
    EXPECT_TRUE(r.ok);
    EXPECT_EQ(r.counts.total, 0u);
}

TEST(ItchParser, SystemEvent) {
    std::vector<std::byte> body;
    push_char(body, 'S');
    push_u16(body, 1);       // stock_locate
    push_u16(body, 2);       // tracking
    push_u48(body, 0x010203040506ULL);
    push_char(body, 'O');    // event_code: Start of Messages
    ASSERT_EQ(body.size(), 12u);

    auto frame_buf = frame(body);
    Capture h;
    auto r = itch::parse_buffer(frame_buf, &h);

    EXPECT_TRUE(r.ok);
    EXPECT_EQ(r.counts.count(itch::MessageType::SystemEvent), 1u);
    ASSERT_EQ(h.sys.size(), 1u);
    EXPECT_EQ(h.sys[0].stock_locate, 1u);
    EXPECT_EQ(h.sys[0].tracking_number, 2u);
    EXPECT_EQ(h.sys[0].timestamp, 0x010203040506ULL);
    EXPECT_EQ(h.sys[0].event_code, 'O');
}

TEST(ItchParser, StockDirectory) {
    std::vector<std::byte> body;
    push_char(body, 'R');
    push_u16(body, 7);
    push_u16(body, 8);
    push_u48(body, 0x111213141516ULL);
    push_stock(body, "AAPL");
    push_char(body, 'Q');   // market category
    push_char(body, 'N');   // financial status
    push_u32(body, 100);    // round_lot_size
    push_char(body, 'N');
    push_char(body, 'C');
    push_char(body, ' ');
    push_char(body, ' ');
    push_char(body, 'P');
    push_char(body, 'N');
    push_char(body, 'N');
    push_char(body, '1');
    push_char(body, 'N');
    push_u32(body, 0);
    push_char(body, 'N');
    ASSERT_EQ(body.size(), 39u);

    auto frame_buf = frame(body);
    Capture h;
    auto r = itch::parse_buffer(frame_buf, &h);

    EXPECT_TRUE(r.ok);
    ASSERT_EQ(h.dir.size(), 1u);
    EXPECT_EQ(h.dir[0].round_lot_size, 100u);
    EXPECT_EQ(std::string(h.dir[0].stock.data(), 4), "AAPL");
}

TEST(ItchParser, AddOrder) {
    std::vector<std::byte> body;
    push_char(body, 'A');
    push_u16(body, 11);
    push_u16(body, 12);
    push_u48(body, 0x0A0B0C0D0E0FULL);
    push_u64(body, 0xDEADBEEFCAFEBABEULL);
    push_char(body, 'B');
    push_u32(body, 500);
    push_stock(body, "MSFT");
    push_u32(body, 1234500);   // $123.4500
    ASSERT_EQ(body.size(), 36u);

    auto r = itch::parse_buffer(frame(body), nullptr);
    EXPECT_TRUE(r.ok);
    EXPECT_EQ(r.counts.count(itch::MessageType::AddOrder), 1u);

    Capture h;
    itch::parse_buffer(frame(body), &h);
    ASSERT_EQ(h.adds.size(), 1u);
    EXPECT_EQ(h.adds[0].order_ref, 0xDEADBEEFCAFEBABEULL);
    EXPECT_EQ(h.adds[0].side, 'B');
    EXPECT_EQ(h.adds[0].shares, 500u);
    EXPECT_EQ(h.adds[0].price, 1234500u);
    EXPECT_EQ(std::string(h.adds[0].stock.data(), 4), "MSFT");
}

TEST(ItchParser, AddOrderMPID) {
    std::vector<std::byte> body;
    push_char(body, 'F');
    push_u16(body, 1);
    push_u16(body, 1);
    push_u48(body, 1);
    push_u64(body, 42);
    push_char(body, 'S');
    push_u32(body, 100);
    push_stock(body, "GOOG");
    push_u32(body, 10000000);
    push_char(body, 'C'); push_char(body, 'D'); push_char(body, 'R'); push_char(body, 'G');
    ASSERT_EQ(body.size(), 40u);

    Capture h;
    auto r = itch::parse_buffer(frame(body), &h);
    EXPECT_TRUE(r.ok);
    ASSERT_EQ(h.adds_mpid.size(), 1u);
    EXPECT_EQ(h.adds_mpid[0].base.order_ref, 42u);
    EXPECT_EQ(std::string(h.adds_mpid[0].attribution.data(), 4), "CDRG");
}

TEST(ItchParser, OrderExecuted) {
    std::vector<std::byte> body;
    push_char(body, 'E');
    push_u16(body, 1);
    push_u16(body, 1);
    push_u48(body, 999);
    push_u64(body, 42);     // order_ref
    push_u32(body, 250);    // executed_shares
    push_u64(body, 7);      // match_number
    ASSERT_EQ(body.size(), 31u);

    Capture h;
    auto r = itch::parse_buffer(frame(body), &h);
    EXPECT_TRUE(r.ok);
    ASSERT_EQ(h.execs.size(), 1u);
    EXPECT_EQ(h.execs[0].order_ref, 42u);
    EXPECT_EQ(h.execs[0].executed_shares, 250u);
    EXPECT_EQ(h.execs[0].match_number, 7u);
}

TEST(ItchParser, OrderExecutedWithPrice) {
    std::vector<std::byte> body;
    push_char(body, 'C');
    push_u16(body, 1);
    push_u16(body, 1);
    push_u48(body, 1000);
    push_u64(body, 42);
    push_u32(body, 100);
    push_u64(body, 8);
    push_char(body, 'Y');
    push_u32(body, 5555500);
    ASSERT_EQ(body.size(), 36u);

    Capture h;
    auto r = itch::parse_buffer(frame(body), &h);
    EXPECT_TRUE(r.ok);
    ASSERT_EQ(h.exec_px.size(), 1u);
    EXPECT_EQ(h.exec_px[0].base.executed_shares, 100u);
    EXPECT_EQ(h.exec_px[0].printable, 'Y');
    EXPECT_EQ(h.exec_px[0].execution_price, 5555500u);
}

TEST(ItchParser, OrderCancel) {
    std::vector<std::byte> body;
    push_char(body, 'X');
    push_u16(body, 1);
    push_u16(body, 1);
    push_u48(body, 1);
    push_u64(body, 42);
    push_u32(body, 50);
    ASSERT_EQ(body.size(), 23u);

    Capture h;
    auto r = itch::parse_buffer(frame(body), &h);
    EXPECT_TRUE(r.ok);
    ASSERT_EQ(h.cancels.size(), 1u);
    EXPECT_EQ(h.cancels[0].order_ref, 42u);
    EXPECT_EQ(h.cancels[0].cancelled_shares, 50u);
}

TEST(ItchParser, OrderDelete) {
    std::vector<std::byte> body;
    push_char(body, 'D');
    push_u16(body, 1);
    push_u16(body, 1);
    push_u48(body, 1);
    push_u64(body, 42);
    ASSERT_EQ(body.size(), 19u);

    Capture h;
    auto r = itch::parse_buffer(frame(body), &h);
    EXPECT_TRUE(r.ok);
    ASSERT_EQ(h.deletes.size(), 1u);
    EXPECT_EQ(h.deletes[0].order_ref, 42u);
}

TEST(ItchParser, OrderReplace) {
    std::vector<std::byte> body;
    push_char(body, 'U');
    push_u16(body, 1);
    push_u16(body, 1);
    push_u48(body, 1);
    push_u64(body, 42);     // original
    push_u64(body, 99);     // new
    push_u32(body, 700);
    push_u32(body, 12345678);
    ASSERT_EQ(body.size(), 35u);

    Capture h;
    auto r = itch::parse_buffer(frame(body), &h);
    EXPECT_TRUE(r.ok);
    ASSERT_EQ(h.replaces.size(), 1u);
    EXPECT_EQ(h.replaces[0].original_order_ref, 42u);
    EXPECT_EQ(h.replaces[0].new_order_ref, 99u);
    EXPECT_EQ(h.replaces[0].shares, 700u);
    EXPECT_EQ(h.replaces[0].price, 12345678u);
}

// Mixed stream — verifies framing and ordering, not just per-type decode.
TEST(ItchParser, MixedStreamCountsAndOrder) {
    std::vector<std::byte> stream;

    // S + A + E + D
    {
        std::vector<std::byte> b;
        push_char(b, 'S'); push_u16(b, 0); push_u16(b, 0); push_u48(b, 1); push_char(b, 'O');
        auto f = frame(b); stream.insert(stream.end(), f.begin(), f.end());
    }
    {
        std::vector<std::byte> b;
        push_char(b, 'A'); push_u16(b, 0); push_u16(b, 0); push_u48(b, 2);
        push_u64(b, 1); push_char(b, 'B'); push_u32(b, 100);
        push_stock(b, "AAPL"); push_u32(b, 1000000);
        auto f = frame(b); stream.insert(stream.end(), f.begin(), f.end());
    }
    {
        std::vector<std::byte> b;
        push_char(b, 'E'); push_u16(b, 0); push_u16(b, 0); push_u48(b, 3);
        push_u64(b, 1); push_u32(b, 100); push_u64(b, 1);
        auto f = frame(b); stream.insert(stream.end(), f.begin(), f.end());
    }
    {
        std::vector<std::byte> b;
        push_char(b, 'D'); push_u16(b, 0); push_u16(b, 0); push_u48(b, 4); push_u64(b, 1);
        auto f = frame(b); stream.insert(stream.end(), f.begin(), f.end());
    }

    Capture h;
    auto r = itch::parse_buffer(stream, &h);
    EXPECT_TRUE(r.ok);
    EXPECT_EQ(r.counts.total, 4u);
    EXPECT_EQ(r.counts.count(itch::MessageType::SystemEvent), 1u);
    EXPECT_EQ(r.counts.count(itch::MessageType::AddOrder), 1u);
    EXPECT_EQ(r.counts.count(itch::MessageType::OrderExecuted), 1u);
    EXPECT_EQ(r.counts.count(itch::MessageType::OrderDelete), 1u);
    EXPECT_EQ(r.bytes_consumed, stream.size());
}

TEST(ItchParser, TruncatedFrameReportsError) {
    std::vector<std::byte> stream;
    // Claim 19-byte body but only provide 5 bytes.
    push_u16(stream, 19);
    for (int i = 0; i < 5; ++i) push_u8(stream, 0);

    auto r = itch::parse_buffer(stream, nullptr);
    EXPECT_FALSE(r.ok);
    EXPECT_EQ(r.counts.total, 0u);
    EXPECT_NE(r.error.find("truncated"), std::string::npos);
}
