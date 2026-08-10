#include "markout/markout.hpp"

#include <cmath>
#include <limits>
#include <ostream>

namespace markout {

namespace {

// markout_bps for a single (fill, mid) pair.
// direction: +1 for passive buy ('B'), -1 for passive sell ('S').
// Negative result means adverse selection.
double calc_bps(char side, itch::Price fill_price, std::uint32_t mid_raw) noexcept {
    if (fill_price == 0) return std::numeric_limits<double>::quiet_NaN();
    const double direction = (side == 'B') ? 1.0 : -1.0;
    return direction
           * (static_cast<double>(mid_raw) - static_cast<double>(fill_price))
           / static_cast<double>(fill_price)
           * 10'000.0;
}

} // namespace

std::vector<MarkoutRecord> compute_markouts(const std::vector<lob::FillEvent>& fills,
                                            const lob::LobHandler& lob) {
    constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();

    std::vector<MarkoutRecord> result;
    result.reserve(fills.size());

    for (const auto& f : fills) {
        const auto m1  = lob.mid_at(f.stock_locate, f.ts_ns + kHorizon1s);
        const auto m10 = lob.mid_at(f.stock_locate, f.ts_ns + kHorizon10s);
        const auto m60 = lob.mid_at(f.stock_locate, f.ts_ns + kHorizon60s);

        result.push_back(MarkoutRecord{
            .ts_ns           = f.ts_ns,
            .order_ref       = f.order_ref,
            .executed_shares = f.executed_shares,
            .match_number    = f.match_number,
            .stock_locate    = f.stock_locate,
            .side            = f.side,
            .price           = f.price,
            .shares_ahead    = f.shares_ahead,
            .original_shares = f.original_shares,
            .markout_1s_bps  = m1  ? calc_bps(f.side, f.price, *m1)  : kNaN,
            .markout_10s_bps = m10 ? calc_bps(f.side, f.price, *m10) : kNaN,
            .markout_60s_bps = m60 ? calc_bps(f.side, f.price, *m60) : kNaN,
        });
    }

    return result;
}

void write_csv(const std::vector<MarkoutRecord>& records, std::ostream& out) {
    out << "ts_ns,stock_locate,side,price_usd,shares_ahead,original_shares,"
           "executed_shares,markout_1s_bps,markout_10s_bps,markout_60s_bps\n";

    auto write_double = [&](double v) {
        if (std::isnan(v)) out << "nan";
        else               out << v;
    };

    for (const auto& r : records) {
        out << r.ts_ns           << ','
            << r.stock_locate    << ','
            << r.side            << ','
            << (r.price / 10'000.0) << ','
            << r.shares_ahead    << ','
            << r.original_shares << ','
            << r.executed_shares << ',';
        write_double(r.markout_1s_bps);  out << ',';
        write_double(r.markout_10s_bps); out << ',';
        write_double(r.markout_60s_bps); out << '\n';
    }
}

}  // namespace markout
