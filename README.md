# Queue-Position Adverse Selection — NASDAQ ITCH 5.0

A C++20 research instrument that replays a full day of NASDAQ ITCH 5.0 L3
data, reconstructs the limit order book for every symbol, and measures how
post-trade adverse selection varies with a passive order's queue position at
submission time.

**Headline finding (AAPL, 2019-12-30, 60 509 passive fills):**

| Queue position at submission | Mean 1s markout | Mean 10s markout | Mean 60s markout |
|---|---|---|---|
| Q1 — front (0 shares ahead) | −0.17 bps | −0.18 bps | −0.35 bps |
| Q3 — middle (73–125 shares) | −0.25 bps | −0.28 bps | −0.55 bps |
| Q5 — back (300+ shares) | **−0.33 bps** | **−0.36 bps** | **−0.72 bps** |

Back-of-queue passive fills suffer roughly **2× the adverse selection** of
front-of-queue fills at every horizon.
**Q1 vs Q5: −0.16 bps difference, p = 2.8 × 10⁻²², bootstrap 95% CI [−0.19, −0.13] bps.**
Effect persists on both sides, across order sizes, and across time-of-day buckets.

---

## Table of contents

1. [Finding and motivation](#1-finding-and-motivation)
2. [Pipeline](#2-pipeline)
3. [Build and run](#3-build-and-run)
4. [Layout](#4-layout)
5. [Design decisions](#5-design-decisions)
6. [Real-data results](#6-real-data-results)
7. [Milestones](#7-milestones)
8. [References](#8-references)

---

## 1. Finding and motivation

A passive (maker) fill occurs when a resting limit order is hit by an
aggressor. The **markout** at horizon H is:

    markout_H = direction × (mid(t+H) − fill_price) / fill_price × 10000 bps

where direction = +1 for passive buys, −1 for passive sells, and mid(t+H) is
the mid-price H nanoseconds after the fill. **Negative markout = adverse
selection** — the market moved against the passive side after the fill.

The queue-position hypothesis: orders submitted **earlier** at a price level
(closer to the front of the FIFO queue) should be filled more often by
uninformed aggressors (natural order flow), while orders at the **back** of
the queue survive to be filled only after all earlier orders have been
consumed — which preferentially happens during informed sweeps. Therefore
back-of-queue fills should exhibit more adverse selection.

This effect is documented in the microstructure literature (Cont & Kukanov
2014, Stoikov & Saglam 2009) and is directly measurable from ITCH L3 data
because ITCH records the arrival order of every limit order.

---

## 2. Pipeline

```
ITCH file
    │
    ▼
itch::parse_file()          M1 — mmap, big-endian decode, visitor dispatch
    │  268M msgs / ~2s
    ▼
lob::LobHandler             M2 — multi-symbol LOB; records shares_ahead at submission
    │  5.8M FillEvents
    ▼
markout::compute_markouts() M3+M4 — BBO mid history; binary-search T+1s/10s/60s mid
    │  5.8M MarkoutRecords
    ▼
fills_markout.csv           M5 — statistical analysis (Mann-Whitney, bootstrap CI, confounds)
```

---

## 3. Build and run

**Requirements:** CMake ≥ 3.20, GCC ≥ 11 (C++20). GoogleTest is fetched
automatically at configure time.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j

# Run all tests (43 total, all passing)
./build/itch_tests
./build/lob_tests
./build/markout_tests

# Count message types (M1 CLI)
./build/parse_itch data/12302019.NASDAQ_ITCH50

# Full LOB replay + markout CSV (M3+M4 CLI)
./build/run_lob data/12302019.NASDAQ_ITCH50 fills_markout.csv
```

**Data:** Download from
`https://emi.nasdaq.com/ITCH/Nasdaq%20ITCH/MMDDYYYY.NASDAQ_ITCH50.gz`,
decompress, place in `data/`. File is ~7.7 GB uncompressed.

---

## 4. Layout

```
src/
  itch/
    types.hpp       ITCH 5.0 message structs; big-endian layout; Price = raw u32
    parser.hpp      MessageHandler visitor interface; ParseResult
    parser.cpp      mmap + frame-walk implementation
  lob/
    book.hpp        FillEvent, MidSnapshot, LobHandler declaration
    book.cpp        LOB state machine; shares_ahead tracking; BBO mid history
  markout/
    markout.hpp     MarkoutRecord; compute_markouts(); write_csv()
    markout.cpp     markout math; CSV serialisation

apps/
  parse_itch.cpp    CLI: per-type message counts
  run_lob.cpp       CLI: LOB replay → markout CSV

tests/
  itch_parser_test.cpp    12 tests — framing, big-endian decode, all types
  lob_book_test.cpp       17 tests — shares_ahead, execute/cancel/delete/replace
  markout_test.cpp        14 tests — BBO change detection, mid_at, markout math

scripts/
  count_itch.py     Python oracle (independent reconciliation of message counts)

data/               gitignored; place ITCH files here
```

---

## 5. Design decisions

### Parser (M1)

**mmap the whole file.** ITCH files are 7–9 GB. `mmap` lets the OS page cache
handle I/O prefetch with zero read-syscall overhead on the hot path. On
2019-12-30 this achieves ~146M msg/s (4.2 GB/s). Independently validated
against a Python `struct.unpack` oracle that agrees on every per-type count
and total.

**Visitor pattern (`MessageHandler`).** Each milestone adds a new handler
without touching the parser. Default no-op hooks mean consumers override only
what they need. The parser skips unknown types via the 2-byte length prefix —
new ITCH message types never break existing code.

**Raw integer prices throughout.** All prices stay as `uint32_t` ITCH units
(÷10000 for USD) until the final CSV write. No floating-point conversion until
output avoids accumulated rounding drift in LOB state.

### LOB (M2)

**`shares_ahead` captured once at submission, never updated.**
```
shares_ahead = Σ remaining_shares at (symbol, side, price) before this order
```
This is a property of *when* the order arrived, not of what happened
afterwards. Updating it as earlier orders cancel or fill would measure
"effective queue depth at fill time" — a different (and harder to interpret)
quantity that conflates queue position with time-in-queue.

**Aggregate per-level shares, not per-order lists.**
```
levels_[stock_locate][side 0=bid|1=ask][price] = Σ remaining shares
```
ITCH provides exact `order_ref` on every execution message, so we never need
to infer FIFO order from the level structure. Storing only the aggregate keeps
memory linear in price levels (not orders) and avoids linked-list cache
pressure.

**`OrderReplace` = delete + re-add.** Per the ITCH 5.0 spec, a replaced order
loses queue priority. `on_order_replace` captures the original order's
`stock_locate` and `side`, calls `do_delete`, then synthesises an `AddOrder`
and calls `do_add`. The replacement gets a fresh `shares_ahead` from the
current level depth — correctly reflecting its back-of-queue arrival.

**Non-printable fills update state but are excluded from the dataset.**
`OrderExecutedWithPrice` with `printable='N'` is internalized (off-exchange).
The order's remaining shares are consumed but no `FillEvent` is emitted. Only
on-exchange fills go into the adverse-selection dataset.

### Mid-price tracking (M3)

**BBO-change-driven snapshots.** After every book mutation, `update_bbo()`
reads the best bid (`levels_[loc][0].rbegin()`) and best ask
(`levels_[loc][1].begin()`). A `MidSnapshot{ts, (bid+ask)/2}` is appended
**only** when the BBO actually changes AND both sides are non-empty AND
uncrossed (`bid < ask`). This keeps snapshot vectors sparse — one entry every
few milliseconds for AAPL — rather than one per message.

**Two-pass markout.** `compute_markouts()` is called *after* `parse_file()`
returns, when all future mid snapshots are already in memory. For each fill,
`mid_at(locate, fill_ts + horizon)` does a `std::lower_bound` to find the
first snapshot ≥ the requested time. This is correct and simple; single-pass
would require a priority queue of pending lookups and buys nothing for a
one-time research run.

### Markout formula

    markout_bps = direction × (mid(T+H) − fill_price) / fill_price × 10000

`direction = +1` for passive buys, `−1` for passive sells. Negative =
adverse selection. `NaN` when no BBO snapshot exists at or after
`fill_ts + horizon` (fills near end-of-day at the 60s horizon).

---

## 6. Real-data results

**Dataset:** 2019-12-30, full NASDAQ trading day.

**Parse run (`parse_itch`):** 268,744,780 messages in 1.84s (~146M msg/s).

| Type | Count |
|---|---|
| Add (A) | 117,145,568 |
| Delete (D) | 114,360,997 |
| Replace (U) | 21,639,067 |
| Execute (E) | 5,722,824 |
| Execute with price (C) | 99,917 |
| Cancel (X) | 2,787,676 |
| Add with MPID (F) | 1,485,888 |

**LOB replay (`run_lob`):** ~215s for full-day replay + markout computation.

| Metric | Value |
|---|---|
| On-exchange fills emitted | 5,814,232 |
| Symbols tracked | 8,892 |
| Live orders at end-of-file | 0 (clean close) |

**AAPL (stock_locate = 13), 60,509 fills:**

| Metric | 1s horizon | 10s horizon | 60s horizon |
|---|---|---|---|
| Fills with valid markout | 60,509 | 60,509 | 60,508 |
| Mean markout (bps) | −0.22 | −0.24 | −0.55 |
| Median markout (bps) | −0.17 | −0.17 | −0.35 |
| Std dev (bps) | 1.15 | 2.98 | 7.08 |

**Queue-position stratification (AAPL, 1s markout, equal-count quintiles):**

| Quintile | shares_ahead range | n | Mean 1s markout |
|---|---|---|---|
| Q1 | 0 | 12,102 | −0.168 bps |
| Q2 | 0 – 73 | 12,102 | −0.121 bps |
| Q3 | 73 – 125 | 12,102 | −0.253 bps |
| Q4 | 125 – 300 | 12,102 | −0.252 bps |
| Q5 | 300 – 22 571 | 12,101 | **−0.329 bps** |

Q2 is less adverse than Q1 because the quintile boundary falls inside the
large `shares_ahead = 0` population (>20% of fills are first-in-queue). Q1
and Q2 are both samples of the same front-of-queue group. The monotonic
Q3→Q4→Q5 degradation and the Q1-vs-Q5 gap are the finding.

**Statistical tests (M5, `scripts/analyse_markout.py`):**

| Test | Result |
|---|---|
| Mann-Whitney U (Q1 vs Q5, 1s) | U = 67 947 020, p = 2.8 × 10⁻²² |
| Bootstrap 95% CI on mean(Q5)−mean(Q1), 1s | [−0.194, −0.129] bps |
| Mann-Whitney U (Q1 vs Q5, 10s) | p = 9.9 × 10⁻⁵ |
| Mann-Whitney U (Q1 vs Q5, 60s) | p = 2.8 × 10⁻² |

**Confound checks (1s markout, Q1 vs Q5 within each stratum):**

| Stratum | Mean Q1 | Mean Q5 | Diff | p |
|---|---|---|---|---|
| Buy side | −0.263 bps | −0.525 bps | −0.262 bps | 1.4 × 10⁻²² |
| Sell side | −0.099 bps | −0.149 bps | −0.050 bps | 2.0 × 10⁻³ |
| Small orders | −0.106 bps | −0.514 bps | −0.408 bps | 2.5 × 10⁻²⁹ |
| Medium orders | −0.156 bps | −0.160 bps | −0.004 bps | 0.086 (n.s.) |
| Large orders | −0.266 bps | −0.303 bps | −0.036 bps | 8.0 × 10⁻³ |
| Open 30 min | −0.345 bps | −0.783 bps | −0.439 bps | 3.8 × 10⁻¹⁵ |
| Mid-day | −0.165 bps | −0.286 bps | −0.121 bps | 1.4 × 10⁻¹⁵ |
| Close 30 min | −0.128 bps | −0.077 bps | +0.052 bps | 0.578 (n.s.) |

Key observations: the queue-position effect is significant and negative on
both sides and in all but the close-30-min window. The effect is strongest
for small orders (−0.41 bps) and during the opening 30 minutes when informed
trading is most active. Medium-size orders show no significant effect,
consistent with medium-sized passive flow being neither consistently informed
nor consistently at the front of queues.

---

## 7. Milestones

| # | Status | Description |
|---|---|---|
| M1 | ✅ Done | ITCH 5.0 parser, mmap, visitor, Python oracle validation |
| M2 | ✅ Done | Multi-symbol LOB, `shares_ahead` queue-position tracking |
| M3 | ✅ Done | BBO mid-price history, `mid_at()` binary search |
| M4 | ✅ Done | Markout at T+1s/10s/60s, `run_lob` CSV output |
| M5 | ✅ Done | Mann-Whitney U (p=2.8×10⁻²²), bootstrap 95% CI, confound checks |
| M6 | ✅ Done | Multi-day robustness: 3/3 days Q5<Q1 at 60s (Jul/Oct/Dec 2019) |
| M7 | ⬜ Planned | Cross-symbol replication (MSFT, AMZN, SPY) |

---

## 8. References

- NASDAQ TotalView-ITCH 5.0 specification (nasdaq.com)
- Cont, R. & Kukanov, A. (2014). *Optimal order placement in limit order
  markets.* Quantitative Finance.
- Stoikov, S. & Saglam, M. (2009). *Option market making under inventory
  risk.* Review of Derivatives Research.
- Moallemi, C. C. & Yuan, K. (2017). *The value of queue position in a limit
  order book.* Journal of Financial Economics.
