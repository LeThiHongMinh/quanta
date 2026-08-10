// Streaming ITCH 5.0 BinaryFILE parser.
//
// Input is the on-disk concatenation of [u16 BE length][1B type][body...] frames.
// The parser is non-allocating on the hot path and dispatches via a visitor.
//
// Day-1 scope: decode S, R, A, F, E, C, X, D, U into their typed structs and
// count every type (handled or not). Unhandled types are skipped using the
// length prefix; this lets us reconcile against published per-day totals.

#pragma once

#include "itch/types.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

namespace itch {

// Counts indexed by raw type byte (0..255). 256 slots is sufficient and avoids
// branching on the type enum.
struct MessageCounts {
    std::array<std::uint64_t, 256> by_type{};
    std::uint64_t total = 0;

    [[nodiscard]] std::uint64_t count(MessageType t) const noexcept {
        return by_type[static_cast<std::uint8_t>(t)];
    }
};

// Result of a parse run.
struct ParseResult {
    MessageCounts counts;
    std::uint64_t bytes_consumed = 0;
    bool          ok = true;
    std::string   error;   // set when ok == false
};

// Visitor interface: the parser calls the matching on_* hook for each handled
// message. Unhandled messages bump the count and otherwise pass silently.
//
// All hooks have a default no-op body so consumers override only what they
// need (Day 1: the parse_itch CLI overrides none, it just wants counts).
struct MessageHandler {
    virtual ~MessageHandler() = default;

    virtual void on_system_event(const SystemEvent&) {}
    virtual void on_stock_directory(const StockDirectory&) {}
    virtual void on_add_order(const AddOrder&) {}
    virtual void on_add_order_mpid(const AddOrderMPID&) {}
    virtual void on_order_executed(const OrderExecuted&) {}
    virtual void on_order_executed_with_price(const OrderExecutedWithPrice&) {}
    virtual void on_order_cancel(const OrderCancel&) {}
    virtual void on_order_delete(const OrderDelete&) {}
    virtual void on_order_replace(const OrderReplace&) {}

    // Catch-all: every message (handled or not) calls this BEFORE the typed
    // hook. Useful for global accounting; default no-op.
    virtual void on_any(MessageType, std::span<const std::byte>) {}
};

// Parse the buffer end-to-end. `handler` may be null if only counts are
// desired. Returns on EOF or first framing error.
ParseResult parse_buffer(std::span<const std::byte> buf,
                         MessageHandler* handler);

// Convenience: open a file, mmap it, parse it. Returns ok=false with an
// `error` message on IO failure.
ParseResult parse_file(const std::string& path, MessageHandler* handler);

}  // namespace itch
