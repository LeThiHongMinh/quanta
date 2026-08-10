// Limit order book for NASDAQ ITCH 5.0 with queue-position tracking.
//
// Purpose (M2): maintain full multi-symbol LOB state from a replay stream and
// emit a FillEvent for every exchange fill, annotated with the number of
// shares ahead of the filled order at the time it was *submitted*.
//
// Queue-position metric:
//   shares_ahead = Σ remaining_shares of all orders at the same (symbol, side,
//   price) that arrived BEFORE this order.
// This is recorded once at AddOrder time and never changed; it represents the
// queue depth the order had to work through before reaching the front.
//
// Design constraints:
//   - Single-threaded replay; no synchronisation.
//   - Non-allocating hot path beyond the STL containers themselves.
//   - Implements itch::MessageHandler so it can be passed directly to
//     parse_buffer / parse_file.

#pragma once

#include "itch/parser.hpp"
#include "itch/types.hpp"

#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <unordered_map>
#include <vector>

namespace lob {

// Emitted for every exchange fill seen in the ITCH stream.
// OrderExecutedWithPrice with printable='N' (internalized) is applied to order
// state but NOT pushed to fills — only on-exchange fills are included.
struct FillEvent {
    itch::Timestamp  ts_ns;            // fill timestamp (ns since midnight ET)
    std::uint64_t    order_ref;
    std::uint32_t    executed_shares;
    std::uint64_t    match_number;
    std::uint16_t    stock_locate;
    char             side;             // 'B' or 'S'
    itch::Price      price;            // raw ITCH price (÷10000 for USD)
    std::uint32_t    shares_ahead;     // queue depth at submission — key metric
    std::uint32_t    original_shares;  // order size at submission
};

// Mid-price snapshot recorded whenever the best bid or best ask changes.
// Used by the markout module to look up post-fill mid-prices.
struct MidSnapshot {
    itch::Timestamp  ts_ns;
    std::uint32_t    mid_raw; // (best_bid + best_ask) / 2, raw ITCH units
};

// Tracks multi-symbol LOB state for a single ITCH session.
// Feed to itch::parse_buffer / parse_file as a MessageHandler.
class LobHandler : public itch::MessageHandler {
public:
    // All on-exchange fills, in chronological order.
    std::vector<FillEvent> fills;

    void on_stock_directory(const itch::StockDirectory&) override;
    void on_add_order(const itch::AddOrder&) override;
    void on_add_order_mpid(const itch::AddOrderMPID&) override;
    void on_order_executed(const itch::OrderExecuted&) override;
    void on_order_executed_with_price(const itch::OrderExecutedWithPrice&) override;
    void on_order_cancel(const itch::OrderCancel&) override;
    void on_order_delete(const itch::OrderDelete&) override;
    void on_order_replace(const itch::OrderReplace&) override;

    // Diagnostics.
    [[nodiscard]] std::size_t live_order_count() const noexcept {
        return order_table_.size();
    }
    [[nodiscard]] std::size_t symbol_count() const noexcept {
        return levels_.size();
    }

    // Symbol lookup — populated from StockDirectory messages.
    // Returns empty string if locate not seen.
    [[nodiscard]] std::string symbol(std::uint16_t stock_locate) const;
    [[nodiscard]] std::uint16_t locate(std::string_view sym) const; // 0 if not found
    [[nodiscard]] const std::unordered_map<std::uint16_t, std::string>&
    symbol_map() const noexcept { return symbol_map_; }

    // Returns the mid-price at the first BBO snapshot whose timestamp is
    // >= ts_ns for the given stock_locate. Returns nullopt if no such snapshot
    // exists (one-sided book, or ts_ns is beyond the last recorded snapshot).
    [[nodiscard]] std::optional<std::uint32_t>
    mid_at(std::uint16_t stock_locate, itch::Timestamp ts_ns) const noexcept;

    // Raw access for tests and analysis.
    [[nodiscard]] const std::vector<MidSnapshot>*
    mid_history(std::uint16_t stock_locate) const noexcept;

private:
    // Per-order state, keyed by order_ref.
    struct OrderEntry {
        std::uint16_t   stock_locate;
        char            side;
        std::uint32_t   remaining;       // shares still live
        itch::Price     price;
        std::uint32_t   shares_ahead;    // captured at add time
        std::uint32_t   original_shares;
        itch::Timestamp ts_ns;
    };

    // levels_[stock_locate][side_idx][price] = Σ remaining shares
    // side_idx: 0 = bid ('B'), 1 = ask ('S')
    std::unordered_map<
        std::uint16_t,
        std::array<std::map<itch::Price, std::uint32_t>, 2>
    > levels_;

    std::unordered_map<std::uint64_t, OrderEntry> order_table_;

    // Symbol <-> locate mapping from StockDirectory messages.
    std::unordered_map<std::uint16_t, std::string> symbol_map_;
    std::unordered_map<std::string,   std::uint16_t> locate_map_;

    static constexpr std::size_t side_idx(char side) noexcept {
        return side == 'B' ? 0u : 1u;
    }

    void do_add(const itch::AddOrder& msg);

    // Returns the FillEvent if the order was known; nullopt for unknown orders
    // (pre-open book orders not present in this file's Add stream).
    std::optional<FillEvent> do_execute(std::uint64_t    order_ref,
                                        std::uint32_t    exec_shares,
                                        std::uint64_t    match_number,
                                        itch::Timestamp  ts_ns);

    void do_cancel(std::uint64_t order_ref, std::uint32_t cancelled_shares,
                   itch::Timestamp ts_ns);
    void do_delete(std::uint64_t order_ref, itch::Timestamp ts_ns);

    // BBO / mid tracking ───────────────────────────────────────────────────
    struct BBOState {
        itch::Price              bid = 0; // 0 = empty side
        itch::Price              ask = 0;
        std::vector<MidSnapshot> history;
    };
    std::unordered_map<std::uint16_t, BBOState> bbo_;

    // Called after every book-mutating operation. Appends a MidSnapshot only
    // when the BBO changes and both sides are non-empty.
    void update_bbo(std::uint16_t stock_locate, itch::Timestamp ts_ns);
};

}  // namespace lob
