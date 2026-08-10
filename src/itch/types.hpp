// ITCH 5.0 message type tags and fixed-size message layouts.
//
// Reference: NASDAQ TotalView-ITCH 5.0 specification.
// All multi-byte integers in the wire format are big-endian.
//
// Day-1 scope (per docs/PROJECT_PLAN.md §Sprint Day 1):
//   parsed in full: S, R, A, F, E, C, X, D, U
//   counted only:   all other types (so totals reconcile with NASDAQ summaries)
//
// Each on-wire message is preceded by a 2-byte big-endian length prefix in the
// BinaryFILE container; the first byte of the message body is the type tag.

#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace itch {

// Type tags. Names mirror the spec's section numbering; we use enum class to
// avoid leaking single-letter identifiers into the global namespace.
enum class MessageType : std::uint8_t {
    SystemEvent              = 'S',
    StockDirectory           = 'R',
    StockTradingAction       = 'H',
    RegSHORestriction        = 'Y',
    MarketParticipantPos     = 'L',
    MWCBDeclineLevel         = 'V',
    MWCBStatus               = 'W',
    IPOQuotingPeriod         = 'K',
    LULDAuctionCollar        = 'J',
    OperationalHalt          = 'h',
    AddOrder                 = 'A',
    AddOrderMPID             = 'F',
    OrderExecuted            = 'E',
    OrderExecutedWithPrice   = 'C',
    OrderCancel              = 'X',
    OrderDelete              = 'D',
    OrderReplace             = 'U',
    TradeNonCross            = 'P',
    CrossTrade               = 'Q',
    BrokenTrade              = 'B',
    NOII                     = 'I',
    RPII                     = 'N',
    DirectListingDiscovery   = 'O',
};

// Expected total message length on the wire (including the 1-byte type tag,
// NOT including the 2-byte length prefix). Source: NASDAQ ITCH 5.0 spec.
// 0 means "variable / unhandled in this build"; the parser uses the length
// prefix as ground truth and only consults this for sanity assertions.
constexpr std::uint16_t expected_length(MessageType t) noexcept {
    switch (t) {
        case MessageType::SystemEvent:            return 12;
        case MessageType::StockDirectory:         return 39;
        case MessageType::StockTradingAction:     return 25;
        case MessageType::RegSHORestriction:      return 20;
        case MessageType::MarketParticipantPos:   return 26;
        case MessageType::MWCBDeclineLevel:       return 35;
        case MessageType::MWCBStatus:             return 12;
        case MessageType::IPOQuotingPeriod:       return 28;
        case MessageType::LULDAuctionCollar:      return 35;
        case MessageType::OperationalHalt:        return 21;
        case MessageType::AddOrder:               return 36;
        case MessageType::AddOrderMPID:           return 40;
        case MessageType::OrderExecuted:          return 31;
        case MessageType::OrderExecutedWithPrice: return 36;
        case MessageType::OrderCancel:            return 23;
        case MessageType::OrderDelete:            return 19;
        case MessageType::OrderReplace:           return 35;
        case MessageType::TradeNonCross:          return 44;
        case MessageType::CrossTrade:             return 40;
        case MessageType::BrokenTrade:            return 19;
        case MessageType::NOII:                   return 50;
        case MessageType::RPII:                   return 20;
        case MessageType::DirectListingDiscovery: return 48;
    }
    return 0;
}

// 48-bit nanosecond timestamp since midnight (Eastern), stored big-endian on
// the wire. We widen to uint64_t for downstream use.
using Timestamp = std::uint64_t;

// 8-byte stock symbol, ASCII, space-padded. Kept as a fixed array so we can
// hash it without allocating; downstream code can wrap in a string_view.
using Stock = std::array<char, 8>;

// Prices in ITCH 5.0 are 4-byte unsigned fixed-point with 4 implied decimals
// (i.e., divide by 10'000 for dollars). We store the raw integer; conversion
// is the consumer's responsibility.
using Price = std::uint32_t;

struct SystemEvent {
    Timestamp     timestamp;
    std::uint16_t stock_locate;
    std::uint16_t tracking_number;
    char          event_code;
};

struct StockDirectory {
    Timestamp     timestamp;
    std::uint16_t stock_locate;
    std::uint16_t tracking_number;
    Stock         stock;
    char          market_category;
    char          financial_status;
    std::uint32_t round_lot_size;
    char          round_lots_only;
    char          issue_classification;
    std::array<char, 2> issue_subtype;
    char          authenticity;
    char          short_sale_threshold;
    char          ipo_flag;
    char          luld_reference_price_tier;
    char          etp_flag;
    std::uint32_t etp_leverage_factor;
    char          inverse_indicator;
};

struct AddOrder {
    Timestamp     timestamp;
    std::uint16_t stock_locate;
    std::uint16_t tracking_number;
    std::uint64_t order_ref;
    char          side;           // 'B' or 'S'
    std::uint32_t shares;
    Stock         stock;
    Price         price;
};

struct AddOrderMPID {
    AddOrder              base;
    std::array<char, 4>   attribution;  // MPID
};

struct OrderExecuted {
    Timestamp     timestamp;
    std::uint16_t stock_locate;
    std::uint16_t tracking_number;
    std::uint64_t order_ref;
    std::uint32_t executed_shares;
    std::uint64_t match_number;
};

struct OrderExecutedWithPrice {
    OrderExecuted base;
    char          printable;   // 'Y' or 'N'
    Price         execution_price;
};

struct OrderCancel {
    Timestamp     timestamp;
    std::uint16_t stock_locate;
    std::uint16_t tracking_number;
    std::uint64_t order_ref;
    std::uint32_t cancelled_shares;
};

struct OrderDelete {
    Timestamp     timestamp;
    std::uint16_t stock_locate;
    std::uint16_t tracking_number;
    std::uint64_t order_ref;
};

struct OrderReplace {
    Timestamp     timestamp;
    std::uint16_t stock_locate;
    std::uint16_t tracking_number;
    std::uint64_t original_order_ref;
    std::uint64_t new_order_ref;
    std::uint32_t shares;
    Price         price;
};

// Human-readable name, mostly for diagnostics and the counts report.
constexpr std::string_view to_string(MessageType t) noexcept {
    switch (t) {
        case MessageType::SystemEvent:            return "SystemEvent";
        case MessageType::StockDirectory:         return "StockDirectory";
        case MessageType::StockTradingAction:     return "StockTradingAction";
        case MessageType::RegSHORestriction:      return "RegSHORestriction";
        case MessageType::MarketParticipantPos:   return "MarketParticipantPos";
        case MessageType::MWCBDeclineLevel:       return "MWCBDeclineLevel";
        case MessageType::MWCBStatus:             return "MWCBStatus";
        case MessageType::IPOQuotingPeriod:       return "IPOQuotingPeriod";
        case MessageType::LULDAuctionCollar:      return "LULDAuctionCollar";
        case MessageType::OperationalHalt:        return "OperationalHalt";
        case MessageType::AddOrder:               return "AddOrder";
        case MessageType::AddOrderMPID:           return "AddOrderMPID";
        case MessageType::OrderExecuted:          return "OrderExecuted";
        case MessageType::OrderExecutedWithPrice: return "OrderExecutedWithPrice";
        case MessageType::OrderCancel:            return "OrderCancel";
        case MessageType::OrderDelete:            return "OrderDelete";
        case MessageType::OrderReplace:           return "OrderReplace";
        case MessageType::TradeNonCross:          return "TradeNonCross";
        case MessageType::CrossTrade:             return "CrossTrade";
        case MessageType::BrokenTrade:            return "BrokenTrade";
        case MessageType::NOII:                   return "NOII";
        case MessageType::RPII:                   return "RPII";
        case MessageType::DirectListingDiscovery: return "DirectListingDiscovery";
    }
    return "Unknown";
}

}  // namespace itch
