#!/usr/bin/env python3
"""
M5: Queue-position adverse-selection analysis.

Inputs:  fills_markout.csv         (output of run_lob)
         --locate INT               stock_locate to analyse (e.g. 13 for AAPL on 2019-12-30)
     OR  --symbol AAPL              stock ticker
         --locate-map locates.csv   symbol→locate CSV written by run_lob

Outputs (to stdout):
  1. Summary table: mean markout by shares_ahead quintile at 1s / 10s / 60s
  2. Mann-Whitney U test: Q1 vs Q5 for each horizon
  3. Bootstrap 95% CI on the Q1−Q5 difference in mean markout
  4. Confound check: Q1 vs Q5 within side / order-size tertile / time-of-day bucket

Usage:
    python3 scripts/analyse_markout.py fills.csv --locate 13
    python3 scripts/analyse_markout.py fills.csv --symbol AAPL --locate-map fills.csv.locates.csv
"""

import argparse
import csv
import math
import random
import statistics
import sys
from collections import defaultdict

# ── helpers ──────────────────────────────────────────────────────────────────

def load(path: str, locate: int) -> list[dict]:
    rows = []
    with open(path, newline="") as f:
        for r in csv.DictReader(f):
            if int(r["stock_locate"]) != locate:
                continue
            row = {
                "ts_ns":           int(r["ts_ns"]),
                "side":            r["side"],
                "price_usd":       float(r["price_usd"]),
                "shares_ahead":    int(r["shares_ahead"]),
                "original_shares": int(r["original_shares"]),
                "executed_shares": int(r["executed_shares"]),
                "m1":  float(r["markout_1s_bps"])  if r["markout_1s_bps"]  != "nan" else None,
                "m10": float(r["markout_10s_bps"]) if r["markout_10s_bps"] != "nan" else None,
                "m60": float(r["markout_60s_bps"]) if r["markout_60s_bps"] != "nan" else None,
            }
            rows.append(row)
    return rows


def quintile_labels(values: list[float]) -> list[int]:
    """Return 1-based quintile index for each value."""
    n = len(values)
    pairs = sorted(enumerate(values), key=lambda x: x[1])
    labels = [0] * n
    for rank, (idx, _) in enumerate(pairs):
        labels[idx] = rank * 5 // n + 1
    return labels


def mann_whitney_u(a: list[float], b: list[float]) -> tuple[float, float]:
    """
    Two-sided Mann-Whitney U statistic and approximate p-value.
    Returns (U_statistic, p_value).
    Uses normal approximation (valid for large n).
    """
    na, nb = len(a), len(b)
    if na == 0 or nb == 0:
        return float("nan"), float("nan")

    combined = sorted([(x, 0) for x in a] + [(x, 1) for x in b])
    # Assign mid-ranks for ties
    ranks = []
    i = 0
    n = na + nb
    while i < n:
        j = i
        while j < n - 1 and combined[j][0] == combined[j + 1][0]:
            j += 1
        mid_rank = (i + j) / 2.0 + 1  # 1-indexed mid-rank
        for k in range(i, j + 1):
            ranks.append((combined[k][1], mid_rank))
        i = j + 1

    rank_sum_a = sum(r for grp, r in ranks if grp == 0)
    U_a = rank_sum_a - na * (na + 1) / 2.0
    U_b = na * nb - U_a
    U = min(U_a, U_b)

    # Normal approximation with tie correction
    tie_correction = 0.0
    i = 0
    while i < n:
        j = i
        while j < n - 1 and combined[j][0] == combined[j + 1][0]:
            j += 1
        t = j - i + 1
        if t > 1:
            tie_correction += t * (t * t - 1)
        i = j + 1

    mu_U = na * nb / 2.0
    sigma2_U = na * nb / 12.0 * (n + 1 - tie_correction / (n * (n - 1)))
    if sigma2_U <= 0:
        return U, float("nan")

    z = (U - mu_U) / math.sqrt(sigma2_U)
    p = 2.0 * _norm_sf(abs(z))
    return U, p


def _norm_sf(z: float) -> float:
    """Survival function of standard normal (upper tail)."""
    # Abramowitz & Stegun approximation, accurate to 7.5e-8
    t = 1.0 / (1.0 + 0.2316419 * z)
    poly = t * (0.319381530
                + t * (-0.356563782
                       + t * (1.781477937
                              + t * (-1.821255978
                                     + t * 1.330274429))))
    return poly * math.exp(-0.5 * z * z) / math.sqrt(2 * math.pi)


def bootstrap_ci(a: list[float], b: list[float],
                 n_boot: int = 5000, seed: int = 42) -> tuple[float, float, float]:
    """
    Bootstrap 95% CI on (mean(b) - mean(a)).
    Returns (observed_diff, ci_lo, ci_hi).
    """
    rng = random.Random(seed)
    obs = statistics.mean(b) - statistics.mean(a)
    diffs = []
    for _ in range(n_boot):
        sa = [rng.choice(a) for _ in range(len(a))]
        sb = [rng.choice(b) for _ in range(len(b))]
        diffs.append(statistics.mean(sb) - statistics.mean(sa))
    diffs.sort()
    lo = diffs[int(0.025 * n_boot)]
    hi = diffs[int(0.975 * n_boot)]
    return obs, lo, hi


def _resolve_locate(symbol: str, locate_map_path: str) -> int | None:
    """Look up stock_locate for `symbol` from a run_lob locate map CSV."""
    with open(locate_map_path, newline="") as f:
        for row in csv.DictReader(f):
            if row.get("symbol", "").strip() == symbol.strip():
                return int(row["stock_locate"])
    return None


def time_bucket(ts_ns: int) -> str:
    """Map nanosecond-since-midnight timestamp to a time-of-day bucket."""
    seconds = ts_ns / 1e9
    minutes = seconds / 60
    # Market hours: 9:30am – 4:00pm ET = 570 – 960 min since midnight
    if minutes < 570:
        return "pre-open"
    elif minutes < 600:  # 9:30 – 10:00
        return "open-30m"
    elif minutes < 930:  # 10:00 – 3:30
        return "mid-day"
    elif minutes < 960:  # 3:30 – 4:00
        return "close-30m"
    else:
        return "after-hours"


def tertile_labels(values: list[int]) -> list[str]:
    """Return 'small'/'medium'/'large' label for each value."""
    n = len(values)
    pairs = sorted(enumerate(values), key=lambda x: x[1])
    labels = [""] * n
    names = ["small", "medium", "large"]
    for rank, (idx, _) in enumerate(pairs):
        labels[idx] = names[rank * 3 // n]
    return labels


# ── main ─────────────────────────────────────────────────────────────────────

def print_separator():
    print("-" * 72)


def analyse_quintiles(rows: list[dict], horizon_key: str, horizon_label: str):
    """Print mean markout by shares_ahead quintile for one horizon."""
    valid = [r for r in rows if r[horizon_key] is not None]
    if not valid:
        print(f"  No valid rows for {horizon_label}.")
        return {}

    ahead_vals = [r["shares_ahead"] for r in valid]
    qtls = quintile_labels(ahead_vals)

    groups: dict[int, list] = defaultdict(list)
    for r, q in zip(valid, qtls):
        groups[q].append(r)

    header = f"  {'Q':>2}  {'shares_ahead range':>22}  {'n':>6}  {'mean ':>10}  {'median':>10}"
    print(f"\n  Markout by shares_ahead quintile — {horizon_label}")
    print(header)
    print("  " + "-" * (len(header) - 2))
    result = {}
    for q in sorted(groups):
        g = groups[q]
        vals = [r[horizon_key] for r in g]
        ahead = [r["shares_ahead"] for r in g]
        mn, mx = min(ahead), max(ahead)
        result[q] = vals
        print(f"  {q:>2}  {mn:>10,} – {mx:>10,}  {len(vals):>6,}  "
              f"{statistics.mean(vals):>+10.4f}  {statistics.median(vals):>+10.4f}")
    return result


def test_q1_vs_q5(groups: dict, horizon_label: str, n_boot: int = 5000):
    """Mann-Whitney U and bootstrap CI comparing Q1 vs Q5."""
    if 1 not in groups or 5 not in groups:
        return
    q1, q5 = groups[1], groups[5]
    U, p = mann_whitney_u(q1, q5)
    diff, ci_lo, ci_hi = bootstrap_ci(q1, q5, n_boot=n_boot)
    print(f"\n  Q1 vs Q5 test ({horizon_label}):")
    print(f"    n_Q1={len(q1):,}  n_Q5={len(q5):,}")
    print(f"    Mann-Whitney U = {U:.0f},  p = {p:.2e}  "
          f"({'significant' if p < 0.05 else 'NOT significant'} at α=0.05)")
    print(f"    Mean diff (Q5 − Q1) = {diff:+.4f} bps  "
          f"[{ci_lo:+.4f}, {ci_hi:+.4f}] bps  (bootstrap 95% CI, {n_boot} samples)")


def confound_check(rows: list[dict], horizon_key: str, horizon_label: str,
                   stratify_key: str, stratify_values: list):
    """
    Within each stratum of `stratify_key`, compare Q1 vs Q5 markout.
    Checks whether the queue-position effect is robust after conditioning.
    """
    print(f"\n  Confound check: {horizon_label} by '{stratify_key}'")
    header = f"    {'stratum':>12}  {'n_Q1':>6}  {'mean_Q1':>9}  " \
             f"{'n_Q5':>6}  {'mean_Q5':>9}  {'diff':>9}  {'p':>9}"
    print(header)
    print("    " + "-" * (len(header) - 4))

    for stratum in stratify_values:
        sub = [r for r in rows if r.get(stratify_key) == stratum
               and r[horizon_key] is not None]
        if len(sub) < 50:
            continue

        ahead_vals = [r["shares_ahead"] for r in sub]
        qtls = quintile_labels(ahead_vals)
        q1 = [r[horizon_key] for r, q in zip(sub, qtls) if q == 1]
        q5 = [r[horizon_key] for r, q in zip(sub, qtls) if q == 5]
        if not q1 or not q5:
            continue

        diff = statistics.mean(q5) - statistics.mean(q1)
        _, p = mann_whitney_u(q1, q5)
        print(f"    {str(stratum):>12}  {len(q1):>6,}  {statistics.mean(q1):>+9.4f}  "
              f"{len(q5):>6,}  {statistics.mean(q5):>+9.4f}  {diff:>+9.4f}  {p:>9.2e}")


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("csv", help="Path to fills_markout.csv")
    # Locate identification: either direct --locate or --symbol + --locate-map
    grp = parser.add_mutually_exclusive_group(required=True)
    grp.add_argument("--locate", type=int,
                     help="stock_locate integer (day-specific; use --symbol for convenience)")
    grp.add_argument("--symbol", metavar="TICKER",
                     help="Stock ticker, e.g. AAPL. Requires --locate-map.")
    parser.add_argument("--locate-map", metavar="CSV",
                        help="locate map CSV produced by run_lob (symbol,stock_locate)")
    parser.add_argument("--n-boot", type=int, default=5000,
                        help="Bootstrap samples for CIs (default 5000)")
    args = parser.parse_args()

    # Resolve locate code.
    if args.symbol:
        if not args.locate_map:
            parser.error("--symbol requires --locate-map")
        locate = _resolve_locate(args.symbol, args.locate_map)
        if locate is None:
            print(f"Symbol '{args.symbol}' not found in {args.locate_map}.", file=sys.stderr)
            sys.exit(1)
        print(f"Resolved {args.symbol} → stock_locate={locate}")
    else:
        locate = args.locate
    print(f"Loading {args.csv} (locate={locate}) ...")
    rows = load(args.csv, locate)
    if not rows:
        print("No rows found for the given locate. Aborting.", file=sys.stderr)
        sys.exit(1)

    # Attach derived fields
    size_labels = tertile_labels([r["original_shares"] for r in rows])
    for r, sz in zip(rows, size_labels):
        r["size_bucket"] = sz
        r["time_bucket"] = time_bucket(r["ts_ns"])

    n_valid_1s = sum(1 for r in rows if r["m1"] is not None)
    print(f"Loaded {len(rows):,} fills  ({n_valid_1s:,} with 1s markout)\n")
    print_separator()

    # ── Overall summary ──────────────────────────────────────────────────────
    print("OVERALL MARKOUT DISTRIBUTION")
    for key, label in [("m1", "1s"), ("m10", "10s"), ("m60", "60s")]:
        vals = [r[key] for r in rows if r[key] is not None]
        if vals:
            print(f"  {label:>4}: n={len(vals):,}  mean={statistics.mean(vals):+.4f}  "
                  f"median={statistics.median(vals):+.4f}  "
                  f"stdev={statistics.stdev(vals):.4f}  bps")

    # ── Quintile tables ──────────────────────────────────────────────────────
    print_separator()
    print("QUEUE-POSITION QUINTILE ANALYSIS")
    for key, label in [("m1", "1s"), ("m10", "10s"), ("m60", "60s")]:
        groups = analyse_quintiles(rows, key, label)
        test_q1_vs_q5(groups, label, n_boot=args.n_boot)

    # ── Confound checks ──────────────────────────────────────────────────────
    print_separator()
    print("CONFOUND CHECKS  (Q1 vs Q5 within each stratum)")

    confound_check(rows, "m1", "1s", "side",        ["B", "S"])
    confound_check(rows, "m1", "1s", "size_bucket", ["small", "medium", "large"])
    confound_check(rows, "m1", "1s", "time_bucket",
                   ["pre-open", "open-30m", "mid-day", "close-30m", "after-hours"])

    print_separator()
    print("Done.")


if __name__ == "__main__":
    main()
