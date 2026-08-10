#!/usr/bin/env python3
"""
M7: Cross-symbol replication of queue-position adverse-selection effect.

Runs the Q1 vs Q5 comparison at all three markout horizons for each
requested symbol across all available day CSVs, then prints a compact
summary table showing whether the effect direction and significance are
consistent across symbols.

Usage:
    python3 scripts/cross_symbol.py \
        --days "2019-07-30:/tmp/fills_07302019.csv" \
               "2019-10-30:/tmp/fills_10302019.csv" \
               "2019-12-30:/tmp/fills_12302019.csv" \
        --symbols AAPL MSFT AMZN SPY
"""

import argparse
import statistics
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from analyse_markout import (
    load, quintile_labels, mann_whitney_u, bootstrap_ci, _resolve_locate
)


HORIZONS = [("m1", "1s"), ("m10", "10s"), ("m60", "60s")]


def symbol_day_stats(fills_csv: str, locate: int, n_boot: int) -> dict | None:
    """Return per-horizon Q1/Q5 stats for one (symbol, day) pair."""
    rows = load(fills_csv, locate)
    if not rows:
        return None

    result = {"n": len(rows)}
    for key, label in HORIZONS:
        valid = [r for r in rows if r[key] is not None]
        if len(valid) < 100:
            result[label] = None
            continue
        ahead = [r["shares_ahead"] for r in valid]
        qtls  = quintile_labels(ahead)
        q1 = [r[key] for r, q in zip(valid, qtls) if q == 1]
        q5 = [r[key] for r, q in zip(valid, qtls) if q == 5]
        _, p     = mann_whitney_u(q1, q5)
        diff, lo, hi = bootstrap_ci(q1, q5, n_boot=n_boot)
        result[label] = {
            "n":      len(valid),
            "mean":   statistics.mean(r[key] for r in valid),
            "q1":     statistics.mean(q1),
            "q5":     statistics.mean(q5),
            "diff":   diff,
            "ci_lo":  lo,
            "ci_hi":  hi,
            "p":      p,
        }
    return result


def sig_marker(p: float) -> str:
    if p < 0.001: return "***"
    if p < 0.01:  return "** "
    if p < 0.05:  return "*  "
    return "   "


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--days", nargs="+", required=True,
                        metavar="LABEL:FILLS_CSV",
                        help='e.g. "2019-12-30:/tmp/fills_12302019.csv"')
    parser.add_argument("--symbols", nargs="+", default=["AAPL", "MSFT", "AMZN", "SPY"],
                        help="Symbols to analyse (default: AAPL MSFT AMZN SPY)")
    parser.add_argument("--n-boot", type=int, default=1000,
                        help="Bootstrap samples per cell (default 1000)")
    args = parser.parse_args()

    # Parse day entries and resolve locate codes per symbol per day.
    days = []
    for entry in args.days:
        label, path = entry.split(":", 1)
        days.append({"label": label, "path": path,
                     "locate_map": path + ".locates.csv"})

    print(f"Cross-symbol queue-position adverse-selection")
    print(f"Symbols: {', '.join(args.symbols)}   Days: {len(days)}")
    print("=" * 80)

    # ── Per-symbol, per-day table ────────────────────────────────────────────
    all_results: dict[str, dict[str, dict]] = {}  # symbol -> day_label -> stats

    for sym in args.symbols:
        all_results[sym] = {}
        for day in days:
            if not Path(day["path"]).exists():
                continue
            locate = None
            if Path(day["locate_map"]).exists():
                locate = _resolve_locate(sym, day["locate_map"])
            if locate is None:
                print(f"  [{day['label']}] {sym}: locate not found, skipping")
                continue
            print(f"  [{day['label']}] {sym} (locate={locate}) ...", end=" ", flush=True)
            stats = symbol_day_stats(day["path"], locate, args.n_boot)
            if stats:
                print(f"n={stats['n']:,}")
            else:
                print("no fills")
                continue
            all_results[sym][day["label"]] = stats

    # ── Summary: diff(Q5−Q1) at each horizon, each symbol, each day ─────────
    for _, h_label in HORIZONS:
        print()
        print(f"Q5 − Q1 mean markout  [{h_label} horizon]")
        day_labels = [d["label"] for d in days]
        header = f"  {'Symbol':<6}" + "".join(f"  {d:>14}" for d in day_labels) + "   consistent?"
        print(header)
        print("  " + "-" * (len(header) - 2))

        for sym in args.symbols:
            sym_days = all_results.get(sym, {})
            row = f"  {sym:<6}"
            diffs = []
            for d in days:
                s = sym_days.get(d["label"])
                if s is None or s.get(h_label) is None:
                    row += f"  {'n/a':>14}"
                else:
                    h = s[h_label]
                    marker = sig_marker(h["p"])
                    cell = f"{h['diff']:+.3f}{marker}"
                    row += f"  {cell:>14}"
                    diffs.append(h["diff"])
            # Consistency: all diffs negative (correct direction)?
            if diffs:
                n_neg = sum(1 for d in diffs if d < 0)
                consistent = "✓ " if n_neg == len(diffs) else f"✗ {n_neg}/{len(diffs)}"
            else:
                consistent = "n/a"
            row += f"   {consistent}"
            print(row)

    # ── Aggregate verdict ────────────────────────────────────────────────────
    print()
    print("CROSS-SYMBOL VERDICT (60s horizon — least momentum-contaminated)")
    h_label = "60s"
    for sym in args.symbols:
        sym_days = all_results.get(sym, {})
        diffs = []
        ps    = []
        for d in days:
            s = sym_days.get(d["label"])
            if s and s.get(h_label):
                diffs.append(s[h_label]["diff"])
                ps.append(s[h_label]["p"])
        if not diffs:
            print(f"  {sym:<6}: no data")
            continue
        n_neg = sum(1 for d in diffs if d < 0)
        n_sig = sum(1 for p in ps if p < 0.05)
        median_diff = sorted(diffs)[len(diffs) // 2]
        flag = "ROBUST" if n_neg == len(diffs) and n_sig > 0 else "MIXED"
        print(f"  {sym:<6}: {n_neg}/{len(diffs)} days Q5<Q1  "
              f"{n_sig}/{len(diffs)} sig  median_diff={median_diff:+.3f} bps  [{flag}]")

    print()
    print("Significance: *** p<0.001  ** p<0.01  * p<0.05  (space) p≥0.05")


if __name__ == "__main__":
    main()
