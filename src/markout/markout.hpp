// Markout computation for the queue-position adverse-selection study.
//
// "Markout" at horizon H = the price impact of a passive fill, measured H
// nanoseconds after the fill, in basis points:
//
//   markout_bps = direction × (mid(T+H) − fill_price) / fill_price × 10 000
//
// where direction = +1 for passive buys, −1 for passive sells.
//
// Negative markout = adverse selection (market moved against you after fill).
// The finding of interest: markout degrades as shares_ahead increases.
//
// Call compute_markouts() AFTER parse_file() returns — mid history must be
// complete before backward-looking lookups are valid.

#pragma once

#include "itch/types.hpp"
#include "lob/book.hpp"

#include <iosfwd>
#include <vector>

namespace markout {

// Standard horizons (nanoseconds).
inline constexpr itch::Timestamp kHorizon1s  = 1'000'000'000ULL;
inline constexpr itch::Timestamp kHorizon10s = 10'000'000'000ULL;
inline constexpr itch::Timestamp kHorizon60s = 60'000'000'000ULL;

// One row in the markout output table.
struct MarkoutRecord {
    // ── fill fields ────────────────────────────────────────────────────────
    itch::Timestamp  ts_ns;
    std::uint64_t    order_ref;
    std::uint32_t    executed_shares;
    std::uint64_t    match_number;
    std::uint16_t    stock_locate;
    char             side;             // 'B' or 'S'
    itch::Price      price;            // raw ITCH units (÷10000 for USD)
    std::uint32_t    shares_ahead;     // queue depth at submission
    std::uint32_t    original_shares;  // order size at submission

    // ── markout (bps) ─────────────────────────────────────────────────────
    // NaN when no BBO snapshot exists at or after ts_ns + horizon.
    double markout_1s_bps;
    double markout_10s_bps;
    double markout_60s_bps;
};

// Compute markout for every fill using the BBO snapshot history recorded by
// the LOB replay. The lob object must have been fully replayed.
std::vector<MarkoutRecord> compute_markouts(const std::vector<lob::FillEvent>& fills,
                                            const lob::LobHandler& lob);

// Write records as CSV (with header) to `out`.
// price_usd column = price / 10000.0 for readability.
void write_csv(const std::vector<MarkoutRecord>& records, std::ostream& out);

}  // namespace markout
