// CLI: replay an ITCH 5.0 file, compute per-fill markout at three horizons,
// write results as CSV.
//
// Usage:  run_lob <itch_file> [output_fills.csv]
//
// Outputs:
//   <output_fills.csv>               — one row per fill with markout columns
//   <output_fills.csv>.locates.csv   — symbol→stock_locate mapping for this day
//
// If output_fills.csv is omitted, fills CSV is written to stdout and the
// locate map is written to stderr (not useful for piping; provide a filename).
// Progress messages always go to stderr.

#include "itch/parser.hpp"
#include "lob/book.hpp"
#include "markout/markout.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

static void write_locate_map(const lob::LobHandler& lob, std::ostream& out) {
    out << "symbol,stock_locate\n";
    // Collect and sort by locate for a stable, readable output.
    std::vector<std::pair<std::uint16_t, std::string>> entries;
    entries.reserve(lob.symbol_map().size());
    for (const auto& [loc, sym] : lob.symbol_map())
        entries.emplace_back(loc, sym);
    std::sort(entries.begin(), entries.end()); // ascending by locate
    for (const auto& [loc, sym] : entries)
        out << sym << ',' << loc << '\n';
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "usage: run_lob <itch_file> [output_fills.csv]\n";
        return EXIT_FAILURE;
    }

    const std::string path    = argv[1];
    const bool        to_file = (argc >= 3);

    std::cerr << "Parsing " << path << " ...\n";

    const auto t0 = std::chrono::steady_clock::now();

    lob::LobHandler lob;
    const auto result = itch::parse_file(path, &lob);

    const auto t1    = std::chrono::steady_clock::now();
    const double elapsed = std::chrono::duration<double>(t1 - t0).count();

    if (!result.ok) {
        std::cerr << "Parse error: " << result.error << '\n';
        return EXIT_FAILURE;
    }

    std::cerr << "Replay done in " << elapsed << "s\n"
              << "  Messages : " << result.counts.total      << '\n'
              << "  Fills    : " << lob.fills.size()          << '\n'
              << "  Symbols  : " << lob.symbol_count()        << '\n'
              << "  Orders   : " << lob.live_order_count()
              << " (live at end-of-file)\n";

    // Print a few well-known locate codes for quick sanity check.
    for (const char* sym : {"AAPL", "MSFT", "AMZN", "SPY"}) {
        auto loc = lob.locate(sym);
        if (loc) std::cerr << "  " << sym << " locate = " << loc << '\n';
    }

    std::cerr << "Computing markouts ...\n";
    auto records = markout::compute_markouts(lob.fills, lob);

    if (to_file) {
        const std::string fills_path   = argv[2];
        const std::string locate_path  = fills_path + ".locates.csv";

        std::ofstream fills_f(fills_path);
        if (!fills_f) {
            std::cerr << "Cannot open output file: " << fills_path << '\n';
            return EXIT_FAILURE;
        }
        markout::write_csv(records, fills_f);
        std::cerr << "Wrote " << records.size() << " rows to " << fills_path << '\n';

        std::ofstream loc_f(locate_path);
        if (loc_f) {
            write_locate_map(lob, loc_f);
            std::cerr << "Wrote locate map to " << locate_path << '\n';
        }
    } else {
        markout::write_csv(records, std::cout);
    }

    return EXIT_SUCCESS;
}
