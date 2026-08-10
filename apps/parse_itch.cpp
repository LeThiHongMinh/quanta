// parse_itch: read an ITCH 5.0 BinaryFILE and print per-type message counts.
// Day-1 acceptance test (docs/PROJECT_PLAN.md §Sprint Day 1):
//   "Replay completes, message counts match published daily totals."

#include "itch/parser.hpp"
#include "itch/types.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace {

void print_usage(const char* argv0) {
    std::fprintf(stderr,
        "usage: %s <itch_file>\n"
        "  Reads a NASDAQ ITCH 5.0 BinaryFILE (length-prefixed frames)\n"
        "  and prints message counts by type.\n",
        argv0);
}

void print_counts(const itch::MessageCounts& c) {
    // Stable, ordered report: known types first (in spec order), then any
    // unknown type bytes that showed up.
    constexpr itch::MessageType known[] = {
        itch::MessageType::SystemEvent,
        itch::MessageType::StockDirectory,
        itch::MessageType::StockTradingAction,
        itch::MessageType::RegSHORestriction,
        itch::MessageType::MarketParticipantPos,
        itch::MessageType::MWCBDeclineLevel,
        itch::MessageType::MWCBStatus,
        itch::MessageType::IPOQuotingPeriod,
        itch::MessageType::LULDAuctionCollar,
        itch::MessageType::OperationalHalt,
        itch::MessageType::AddOrder,
        itch::MessageType::AddOrderMPID,
        itch::MessageType::OrderExecuted,
        itch::MessageType::OrderExecutedWithPrice,
        itch::MessageType::OrderCancel,
        itch::MessageType::OrderDelete,
        itch::MessageType::OrderReplace,
        itch::MessageType::TradeNonCross,
        itch::MessageType::CrossTrade,
        itch::MessageType::BrokenTrade,
        itch::MessageType::NOII,
        itch::MessageType::RPII,
        itch::MessageType::DirectListingDiscovery,
    };

    std::printf("%-3s  %-26s  %12s\n", "tag", "name", "count");
    std::printf("---  --------------------------  ------------\n");

    std::uint64_t accounted = 0;
    for (auto t : known) {
        const auto n = c.count(t);
        accounted += n;
        std::printf("%-3c  %-26.*s  %12llu\n",
                    static_cast<char>(t),
                    static_cast<int>(itch::to_string(t).size()),
                    itch::to_string(t).data(),
                    static_cast<unsigned long long>(n));
    }

    // Unknown bytes (e.g., new type added by NASDAQ post-spec).
    for (std::size_t b = 0; b < c.by_type.size(); ++b) {
        if (c.by_type[b] == 0) continue;
        const auto mt = static_cast<itch::MessageType>(b);
        bool listed = false;
        for (auto t : known) {
            if (t == mt) { listed = true; break; }
        }
        if (listed) continue;
        std::printf("%-3c  %-26s  %12llu\n",
                    static_cast<char>(b), "(unknown)",
                    static_cast<unsigned long long>(c.by_type[b]));
        accounted += c.by_type[b];
    }

    std::printf("---  --------------------------  ------------\n");
    std::printf("%-3s  %-26s  %12llu\n", "",  "TOTAL",
                static_cast<unsigned long long>(c.total));
    if (accounted != c.total) {
        std::fprintf(stderr,
            "warning: accounted (%llu) != total (%llu)\n",
            static_cast<unsigned long long>(accounted),
            static_cast<unsigned long long>(c.total));
    }
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        print_usage(argv[0]);
        return 2;
    }
    const std::string path = argv[1];

    const auto result = itch::parse_file(path, nullptr);
    print_counts(result.counts);

    if (!result.ok) {
        std::fprintf(stderr,
            "parse error after %llu bytes: %s\n",
            static_cast<unsigned long long>(result.bytes_consumed),
            result.error.c_str());
        return 1;
    }
    return 0;
}
