#include "lob/book.hpp"

#include <algorithm>
#include <iterator>

namespace lob {

// ── symbol directory ────────────────────────────────────────────────────────

void LobHandler::on_stock_directory(const itch::StockDirectory& msg) {
    // Strip trailing ASCII spaces from the 8-char stock field.
    std::string sym(msg.stock.data(), 8);
    const auto last = sym.find_last_not_of(' ');
    if (last != std::string::npos) sym.resize(last + 1);
    else sym.clear();

    symbol_map_[msg.stock_locate] = sym;
    locate_map_[sym]              = msg.stock_locate;
}

std::string LobHandler::symbol(std::uint16_t loc) const {
    auto it = symbol_map_.find(loc);
    return it != symbol_map_.end() ? it->second : std::string{};
}

std::uint16_t LobHandler::locate(std::string_view sym) const {
    auto it = locate_map_.find(std::string(sym));
    return it != locate_map_.end() ? it->second : 0u;
}

// ── internal helpers ────────────────────────────────────────────────────────


void LobHandler::do_add(const itch::AddOrder& msg) {
    auto& side_levels = levels_[msg.stock_locate][side_idx(msg.side)];

    // emplace returns (iterator, inserted). If the price level already exists,
    // inserted == false and we read the current total as shares_ahead.
    auto [lit, inserted] = side_levels.emplace(msg.price, std::uint32_t{0});
    const std::uint32_t ahead = inserted ? 0u : lit->second;
    lit->second += msg.shares;

    order_table_.emplace(msg.order_ref, OrderEntry{
        .stock_locate    = msg.stock_locate,
        .side            = msg.side,
        .remaining       = msg.shares,
        .price           = msg.price,
        .shares_ahead    = ahead,
        .original_shares = msg.shares,
        .ts_ns           = msg.timestamp,
    });

    update_bbo(msg.stock_locate, msg.timestamp);
}

std::optional<FillEvent> LobHandler::do_execute(
    std::uint64_t   order_ref,
    std::uint32_t   exec_shares,
    std::uint64_t   match_number,
    itch::Timestamp ts_ns)
{
    auto oit = order_table_.find(order_ref);
    if (oit == order_table_.end()) return std::nullopt;

    OrderEntry& e = oit->second;
    exec_shares = std::min(exec_shares, e.remaining);
    e.remaining -= exec_shares;

    // Reduce the price-level aggregate.
    auto& side_levels = levels_[e.stock_locate][side_idx(e.side)];
    if (auto lit = side_levels.find(e.price); lit != side_levels.end()) {
        lit->second -= std::min(exec_shares, lit->second);
        if (lit->second == 0) side_levels.erase(lit);
    }

    FillEvent fill{
        .ts_ns           = ts_ns,
        .order_ref       = order_ref,
        .executed_shares = exec_shares,
        .match_number    = match_number,
        .stock_locate    = e.stock_locate,
        .side            = e.side,
        .price           = e.price,
        .shares_ahead    = e.shares_ahead,
        .original_shares = e.original_shares,
    };

    // Capture before possible erase.
    const auto loc = e.stock_locate;
    if (e.remaining == 0) order_table_.erase(oit);

    update_bbo(loc, ts_ns);

    return fill;
}

void LobHandler::do_cancel(std::uint64_t order_ref, std::uint32_t cancelled_shares,
                            itch::Timestamp ts_ns) {
    auto oit = order_table_.find(order_ref);
    if (oit == order_table_.end()) return;

    OrderEntry& e = oit->second;
    cancelled_shares = std::min(cancelled_shares, e.remaining);
    e.remaining -= cancelled_shares;

    auto& side_levels = levels_[e.stock_locate][side_idx(e.side)];
    if (auto lit = side_levels.find(e.price); lit != side_levels.end()) {
        lit->second -= std::min(cancelled_shares, lit->second);
        if (lit->second == 0) side_levels.erase(lit);
    }

    const auto loc = e.stock_locate;
    if (e.remaining == 0) order_table_.erase(oit);

    update_bbo(loc, ts_ns);
}

void LobHandler::do_delete(std::uint64_t order_ref, itch::Timestamp ts_ns) {
    auto oit = order_table_.find(order_ref);
    if (oit == order_table_.end()) return;

    OrderEntry& e = oit->second;
    const auto loc = e.stock_locate;
    auto& side_levels = levels_[e.stock_locate][side_idx(e.side)];
    if (auto lit = side_levels.find(e.price); lit != side_levels.end()) {
        lit->second -= std::min(e.remaining, lit->second);
        if (lit->second == 0) side_levels.erase(lit);
    }

    order_table_.erase(oit);

    update_bbo(loc, ts_ns);
}

// ── MessageHandler overrides ────────────────────────────────────────────────

void LobHandler::on_add_order(const itch::AddOrder& msg) {
    do_add(msg);
}

void LobHandler::on_add_order_mpid(const itch::AddOrderMPID& msg) {
    do_add(msg.base);
}

void LobHandler::on_order_executed(const itch::OrderExecuted& msg) {
    auto fill = do_execute(msg.order_ref, msg.executed_shares,
                           msg.match_number, msg.timestamp);
    if (fill) fills.push_back(*fill);
}

void LobHandler::on_order_executed_with_price(const itch::OrderExecutedWithPrice& msg) {
    // Always apply to order state (both printable and non-printable consume shares).
    auto fill = do_execute(msg.base.order_ref, msg.base.executed_shares,
                           msg.base.match_number, msg.base.timestamp);
    // Only record printable (on-exchange) executions in the fills dataset.
    if (fill && msg.printable == 'Y') fills.push_back(*fill);
}

void LobHandler::on_order_cancel(const itch::OrderCancel& msg) {
    do_cancel(msg.order_ref, msg.cancelled_shares, msg.timestamp);
}

void LobHandler::on_order_delete(const itch::OrderDelete& msg) {
    do_delete(msg.order_ref, msg.timestamp);
}

void LobHandler::on_order_replace(const itch::OrderReplace& msg) {
    // Per ITCH 5.0 spec: Replace = delete original + add new at new price/size,
    // losing queue priority. The new order goes to the back of the new queue.
    auto oit = order_table_.find(msg.original_order_ref);
    if (oit == order_table_.end()) return; // pre-open order, ignore

    // Capture fields needed for the new AddOrder before erasing.
    const auto stock_locate = oit->second.stock_locate;
    const auto side         = oit->second.side;

    do_delete(msg.original_order_ref, msg.timestamp);

    // Synthesise an AddOrder for the replacement order.
    itch::AddOrder neo{};
    neo.timestamp        = msg.timestamp;
    neo.stock_locate     = stock_locate;
    neo.tracking_number  = msg.tracking_number;
    neo.order_ref        = msg.new_order_ref;
    neo.side             = side;
    neo.shares           = msg.shares;
    neo.price            = msg.price;
    // neo.stock not needed — LOB keyed on stock_locate

    do_add(neo);
}

// ── mid-price tracking ──────────────────────────────────────────────────────

void LobHandler::update_bbo(std::uint16_t loc, itch::Timestamp ts_ns) {
    auto lit = levels_.find(loc);
    if (lit == levels_.end()) return;

    const auto& bid_map = lit->second[0]; // side 0 = bid
    const auto& ask_map = lit->second[1]; // side 1 = ask

    const itch::Price new_bid = bid_map.empty() ? 0u : bid_map.rbegin()->first;
    const itch::Price new_ask = ask_map.empty() ? 0u : ask_map.begin()->first;

    auto& state = bbo_[loc];
    if (new_bid == state.bid && new_ask == state.ask) return; // BBO unchanged

    state.bid = new_bid;
    state.ask = new_ask;

    // Only record a mid snapshot when both sides are non-empty and uncrossed.
    if (new_bid > 0 && new_ask > 0 && new_bid < new_ask) {
        state.history.push_back({ts_ns, (new_bid + new_ask) / 2u});
    }
}

std::optional<std::uint32_t>
LobHandler::mid_at(std::uint16_t loc, itch::Timestamp ts_ns) const noexcept {
    auto it = bbo_.find(loc);
    if (it == bbo_.end()) return std::nullopt;

    const auto& hist = it->second.history;
    if (hist.empty()) return std::nullopt;

    // Binary-search for the first snapshot at or after ts_ns.
    const auto pos = std::lower_bound(hist.begin(), hist.end(), ts_ns,
        [](const MidSnapshot& s, itch::Timestamp t) { return s.ts_ns < t; });

    if (pos == hist.end()) return std::nullopt;
    return pos->mid_raw;
}

const std::vector<MidSnapshot>*
LobHandler::mid_history(std::uint16_t loc) const noexcept {
    auto it = bbo_.find(loc);
    if (it == bbo_.end()) return nullptr;
    return &it->second.history;
}

}  // namespace lob
