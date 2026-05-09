# Add-Ons for the Full-Stack Algorithmic Trading System

> Goal: take the existing Project 1 from "impressive student-built production system" to **"this candidate is talking the language we use internally."**
>
> The base project already passes the bar that 99% of applicants fail (real-feed data, live broker API, full ops loop). The add-ons below are chosen to *specifically* hit the signals that **Jane Street, Optiver, Citadel Securities, Two Sigma, Jump, HRT, DRW, IMC, XTX, and SIG** look for in QT / QR / QD / Core-Dev interviews. Every item is concrete, buildable on top of what you already have, and comes with the **interview talking point** it generates.
>
> **Note on paper vs. live:** v1 of this project runs on Alpaca **Paper** against live market data — see [PROJECT_DESIGN.md §2.4](PROJECT_DESIGN.md#24-paper-only-stance--rationale--future-go-live-path). Every add-on below applies identically to a paper system; "real fills" is *not* a prerequisite for any of these signals. The microstructure, statistical-rigor, latency, and ops claims are all about engineering and methodology, not dollar P&L.

---

## 0. The "Why Each of These" Filter

Before adding anything, apply this rule (this is itself a Jane-Street-style heuristic):

> A feature only earns its place in the project if it (a) makes the system measurably better, *or* (b) generates a question you *want* the interviewer to ask.

Anything that fails both is noise. Every add-on below is justified against this rule.

---

## 1. Market Microstructure Layer — *the single biggest differentiator*

This is the layer 99% of "I built a trading bot" projects skip. Adding it is the fastest way to get a Jane Street trader to lean forward.

### 1.1 Full L2 Order Book Reconstruction
- Subscribe to Alpaca's IEX **L2** feed (or Polygon.io free tier, or Databento sandbox). Maintain an in-memory book per symbol (sorted `BTreeMap<Price, Size>` in Rust *or* `SortedDict` in Python with a profiling note).
- Persist book snapshots + deltas to a **TimescaleDB hypertable** with compression — you already have TimescaleDB.
- Replay the book for any past timestamp (`book_at(symbol, ts)` API).

**Talking point:** *"I store the book as a delta stream and snapshot every N events, so I can reconstruct the exact top-of-book at any historical microsecond. This is how exchanges and market data vendors structure their feeds."*

### 1.2 Microstructure Features (use these *as alpha*, not just analytics)
Compute and log per-tick:
- **Order book imbalance**: $\text{OBI} = \frac{Q_b - Q_a}{Q_b + Q_a}$ over top $k$ levels.
- **Micro-price**: $P_\mu = \frac{Q_a \cdot P_b + Q_b \cdot P_a}{Q_a + Q_b}$ — a fairer mid that leans toward the side with less size.
- **Effective spread vs. quoted spread**: $\text{ES} = 2 \cdot |P_{\text{fill}} - P_{\text{mid,pre}}|$.
- **Realized volatility (Garman-Klass / Yang-Zhang)** from your OHLC bars.
- **Trade sign (Lee–Ready algorithm)** and **VPIN** (Volume-synchronized Probability of Informed Trading).

**Why this works for Jane Street/Optiver:** market makers *live* on micro-price and OBI. Knowing these terms unprompted is a strong signal. VPIN in particular is a "did this person actually read Easley/Lopez de Prado" tell.

### 1.3 Slippage / Market Impact Model
Fit your **own** transaction-cost model from your own fills:
$$\text{Impact (bps)} = \alpha + \beta_1 \cdot \frac{Q}{ADV} + \beta_2 \cdot \sigma \cdot \sqrt{\frac{Q}{ADV}} + \varepsilon$$
This is the Almgren–Chriss square-root law in linearized form. Fit with OLS on your `slippage_bps` column. Plot residuals.

**Talking point:** *"My TCA model explains 38% of slippage variance with a square-root impact term. The unexplained component is mostly the OBI at order arrival, which means I'm getting adversely selected when I trade against thin books."*

---

## 2. Statistics & Backtesting Rigor — *what separates QR from "Python user"*

### 2.1 Walk-Forward Optimization + Combinatorial Purged Cross-Validation (CPCV)
Implement Marcos López de Prado's CPCV (from *Advances in Financial Machine Learning*, ch. 7):
- Purge training bars within $h$ days of a test bar (no leakage from overlapping labels).
- Embargo bars after each test set.
- Combinatorial split: $\binom{N}{k}$ paths instead of one walk-forward path.

**Talking point:** *"I used CPCV instead of walk-forward because walk-forward gives you exactly one Sharpe estimate. CPCV gives me a distribution, so I can quote a confidence interval on out-of-sample Sharpe."*

### 2.2 Deflated Sharpe Ratio (DSR)
After running $N$ strategy variants, your headline Sharpe is biased upward by selection. Compute:
$$\widehat{\text{DSR}} = Z\!\left[ \frac{(\widehat{SR} - SR_0)\sqrt{T-1}}{\sqrt{1 - \hat\gamma_3 \widehat{SR} + \frac{\hat\gamma_4 - 1}{4}\widehat{SR}^2}} \right]$$
where $SR_0$ is the expected max Sharpe under the null over $N$ trials.

**Talking point:** *"My in-sample Sharpe was 1.6, but after deflating for the 47 parameter combinations I tested, the DSR drops to 0.7 with a 64% probability of being above zero. That's the honest number."*

### 2.3 Bootstrap & Reality Check
- **Stationary block bootstrap** (Politis–Romano) of daily returns → 95% CI on Sharpe, max drawdown, Calmar.
- **White's Reality Check** / **Hansen's SPA** for "is my best strategy actually better than chance across all the strategies I tested?"

### 2.4 Probabilistic Sharpe Ratio
$$\text{PSR}(SR^*) = \Phi\!\left( \frac{(\widehat{SR} - SR^*)\sqrt{T-1}}{\sqrt{1 - \hat\gamma_3 \widehat{SR} + \frac{\hat\gamma_4 - 1}{4}\widehat{SR}^2}} \right)$$

Quote it on the dashboard next to the raw Sharpe. This *immediately* signals seriousness.

---

## 3. A Real Market-Making Strategy — *the Optiver/Jane Street strategy*

The base project does directional strategies (SMA, momentum, pairs). **Add a market-making strategy.** Even if it loses money on retail-tier infrastructure, building it correctly is the single highest-signal item for market-making firms.

### 3.1 Avellaneda–Stoikov Optimal Quoting
Reservation price and optimal half-spread:
$$r(s, t) = s - q \gamma \sigma^2 (T - t)$$
$$\delta^* = \gamma \sigma^2 (T - t) + \frac{2}{\gamma}\ln\!\left(1 + \frac{\gamma}{k}\right)$$
where $q$ = inventory, $\gamma$ = risk aversion, $k$ = order arrival intensity (fit from data), $\sigma$ = vol.

Run it on Alpaca paper against a liquid ETF. Track **inventory PnL vs. spread PnL** separately — that decomposition alone is gold.

**Talking point:** *"I implemented Avellaneda–Stoikov. The reservation price skews my quotes against my inventory, so I naturally lean against accumulating one-sided risk. My spread PnL was positive but inventory PnL ate it on trending days — which is exactly what the model predicts when $\gamma$ is too low."*

### 3.2 Adverse Selection Tracker
For every fill: did the mid move against you in the next 1s/10s/60s? Bucket fills by **post-trade markout** and plot the distribution. This is *the* metric MMs care about.

---

## 4. Execution Algos — *not just "submit a market order"*

Replace the naive execution layer with a real **execution algo** module.

| Algo | Use Case | Hard Part |
|---|---|---|
| **TWAP** | Baseline | Handling cancels / partial fills cleanly |
| **VWAP** | Match volume profile | Estimating intraday volume curve from history |
| **POV (Participation)** | Stay below X% of volume | Real-time volume tracking, throttle logic |
| **Implementation Shortfall (Almgren–Chriss)** | Optimal trade-off between impact and timing risk | Solving the closed-form schedule, re-solving on regime change |

**Talking point:** *"My parent orders are routed through an Almgren–Chriss schedule — I solve for the trajectory that minimizes $E[\text{cost}] + \lambda \cdot \text{Var}[\text{cost}]$ given my impact model. Child orders are then placed via a POV cap."*

---

## 5. A Latency-Sensitive Hot Path in C++ or Rust — *the QD/Core-Dev signal*

The base project is Python end-to-end. That's fine for *daily* strategies, but a Citadel/Jump/HRT interviewer will immediately ask "how would you make this fast?" Pre-empt it: **build one component in C++ or Rust** and benchmark.

### 5.1 Suggested Hot-Path Component
A **lock-free SPSC ring buffer** between the WebSocket reader thread and the order book updater, plus an **L2 book** with O(1) best-bid/ask updates (price-level hash + intrusive linked list, the standard HFT layout).

- Language: **Rust** (easier safety story) or **C++20** (more "real" in HFT shops).
- Expose to Python via **PyO3** (Rust) or **pybind11** (C++).
- Benchmark: ns per book update, p50/p99/p999 tick-to-trade latency.

### 5.2 Measure Latency Properly
- Use `rdtsc` / `clock_gettime(CLOCK_MONOTONIC_RAW)`.
- Report **histograms with HdrHistogram**, not just means.
- Pin threads with `taskset`, disable CPU frequency scaling, pre-fault memory.
- Show a "before / after" table: pure Python vs. Rust hot path.

**Talking point:** *"My Python pipeline does ~80 µs per tick at the 99th percentile, dominated by GIL contention. I rewrote the book updater in Rust with a SPSC ring buffer — same logic — and got it to 1.2 µs at p99. The bottleneck moved from compute to the WebSocket socket buffer. That's the textbook progression."*

> Even just *one* component done this way shifts you from "Python person" to "person who understands where Python ends."

---

## 6. Risk: From "Limits" to "Real Risk Management"

The base risk engine is good. Upgrade it from "guardrails" to "portfolio risk."

### 6.1 Live VaR & Expected Shortfall
- **Historical VaR** (95%, 99%) and **CVaR/ES** on a rolling 252-day window.
- **Parametric VaR** with EWMA covariance ($\lambda = 0.94$, RiskMetrics).
- **Filtered Historical Simulation** (FHS): rescale historical returns by current GARCH(1,1) vol — the standard upgrade over plain HS.

### 6.2 Stress Tests
On a schedule, replay your *current* portfolio against historical shock days: 2008-09-15 (Lehman), 2020-03-16 (COVID), 2010-05-06 (Flash Crash), 2015-08-24 (China devaluation). Display the worst-case P&L on the dashboard.

### 6.3 Kill Switch with Two-Person-Rule Override
Real prop shops have a **kill switch**: a single button (and a CLI `kill --all`) that flat-cancels everything in <1 second. Add it. Log every press with the operator's identity. Require a typed confirmation phrase to *re-enable* trading.

**Talking point:** *"There's a documented kill switch with sub-second flatten. Re-enable requires a typed phrase to prevent accidental restarts — a tiny detail, but it's the kind of operational control that real trading desks have."*

---

## 7. Data Quality & Reproducibility — *the "we trust this person with our data" signal*

### 7.1 Point-in-Time (PIT) Database
The most common backtest sin is using **revised** fundamentals/data instead of what was **known at the time**. Even for price data: build your store as PIT — every row has `as_of_ts` and `effective_ts`, and queries take a "view date" parameter. *Mention this unprompted* in interviews.

### 7.2 Survivorship-Bias-Free Universe
For the cross-sectional momentum strategy, store **delisted tickers**. Free source: SEC EDGAR + Norgate's free sample, or Sharadar's free tier. Without this, every cross-sectional backtest is overstated.

### 7.3 Determinism & Seed Management
Every backtest run logs: git commit hash, data snapshot hash (SHA-256 of the parquet file), RNG seed, parameter set, container image SHA. Two runs with the same inputs produce **bitwise-identical** outputs. This is a Jane Street infra value.

### 7.4 Data Contracts
Every external feed (Alpaca, Polygon, FRED) has a **Pandera / Pydantic schema** with bounds checks, monotonicity checks, and a "freshness" SLA. Bad data → quarantine + alert, never silently into the strategy.

---

## 8. Observability That a Real Trading Desk Would Recognize

Upgrade from "CloudWatch + a Discord webhook" to a real telemetry stack:
- **Metrics:** Prometheus, scraped from FastAPI `/metrics` (use `prometheus-fastapi-instrumentator`).
- **Dashboards:** Grafana, with three boards: *System Health*, *Strategy Performance*, *Risk*.
- **Tracing:** OpenTelemetry spans on the full path tick → signal → risk → order → fill. You can literally show the waterfall.
- **Logs:** structured JSON via `structlog`, shipped to Loki or just CloudWatch Logs Insights.
- **Alerts:** Alertmanager with severities (P1/P2/P3), routed to phone vs. email vs. Slack accordingly.

**Talking point:** *"I can show you a Grafana board with the live tick-to-order latency histogram, broken down by strategy, with an OTel trace for any individual order."*

---

## 9. CI/CD & Engineering Hygiene

The trading code is the heart, but **quant firms also screen for SWE rigor**. Add:

- **Pre-commit:** `ruff`, `mypy --strict`, `black`, `bandit` (security), `detect-secrets`.
- **CI (GitHub Actions):** unit + integration + a *backtest regression test* (fail the build if a known-good backtest's Sharpe changes by > 1%).
- **Property-based tests** with `hypothesis` on the order book, the risk engine, and the PnL calculator. Property tests *catch* the bugs that example-based tests miss.
- **Mutation testing** (`mutmut`) on the risk engine — if a mutated risk check still passes your tests, your tests are wrong.
- **`--dry-run` mode** on every CLI that touches money.
- **Release tags + changelog** for every deploy. `git describe --tags` shown on the dashboard footer.

**Talking point:** *"Every deploy is a tagged release, the dashboard footer shows the running git SHA, and a backtest regression test in CI prevents anyone from silently changing strategy behaviour."*

---

## 10. A Genuinely Good Research Notebook & Write-Up

This is what the interviewer reads on the train home. Make it count.

### 10.1 The "Research Memo" — one PDF
- 6–10 pages, LaTeX, looks like an internal hedge-fund memo.
- Structure: **Hypothesis → Data → Methodology → Results → Limitations → Next Steps**.
- *Lead with limitations.* Listing what's wrong with your own strategy is the strongest possible signal.

### 10.2 The "Notebook of Failures"
A `notebooks/postmortems/` folder. One markdown per real incident: what happened, your hypothesis, the diagnosis, the fix, the test that prevents recurrence. **Interviewers love this** — it proves the system actually ran and you actually learned.

### 10.3 README that opens with a screenshot + a number
> *"Live since 2026-01-12. 247 trades. Sharpe 0.94 (PSR 71%). Max DD 8.3%. Mean tick→order latency 4.1 ms (p99: 18 ms)."*

Then the architecture diagram. Then "how to run." Most READMEs bury the lede.

---

## 11. The Estimathon-Adjacent Touches (specifically for Jane Street / Optiver)

Both firms are obsessed with **estimation under uncertainty**. Bake that culture into the project:

- A **Bayesian posterior on Sharpe** (instead of a point estimate). Show the credible interval on the dashboard.
- A **Kelly fraction calculator** with a *fractional Kelly* slider (typically 0.25–0.5×) and a discussion in the README of why full Kelly is wrong when you don't know the true edge.
- An **edge decay tracker**: Sharpe over 30/90/180-day rolling windows, with a CUSUM change-point detector that alerts when the strategy's edge has likely decayed.

**Talking point (this is a *very* good one):** *"I track strategy edge with a rolling Sharpe and a CUSUM change-point detector. When the detector fires, the strategy auto-de-risks to half size and pages me. It hasn't fired yet, but my unit test simulates a regime change and confirms it does."*

---

## 12. Optional Stretch: A Tiny Options/Vol Module

Jane Street is fundamentally a **volatility** shop. If you can spare two weeks:

- Pull SPY options chain (Alpaca or Polygon free tier).
- Compute **implied vol surface**, fit **SVI** parameterization, plot the smile.
- Show **realized vs. implied** vol cone.
- Implement a **simple delta-hedged short straddle backtest** (gamma vs. theta P&L decomposition).
- Quote a **vol risk premium** estimate.

You don't need to trade options live. *Building the analytics* is what matters — it shows you understand the asset class JS actually trades.

---

## 13. Extra Interview Talking Points the Add-Ons Generate

| Question they'll ask | Answer the add-on enables |
|---|---|
| "How do you know your edge is real?" | Deflated Sharpe, CPCV, block bootstrap CI, PSR. |
| "What's your tick-to-trade latency?" | HdrHistogram, p50/p99/p999, before-and-after Rust rewrite. |
| "How do you size positions?" | Fractional Kelly + ATR vol target, with the math. |
| "What's your worst day?" | Stress-test panel — show the 2008/2020/Flash-Crash replays on current book. |
| "How do you avoid look-ahead?" | PIT database, `as_of_ts`, deterministic snapshot hash. |
| "What happens if your data feed lies?" | Pandera schema, freshness SLA, quarantine queue, alert. |
| "Have you ever made a market?" | Avellaneda–Stoikov module, inventory-vs-spread P&L decomposition, markout curves. |
| "What's the biggest mistake you made running this?" | The notebook of postmortems — pick the meatiest one and tell the story. |

---

## 14. Suggested Build Order (an extra 6–8 weeks on top of the original 10)

| Wk | Add-On | Why First |
|---|---|---|
| 11 | PIT database + survivorship-free universe | Foundation — every later metric depends on it |
| 12 | CPCV + Deflated Sharpe + bootstrap CI | Rewrites your headline numbers; do before you "lock in" results |
| 13 | L2 book + microstructure features (OBI, micro-price, markouts) | Unlocks MM strategy and TCA |
| 14 | Avellaneda–Stoikov MM on paper + adverse-selection tracker | Highest interview signal per hour of work |
| 15 | Rust/C++ hot path + HdrHistogram latency benchmarks | The "how would you make it fast" pre-empt |
| 16 | Execution algos (TWAP/VWAP/IS) + own slippage model | Closes the loop with the live results |
| 17 | VaR/ES + stress tests + kill switch + Prometheus/Grafana/OTel | Production-grade ops story |
| 18 | Research memo PDF + postmortem notebooks + dashboard polish | Packaging — this is what they actually read |

---

## 15. Final Sanity Check Before You Tell Anyone You're Done

Ask yourself, for each add-on, **"Can I derive the formula on a whiteboard, code the function from scratch in 20 minutes, and explain why I chose its parameters?"** If not for any item, that item is not yet on the resume.

The base project gets you the interview. **These add-ons are what get you the offer.**
