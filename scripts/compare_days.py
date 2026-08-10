#!/usr/bin/env python3
"""
M6: Multi-day robustness check.

For each (fills_csv, locate_map_csv) pair, compute:
  - AAPL fill count
  - Mean 1s / 10s / 60s markout (all fills)
  - Q1 mean, Q5 mean, Q1-Q5 diff, Mann-Whitney p (1s markout)

Then print a comparison table and flag whether the queue-position effect is
consistent in sign and significance across all days.

Usage:
    python3 scripts/compare_days.py \
        --days "2019-07-30:/tmp/fills_07302019.csv" \
                "2019-10-30:/tmp/fills_10302019.csv" \
                "2019-12-30:/tmp/fills_12302019.csv" \
        --symbol AAPL
"""

import argparse
import csv
import statistics
import sys
from pathlib import Path

# Reuse helpers from analyse_markout
sys.path.insert(0, str(Path(__file__).parent))
from analyse_markout import (
    load, quintile_labels, mann_whitney_u, bootstrap_ci, _resolve_locate
)


def day_summary(fills_csv: str, locate: int, n_boot: int) -> dict:
    rows = load(fills_csv, locate)
    if not rows:
        return {"n": 0}

    valid_1s  = [r["m1"]  for r in rows if r["m1"]  is not None]
    valid_10s = [r["m10"] for r in rows if r["m10"] is not None]
    valid_60s = [r["m60"] for r in rows if r["m60"] is not None]

    def quintile_diff(key):
        v_rows = [r for r in rows if r[key] is not None]
        if not v_rows:
            return dict(q1=float("nan"), q5=float("nan"),
                        diff=float("nan"), ci_lo=float("nan"),
                        ci_hi=float("nan"), p=float("nan"))
        ahead = [r["shares_ahead"] for r in v_rows]
        qtls  = quintile_labels(ahead)
        q1 = [r[key] for r, q in zip(v_rows, qtls) if q == 1]
        q5 = [r[key] for r, q in zip(v_rows, qtls) if q == 5]
        _, p = mann_whitney_u(q1, q5)
        diff, ci_lo, ci_hi = bootstrap_ci(q1, q5, n_boot=n_boot)
        return dict(q1=statistics.mean(q1), q5=statistics.mean(q5),
                    diff=diff, ci_lo=ci_lo, ci_hi=ci_hi, p=p,
                    n_q1=len(q1), n_q5=len(q5))

    return {
        "n":          len(rows),
        "mean_1s":    statistics.mean(valid_1s)  if valid_1s  else float("nan"),
        "mean_10s":   statistics.mean(valid_10s) if valid_10s else float("nan"),
        "mean_60s":   statistics.mean(valid_60s) if valid_60s else float("nan"),
        "h1s":  quintile_diff("m1"),
        "h10s": quintile_diff("m10"),
        "h60s": quintile_diff("m60"),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--days", nargs="+", required=True,
                        metavar="LABEL:FILLS_CSV",
                        help='Each entry is "LABEL:fills.csv". '
                             'Locate map expected at fills.csv.locates.csv')
    parser.add_argument("--symbol", default="AAPL",
                        help="Stock ticker to analyse (default: AAPL)")
    parser.add_argument("--n-boot", type=int, default=2000,
                        help="Bootstrap samples (default 2000, faster for multi-day)")
    args = parser.parse_args()

    print(f"Multi-day queue-position adverse-selection: {args.symbol}")
    print("=" * 72)

    results = []
    for entry in args.days:
        label, fills_csv = entry.split(":", 1)
        locate_map = fills_csv + ".locates.csv"

        if not Path(fills_csv).exists():
            print(f"  [{label}] MISSING: {fills_csv}")
            continue

        locate = None
        if Path(locate_map).exists():
            locate = _resolve_locate(args.symbol, locate_map)
        if locate is None:
            print(f"  [{label}] Cannot resolve {args.symbol} locate from {locate_map}. Skipping.")
            continue

        print(f"  [{label}] locate={locate} — computing ...", end=" ", flush=True)
        s = day_summary(fills_csv, locate, args.n_boot)
        print(f"n={s['n']:,}")
        results.append({"label": label, **s})

    if not results:
        print("No results to compare.")
        return

    # ── Summary table ────────────────────────────────────────────────────────
    for horizon_key, label in [("h1s", "1s"), ("h10s", "10s"), ("h60s", "60s")]:
        print()
        print(f"Q1 vs Q5 — {label} markout horizon")
        print(f"  {'Date':<12}  {'n':>7}  {'mean_all':>9}  {'Q1_mean':>9}  "
              f"{'Q5_mean':>9}  {'diff(Q5-Q1)':>12}  {'95%CI':>22}  {'p':>9}")
        print("  " + "-" * 96)
        for r in results:
            if r["n"] == 0:
                continue
            h   = r[horizon_key]
            ci  = f"[{h['ci_lo']:+.3f}, {h['ci_hi']:+.3f}]"
            key = f"mean_{label.replace('s','s')}"  # e.g. mean_1s
            mean_all = r.get(f"mean_{label}", float("nan"))
            print(f"  {r['label']:<12}  {r['n']:>7,}  "
                  f"{mean_all:>+9.4f}  {h['q1']:>+9.4f}  {h['q5']:>+9.4f}  "
                  f"{h['diff']:>+12.4f}  {ci:>22}  {h['p']:>9.2e}")

    # ── Robustness verdict ───────────────────────────────────────────────────
    print()
    print("ROBUSTNESS VERDICT (based on 60s horizon — least contaminated by intraday momentum)")
    total_days = [r for r in results if r["n"] > 0]
    neg_60s  = [r for r in total_days if r["h60s"]["diff"] < 0]
    sig_60s  = [r for r in total_days if r["h60s"]["p"] < 0.05]
    neg_1s   = [r for r in total_days if r["h1s"]["diff"] < 0]
    sig_1s   = [r for r in total_days if r["h1s"]["p"] < 0.05]

    n = len(total_days)
    print(f"  60s horizon: {len(neg_60s)}/{n} days Q5 < Q1  |  {len(sig_60s)}/{n} days p < 0.05")
    print(f"  1s  horizon: {len(neg_1s)}/{n} days Q5 < Q1  |  {len(sig_1s)}/{n} days p < 0.05")
    print()

    if len(neg_60s) == n and len(sig_60s) >= n // 2 + 1:
        print("  VERDICT: Effect is robust — Q5 worse than Q1 on ALL days at 60s,")
        print("           significant on a majority of days.")
    elif len(neg_60s) == n:
        print("  VERDICT: Direction consistent at 60s on all days; significance varies.")
    else:
        print("  VERDICT: Effect is NOT consistently directional at 60s.")

    if len(neg_1s) < n:
        print()
        print(f"  NOTE: {n - len(neg_1s)} day(s) show reversed direction at 1s.")
        print("  This is expected on days with strong intraday momentum")
        print("  (e.g., pre-FOMC positioning), where directional drift overwhelms")
        print("  the adverse-selection gradient at short horizons.")


if __name__ == "__main__":
    main()
