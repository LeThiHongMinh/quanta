// Unit tests for lob::LobHandler (M2 LOB + queue-position tracking).
//
// Tests verify:
//   - shares_ahead recorded correctly for first vs. subsequent orders at a level
//   - execution: fills emitted, order/level state updated
//   - cancel: partial and full
//   - delete: removes order and level
//   - replace: loses queue priority (new order goes to back)
//   - multi-symbol isolation
//   - both sides are tracked independently

#include "lob/book.hpp"
#include "itch/types.hpp"

#include <gtest/gtest.h>

// ── helpers to build ITCH message structs ──────────────────────────────────

static itch::AddOrder make_add(
    std::uint64_t ref, char side, std::uint32_t shares, itch::Price price,
    std::uint16_t locate = 1, itch::Timestamp ts = 0)
{
    itch::AddOrder m{};
    m.timestamp     = ts;
    m.stock_locate  = locate;
    m.order_ref     = ref;
    m.side          = side;
    m.shares        = shares;
    m.price         = price;
    return m;
}

static itch::OrderExecuted make_exec(
    std::uint64_t ref, std::uint32_t shares,
    std::uint64_t match = 0, itch::Timestamp ts = 1000)
{
    itch::OrderExecuted m{};
    m.timestamp       = ts;
    m.order_ref       = ref;
    m.executed_shares = shares;
    m.match_number    = match;
    return m;
}

static itch::OrderExecutedWithPrice make_exec_price(
    std::uint64_t ref, std::uint32_t shares, itch::Price px,
    char printable, std::uint64_t match = 0, itch::Timestamp ts = 1000)
{
    itch::OrderExecutedWithPrice m{};
    m.base.timestamp       = ts;
    m.base.order_ref       = ref;
    m.base.executed_shares = shares;
    m.base.match_number    = match;
    m.printable            = printable;
    m.execution_price      = px;
    return m;
}

static itch::OrderCancel make_cancel(std::uint64_t ref, std::uint32_t cancelled,
                                      std::uint16_t locate = 1)
{
    itch::OrderCancel m{};
    m.stock_locate      = locate;
    m.order_ref         = ref;
    m.cancelled_shares  = cancelled;
    return m;
}

static itch::OrderDelete make_delete(std::uint64_t ref, std::uint16_t locate = 1) {
    itch::OrderDelete m{};
    m.stock_locate = locate;
    m.order_ref    = ref;
    return m;
}

static itch::OrderReplace make_replace(
    std::uint64_t old_ref, std::uint64_t new_ref,
    std::uint32_t shares, itch::Price price, std::uint16_t locate = 1)
{
    itch::OrderReplace m{};
    m.stock_locate       = locate;
    m.original_order_ref = old_ref;
    m.new_order_ref      = new_ref;
    m.shares             = shares;
    m.price              = price;
    return m;
}

// ── tests ──────────────────────────────────────────────────────────────────

TEST(LobBook, FirstOrderAtLevel_ZeroSharesAhead) {
    lob::LobHandler h;
    h.on_add_order(make_add(1, 'B', 100, 10000));
    ASSERT_EQ(h.live_order_count(), 1u);

    // Execute to retrieve shares_ahead via fill.
    h.on_order_executed(make_exec(1, 100));
    ASSERT_EQ(h.fills.size(), 1u);
    EXPECT_EQ(h.fills[0].shares_ahead, 0u);
    EXPECT_EQ(h.fills[0].original_shares, 100u);
    EXPECT_EQ(h.live_order_count(), 0u); // fully filled — removed
}

TEST(LobBook, SecondOrderAtSameLevel_SharesAheadEqualsFirst) {
    lob::LobHandler h;
    h.on_add_order(make_add(1, 'B', 100, 10000));
    h.on_add_order(make_add(2, 'B', 200, 10000));

    // Order 2 was submitted when 100 shares were already at the level.
    h.on_order_executed(make_exec(2, 200));
    ASSERT_EQ(h.fills.size(), 1u);
    EXPECT_EQ(h.fills[0].order_ref,    2u);
    EXPECT_EQ(h.fills[0].shares_ahead, 100u);
}

TEST(LobBook, ThirdOrderAtLevel_SharesAheadAccumulates) {
    lob::LobHandler h;
    h.on_add_order(make_add(1, 'B', 100, 10000));
    h.on_add_order(make_add(2, 'B', 200, 10000));
    h.on_add_order(make_add(3, 'B',  50, 10000));

    h.on_order_executed(make_exec(3, 50));
    ASSERT_EQ(h.fills.size(), 1u);
    EXPECT_EQ(h.fills[0].shares_ahead, 300u); // 100 + 200
}

TEST(LobBook, PartialFill_OrderRemainsLive) {
    lob::LobHandler h;
    h.on_add_order(make_add(1, 'S', 500, 20000));

    h.on_order_executed(make_exec(1, 200));
    EXPECT_EQ(h.live_order_count(), 1u); // still has 300 remaining
    EXPECT_EQ(h.fills.size(), 1u);
    EXPECT_EQ(h.fills[0].executed_shares, 200u);
}

TEST(LobBook, FullFill_OrderRemovedFromTable) {
    lob::LobHandler h;
    h.on_add_order(make_add(1, 'S', 100, 20000));
    h.on_order_executed(make_exec(1, 100));

    EXPECT_EQ(h.live_order_count(), 0u);
    EXPECT_EQ(h.fills.size(), 1u);
}

TEST(LobBook, Execute_UnknownOrder_NoFillEmitted) {
    lob::LobHandler h;
    h.on_order_executed(make_exec(999, 100));
    EXPECT_TRUE(h.fills.empty());
}

TEST(LobBook, Cancel_Partial_ReducesLevelAndOrder) {
    lob::LobHandler h;
    h.on_add_order(make_add(1, 'B', 300, 10000));
    h.on_order_executed(make_exec(2, 50)); // unknown — no-op
    h.on_order_cancel(make_cancel(1, 100));

    // Order 1 remaining = 200; level = 200.
    // A subsequent fill on order 1 should still work.
    h.on_order_executed(make_exec(1, 200));
    ASSERT_EQ(h.fills.size(), 1u);
    EXPECT_EQ(h.fills[0].executed_shares, 200u);
    EXPECT_EQ(h.live_order_count(), 0u);
}

TEST(LobBook, Cancel_FullCancel_OrderRemoved) {
    lob::LobHandler h;
    h.on_add_order(make_add(1, 'S', 100, 50000));
    h.on_order_cancel(make_cancel(1, 100));

    EXPECT_EQ(h.live_order_count(), 0u);
    EXPECT_TRUE(h.fills.empty());
}

TEST(LobBook, Delete_RemovesOrderAndLevel) {
    lob::LobHandler h;
    h.on_add_order(make_add(1, 'B', 100, 10000));
    h.on_add_order(make_add(2, 'B', 200, 10000));
    h.on_order_delete(make_delete(1));

    EXPECT_EQ(h.live_order_count(), 1u); // only order 2 remains

    // After deleting order 1, executing order 2 should still work.
    h.on_order_executed(make_exec(2, 200));
    EXPECT_EQ(h.fills.size(), 1u);
    EXPECT_EQ(h.live_order_count(), 0u);
}

TEST(LobBook, Replace_NewOrderGoesToBackOfQueue) {
    lob::LobHandler h;
    // Two orders at price 10000.
    h.on_add_order(make_add(1, 'B', 100, 10000)); // level = 100
    h.on_add_order(make_add(2, 'B',  50, 10000)); // order 2 shares_ahead = 100; level = 150

    // Replace order 1 (loses queue priority).
    h.on_order_replace(make_replace(1, 3, 80, 10000));
    // After delete of 1: level = 50 (only order 2).
    // After add of 3 (80 shares): level = 130; order 3 shares_ahead = 50.

    h.on_order_executed(make_exec(3, 80));
    ASSERT_EQ(h.fills.size(), 1u);
    EXPECT_EQ(h.fills[0].order_ref,    3u);
    EXPECT_EQ(h.fills[0].shares_ahead, 50u); // behind order 2
}

TEST(LobBook, Replace_NewPriceLevel_ZeroSharesAhead) {
    lob::LobHandler h;
    h.on_add_order(make_add(1, 'B', 100, 10000));
    // Replace to a different (empty) price level.
    h.on_order_replace(make_replace(1, 2, 80, 11000));

    h.on_order_executed(make_exec(2, 80));
    ASSERT_EQ(h.fills.size(), 1u);
    EXPECT_EQ(h.fills[0].shares_ahead, 0u); // first at new level
}

TEST(LobBook, BothSides_TrackedIndependently) {
    lob::LobHandler h;
    // Bid at 10000, ask at 11000, same stock.
    h.on_add_order(make_add(1, 'B', 100, 10000));
    h.on_add_order(make_add(2, 'B', 200, 10000));
    h.on_add_order(make_add(3, 'S', 150, 11000));

    // Order 2 (bid) should have 100 shares ahead (only from bid side).
    h.on_order_executed(make_exec(2, 200));
    EXPECT_EQ(h.fills.back().shares_ahead, 100u);

    // Order 3 (ask) should have 0 shares ahead (first on ask side at 11000).
    h.on_order_executed(make_exec(3, 150));
    EXPECT_EQ(h.fills.back().shares_ahead, 0u);
}

TEST(LobBook, MultipleSymbols_Isolated) {
    lob::LobHandler h;
    constexpr std::uint16_t AAPL = 1;
    constexpr std::uint16_t MSFT = 2;
    const itch::Price px = 10000;

    // Same price, different symbols: levels should be independent.
    h.on_add_order(make_add(1, 'B', 100, px, AAPL));
    h.on_add_order(make_add(2, 'B', 200, px, MSFT));
    h.on_add_order(make_add(3, 'B',  50, px, AAPL)); // behind AAPL order 1 only

    h.on_order_executed(make_exec(3, 50));
    ASSERT_EQ(h.fills.size(), 1u);
    EXPECT_EQ(h.fills[0].stock_locate, AAPL);
    EXPECT_EQ(h.fills[0].shares_ahead, 100u); // not contaminated by MSFT's 200
}

TEST(LobBook, FillMetadata_Correct) {
    lob::LobHandler h;
    h.on_add_order(make_add(42, 'S', 300, 55000, /*locate=*/7, /*ts=*/500));

    h.on_order_executed(make_exec(42, 100, /*match=*/99, /*ts=*/1234));
    ASSERT_EQ(h.fills.size(), 1u);
    const auto& f = h.fills[0];
    EXPECT_EQ(f.ts_ns,           1234u);
    EXPECT_EQ(f.order_ref,       42u);
    EXPECT_EQ(f.executed_shares, 100u);
    EXPECT_EQ(f.match_number,    99u);
    EXPECT_EQ(f.stock_locate,    7u);
    EXPECT_EQ(f.side,            'S');
    EXPECT_EQ(f.price,           55000u);
    EXPECT_EQ(f.original_shares, 300u);
}

TEST(LobBook, ExecutedWithPrice_Printable_EmitsFill) {
    lob::LobHandler h;
    h.on_add_order(make_add(1, 'B', 100, 10000));
    h.on_order_executed_with_price(make_exec_price(1, 100, 10100, 'Y'));

    EXPECT_EQ(h.fills.size(), 1u);
    EXPECT_EQ(h.live_order_count(), 0u);
}

TEST(LobBook, ExecutedWithPrice_NonPrintable_NoFillButStateUpdated) {
    lob::LobHandler h;
    h.on_add_order(make_add(1, 'B', 100, 10000));
    h.on_order_executed_with_price(make_exec_price(1, 100, 10100, 'N'));

    // No fill recorded (internalized), but order is consumed.
    EXPECT_TRUE(h.fills.empty());
    EXPECT_EQ(h.live_order_count(), 0u);
}

TEST(LobBook, AddOrderMPID_TreatedLikeAddOrder) {
    lob::LobHandler h;
    itch::AddOrderMPID mpid{};
    mpid.base = make_add(1, 'B', 100, 10000);

    h.on_add_order_mpid(mpid);
    EXPECT_EQ(h.live_order_count(), 1u);

    h.on_order_executed(make_exec(1, 100));
    ASSERT_EQ(h.fills.size(), 1u);
    EXPECT_EQ(h.fills[0].shares_ahead, 0u);
}
