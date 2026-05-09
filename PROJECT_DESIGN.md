# Full-Stack Algorithmic Trading System — Complete Project Design

**Project Codename:** `quanta` (working title)
**Owner:** Hong Minh — NUS Computer Engineering + Mathematics, Class of 2026
**Status:** Design v1.0 — May 2026
**Target Audience for Resume:** Quant Trader / Quant Dev / Quant Researcher / SWE @ Jane Street, Optiver, Citadel, Two Sigma, Jump, HRT, DRW, IMC, XTX, SIG, plus FAANG-tier SWE roles.

---

## Table of Contents

1. [Executive Summary](#1-executive-summary)
2. [Vision, Goals, Non-Goals](#2-vision-goals-non-goals)
   - [2.4 Paper-Only Stance — Rationale](#24-paper-only-stance--rationale)
   - [2.5 Paper-Only Safety Architecture (no config flip can lose money)](#25-paper-only-safety-architecture--no-config-flip-can-lose-money)
3. [Personas & User Stories](#3-personas--user-stories)
4. [Functional Requirements](#4-functional-requirements)
5. [Non-Functional Requirements](#5-non-functional-requirements)
6. [System Architecture](#6-system-architecture)
7. [Component Designs](#7-component-designs)
8. [Data Model & Schema](#8-data-model--schema)
9. [API Specification](#9-api-specification)
10. [Strategies Catalogue](#10-strategies-catalogue)
11. [Risk Engine Specification](#11-risk-engine-specification)
12. [Execution Layer Specification](#12-execution-layer-specification)
13. [Microstructure & Research Stack](#13-microstructure--research-stack)
14. [Latency-Sensitive Hot Path (Rust/C++)](#14-latency-sensitive-hot-path-rustc)
15. [Observability, Reliability, Ops](#15-observability-reliability-ops)
16. [Security Model](#16-security-model)
17. [DevOps, CI/CD, Environments](#17-devops-cicd-environments)
18. [Testing Strategy](#18-testing-strategy)
19. [Project Plan & Milestones (18 Weeks)](#19-project-plan--milestones-18-weeks)
20. [Risk Register](#20-risk-register)
21. [Definition of Done](#21-definition-of-done)
22. [Appendix A — Glossary](#22-appendix-a--glossary)
23. [Appendix B — Repo Layout](#23-appendix-b--repo-layout)

---

## 1. Executive Summary

`quanta` is a **production-grade, full-stack algorithmic trading system** that ingests live market data, executes signals through a regulated broker's **paper-trading API** (Alpaca Paper), enforces hard risk controls, persists every event, and exposes a live operator dashboard. It is designed to:

- Run **24/5** unattended on a single AWS EC2 instance.
- Trade **simulated capital** (USD 100,000 default Alpaca paper account) on US equities/ETFs against **live market data**.
- Support **four live strategy classes** (trend, cross-sectional momentum, stat-arb pairs, market-making) all running on paper.
- Deliver **defensible, statistically rigorous** performance reporting (Deflated Sharpe, CPCV, bootstrap CI).
- Demonstrate **HFT-adjacent engineering** through a Rust hot-path with documented p50/p99/p999 tick-to-trade latencies.
- Be **architecturally indistinguishable from a real-money system**: every piece (risk engine, reconciliation, kill switch, audit log, monitoring) is built as if money were real. **However, by deliberate design, no code path or config flag in v1 can route to a real-money endpoint.** See [§2.4](#24-paper-only-stance--rationale--future-go-live-path) and [§2.5](#25-paper-only-safety-architecture--no-config-flip-can-lose-money).

> **Why paper, not live, at v1.** The interview signal from this project comes from production engineering, microstructure understanding, statistical rigor, and operational discipline — *not* from the dollar P&L on retail-tier capital. A well-built paper system that runs 24/5 against live market data, fills against the live order book, and tracks honest TCA is functionally equivalent for resume purposes. Real-money mode is a documented future toggle, not a v1 requirement.

The deliverable is a public GitHub repo, a live dashboard, a research memo (PDF), and a months-long *paper* track record against live markets.

---

## 2. Vision, Goals, Non-Goals

### 2.1 Vision
> *"Build the trading system I would want a junior engineer to inherit on day one of a real desk."*

### 2.2 Goals (measurable)
| # | Goal | Success Metric |
|---|---|---|
| G1 | Run ≥ 4 months on Alpaca **paper** against live market data | Uptime ≥ 99.5% during US market hours, ≥ 500 paper fills |
| G2 | Statistically defensible edge claim | PSR > 50% on at least one strategy after CPCV + DSR |
| G3 | Production-grade ops | Zero unrecovered crashes; MTTR < 10 min |
| G4 | Latency credibility | Rust hot-path p99 tick→order < 50 µs in-process |
| G5 | Research credibility | Research memo + 3+ real postmortems published |
| G6 | Real-money safety | **No config value, env var, or CLI flag in v1 can cause an order to reach a real-money endpoint.** Verified by a CI test. |
| G7 | Interview signal | ≥ 1 quant offer from a tier-1 firm by end of 2026 recruiting |

### 2.3 Non-Goals (explicit)
- **Not real-money trading at v1.** Paper only. Real-money mode is a documented future toggle but explicitly out of scope for v1 deliverables.
- **Not HFT.** No colocation, no FPGA, no kernel bypass. Sub-second latency is *aspirational*, not load-bearing.
- **Not multi-asset.** US equities/ETFs only. No crypto, no FX, no futures (initially).
- **Not multi-broker.** Alpaca Paper only at v1. Broker abstraction exists but only one adapter.
- **Not a profit center.** No real money is at stake; risk-adjusted, not absolute, returns are the unit of progress.
- **Not a UI product.** Dashboard is operator-grade, not consumer-grade.

---

### 2.4 Paper-Only Stance — Rationale

### Why paper is the right call for v1
- **Interview signal is preserved.** Every quant-firm signal this project produces — production engineering, microstructure understanding, statistical rigor, ops discipline, latency benchmarks — is independent of whether the dollar leg is real. *Most* applicants who claim "live trading" can't even articulate slippage; you'll be quoting CPCV, DSR, and markouts on **paper** fills against the live order book.
- **Honest framing beats fake bravery.** Saying *"I deliberately ran on paper because retail-tier real money muddies the engineering signal more than it adds — and here's the one-flag promotion path I designed in"* is a stronger interview answer than *"I lost $40 on a momentum strategy."*
- **No regulatory / tax / margin / PDT entanglements.** US Pattern-Day-Trader rule, SG tax reporting, broker KYC for international students, and margin call mechanics are all sidestepped.
- **Faster iteration.** You can break things, deploy aggressively, A/B parameter sets, and reset capital — none of which is possible with real money.
- **Engineering discipline is identical.** The risk engine, kill switch, reconciliation, audit log, monitoring, and runbooks are all built and tested *as if money were real* — that's the production-grade habit interviewers care about.

### What you give up (and how to compensate)
| You give up | Compensation |
|---|---|
| The "real fills" microstructure story | Use Alpaca Paper's fills against live quotes + your own TCA + markouts. Quote slippage in bps, decompose maker vs. taker, show adverse-selection curves. Functionally indistinguishable for resume purposes. |
| The "watched real money move at 3am" anecdote | Replace with: "Watched my paper book lose 4% in 12 minutes during a fed-day spike — risk halt fired correctly, here's the postmortem." Just as compelling. |
| The "real broker quirks" story | Alpaca Paper still has rejects, partial fills, WS drops, rate limits. Document them. |

### Future go-live path (documented, not built)
A `docs/runbooks/go_live.md` runbook ships with v1 and lists the **exact diff** to flip to real money, gated on objective criteria:

**Promotion criteria (all must hold):**
- Paper PSR > 50% on the candidate strategy after CPCV + DSR over ≥ 6 months.
- Zero unrecovered crashes for ≥ 90 days.
- Reconciliation 100% match for ≥ 90 days.
- Mutation score ≥ 90% on `core/risk/`.
- A peer (mentor / friend) has reviewed the strategy and risk settings.
- Capital is money you are *prepared to lose entirely.*

**Code diff to go live:** Going live in a hypothetical v2 is *not* a config flip. It requires (a) a deliberate code change to add a `LiveAlpacaBroker` class, (b) deletion of the v1 paper-only guard in `core/broker/__init__.py`, (c) merging a PR through CI's `no_live_endpoints` test (which would have to be updated), and (d) provisioning a separately-funded brokerage account with new credentials. This is by design — see [§2.5](#25-paper-only-safety-architecture--no-config-flip-can-lose-money).

---

## 2.5 Paper-Only Safety Architecture (no config flip can lose money)

A single environment variable that toggles between paper and live is a classic foot-gun: a typo in `.env`, a stale CI secret, a `git checkout` of an old branch, or a copy-pasted command can move real money. v1 removes the foot-gun **by construction**, using five overlapping safeguards. Any one of them alone would prevent a real-money trade; all five together make it effectively impossible.

### Safeguard 1 — Account-level guarantee (the strongest one)
Use an **Alpaca account that has never been funded and has never completed brokerage KYC.** Live API keys do not exist for such an account; the live endpoint returns `403 unauthorized` regardless of what URL the client points at. **You cannot lose money you have no credentials to access.** This is enforced *outside* your code, by Alpaca, and is the safeguard you should rely on most.

### Safeguard 2 — Hard-coded base URL
The broker adapter does **not** read the base URL from config. It is a module-level constant:
```python
# core/broker/alpaca.py
_PAPER_BASE_URL: Final[str] = "https://paper-api.alpaca.markets"
# No live URL exists anywhere in the codebase.
```
A reviewer adding a live URL string would have to do so in a PR that fails CI (see Safeguard 4).

### Safeguard 3 — Runtime assertion at process start
Every service (`api`, `strategy`, `risk_exec`, `ingest`, `scheduler`) calls `assert_paper_only()` during startup:
```python
def assert_paper_only() -> None:
    url = AlpacaBroker.base_url()
    if "paper-api.alpaca.markets" not in url:
        raise SystemExit(f"FATAL: non-paper broker URL detected: {url}")
    # Sanity probe: the paper endpoint returns a known account_number prefix.
    acct = AlpacaBroker().get_account()
    if not acct.account_number.startswith("PA"):
        raise SystemExit("FATAL: account is not a paper account.")
```
The process refuses to start if either check fails.

### Safeguard 4 — CI guard (`no_live_endpoints`)
A CI job greps the entire repo (excluding tests) for forbidden strings and fails the build:
```bash
FORBIDDEN='api\.alpaca\.markets|live[-_]?api|REAL_MONEY'
if rg -n --glob '!tests/**' --glob '!docs/**' "$FORBIDDEN" .; then
  echo "❌ forbidden live-endpoint reference in source"; exit 1
fi
```
This means a real-money endpoint string cannot exist on `main` without an intentional, reviewed change to the CI guard itself.

### Safeguard 5 — Network egress allowlist (prod)
On the EC2 prod instance, the security group's **outbound** rules allow HTTPS only to `paper-api.alpaca.markets` and `data.alpaca.markets`. Even if every in-process safeguard were bypassed, the OS would refuse to reach a live endpoint. Egress allowlist is enforced via:
- Security-group egress rules (resolved IPs pinned via Terraform), **or**
- A local `iptables` egress allowlist as a belt-and-braces fallback.

### Verification
- `tests/safety/test_paper_only.py` asserts the base URL constant, the absence of live strings, and that `assert_paper_only()` raises on a doctored config.
- A weekly scheduled CI job re-runs the safety tests against the deployed image SHA in prod.
- The dashboard `/about` page displays a green **"PAPER MODE · verified"** banner that is computed at request time from the live broker's account number prefix — if the banner ever shows anything else, page the operator.

### Why this is better than "just be careful with the flag"
| Threat | A `PAPER=true/false` flag stops it? | This design stops it? |
|---|---|---|
| Typo in `.env` | ❌ | ✅ (Safeguards 1, 2, 4) |
| Stale CI secret promoted to prod | ❌ | ✅ (Safeguards 1, 2, 4, 5) |
| `git checkout` of an experimental branch | ⚠️ maybe | ✅ (Safeguard 4 fails CI) |
| Compromised host environment | ❌ | ✅ (Safeguards 1, 5) |
| Operator runs the wrong CLI in the wrong terminal | ❌ | ✅ (Safeguards 1, 3) |
| Someone copy-pastes a stack-overflow snippet with a live URL | ❌ | ✅ (Safeguards 1, 2, 4) |

---

## 3. Personas & User Stories

### 3.1 Personas

**P1 — Operator (me).** Runs the system, monitors P&L, intervenes on incidents.
**P2 — Researcher (me, different hat).** Designs strategies, runs backtests, evaluates edge.
**P3 — Auditor (interviewer / future hiring manager).** Reads the repo, reviews the dashboard, asks follow-up questions.
**P4 — Future Maintainer (hypothetical).** Picks up the codebase six months later.

### 3.2 User Stories (`As a … I want … so that …`)

**Operator stories**
- *US-O1:* As an operator, I want a single dashboard URL that shows live P&L, positions, and risk usage **so that** I can assess system health in under 10 seconds.
- *US-O2:* As an operator, I want SMS/Telegram alerts within 60 seconds of any P1 incident **so that** I can act before the next bar closes.
- *US-O3:* As an operator, I want a **kill switch** that flat-cancels every order and position in < 1 second **so that** I can stop catastrophic loss instantly.
- *US-O4:* As an operator, I want every config change to be auditable (who, when, what) **so that** I can diagnose incidents post-hoc.
- *US-O5:* As an operator, I want the system to auto-restart on crash and resume from the last consistent state **so that** transient failures don't require manual intervention.

**Researcher stories**
- *US-R1:* As a researcher, I want to backtest a strategy on N years of point-in-time data **so that** results are not contaminated by look-ahead or survivorship bias.
- *US-R2:* As a researcher, I want CPCV-based out-of-sample evaluation **so that** I get a *distribution* of Sharpe estimates, not a single number.
- *US-R3:* As a researcher, I want a Deflated Sharpe Ratio computed automatically over all variants tested **so that** I don't fool myself with multiple-comparisons bias.
- *US-R4:* As a researcher, I want to A/B paper-trade two parameterizations side-by-side **so that** I can promote a winner to live capital with confidence.
- *US-R5:* As a researcher, I want every backtest run to be **bitwise reproducible** from (git SHA, data hash, seed, params) **so that** results are not "magic."

**Auditor (interviewer) stories**
- *US-A1:* As an auditor, I want the README to open with the headline live numbers and an architecture diagram **so that** I can decide in 60 seconds whether this is interesting.
- *US-A2:* As an auditor, I want to see a **postmortem folder** of real incidents **so that** I know the system actually ran in anger.
- *US-A3:* As an auditor, I want a research memo (PDF) **so that** I can evaluate quant reasoning without reading code.
- *US-A4:* As an auditor, I want OpenTelemetry traces of a real order **so that** I can verify the latency claims.

**Maintainer stories**
- *US-M1:* As a maintainer, I want one-command local bring-up (`docker compose up`) **so that** I can iterate without setting up cloud accounts.
- *US-M2:* As a maintainer, I want pre-commit hooks and CI that block bad code **so that** I can't merge a regression by accident.
- *US-M3:* As a maintainer, I want strict typing (`mypy --strict`) and property tests on the risk engine **so that** correctness is enforced by the toolchain.

---

## 4. Functional Requirements

| ID | Requirement | Priority |
|---|---|---|
| FR-1 | Stream live quotes & trades from Alpaca WebSocket for a configurable symbol universe | MUST |
| FR-2 | Persist all OHLCV ticks/bars to TimescaleDB | MUST |
| FR-3 | Execute three live strategies in parallel (SMA-ATR, x-sectional momentum, pairs) | MUST |
| FR-4 | Run a paper-only Avellaneda–Stoikov market-making strategy | SHOULD |
| FR-5 | Apply six hard risk checks synchronously before every order | MUST |
| FR-6 | Submit, track, cancel, and reconcile orders via Alpaca REST + WS | MUST |
| FR-7 | Provide a live React dashboard (positions, equity curve, risk, trades) | MUST |
| FR-8 | Provide a backtest runner with CPCV + Deflated Sharpe + bootstrap CI | MUST |
| FR-9 | Provide a kill switch (UI + CLI) with audit log and confirmation phrase to re-enable | MUST |
| FR-10 | Reconcile orders/positions against broker every 60 s | MUST |
| FR-11 | Compute and store microstructure features (OBI, micro-price, markouts) | SHOULD |
| FR-12 | Expose Prometheus `/metrics`; Grafana dashboards; OTel traces | SHOULD |
| FR-13 | Auto-restart on crash; resume from last consistent state | MUST |
| FR-14 | Daily automated backup of Postgres to S3 | MUST |
| FR-15 | Strategy enable/disable via UI without restart | SHOULD |
| FR-16 | Run a Rust hot-path L2 book updater exposed to Python via PyO3 | SHOULD |
| FR-17 | Generate a daily P&L report (PDF + email) | COULD |
| FR-18 | Expose a read-only public dashboard route for interviewer demo | COULD |

---

## 5. Non-Functional Requirements

| Category | Requirement |
|---|---|
| **Availability** | 99.5% uptime during US market hours (09:30–16:00 ET, Mon–Fri) |
| **Latency (Python path)** | tick → order submission ≤ 200 ms p99 |
| **Latency (Rust hot path)** | tick → in-process strategy callback ≤ 50 µs p99 |
| **Recovery (RTO)** | Auto-restart and reconnect within 60 s |
| **Recovery (RPO)** | Zero trade loss; Postgres `synchronous_commit = on` |
| **Scalability** | Support 100 symbols on a single t3.small without redesign |
| **Security** | Secrets in AWS Secrets Manager; broker API key never logged |
| **Auditability** | Every order has an immutable lineage row; every config change is git-tracked |
| **Reproducibility** | (git SHA, data SHA, seed) → identical backtest output |
| **Observability** | Every order has a single OTel trace from tick to fill confirmation |
| **Cost** | ≤ USD 25/month all-in (EC2 + S3 + Route53) |
| **Code Quality** | `mypy --strict` clean; ≥ 80% line coverage on `core/` modules |

---

## 6. System Architecture

### 6.1 Logical View

```
                          ┌──────────────────────┐
                          │   Alpaca Markets     │
                          │  (WS quotes + REST   │
                          │   orders + L2 IEX)   │
                          └──────────┬───────────┘
                                     │
                         ┌───────────▼────────────┐
                         │  Ingestion Service     │
                         │  (asyncio + websockets)│
                         └────┬───────────┬───────┘
                              │           │
                       writes │           │ publishes
                              ▼           ▼
                  ┌────────────────┐  ┌─────────────────┐
                  │ TimescaleDB    │  │ Redis 7         │
                  │ (ticks, bars,  │  │ (last price TTL │
                  │  orders, snaps)│  │  + pub/sub)     │
                  └─────▲──────────┘  └──────▲──────────┘
                        │                    │
                 reads  │                    │ subscribes
                        │                    │
                  ┌─────┴──────────┐   ┌─────┴───────────┐
                  │ Backtest /     │   │ Strategy        │
                  │ Research       │   │ Workers (N)     │
                  │ (offline)      │   │ (asyncio)       │
                  └────────────────┘   └─────┬───────────┘
                                             │ signals
                                             ▼
                                   ┌──────────────────┐
                                   │  Risk Engine     │
                                   │  (synchronous)   │
                                   └─────────┬────────┘
                                             │ approved orders
                                             ▼
                                   ┌──────────────────┐
                                   │ Execution Layer  │
                                   │ + TCA logger     │
                                   └─────────┬────────┘
                                             │
                                  ┌──────────┴──────────┐
                                  │  Reconciliation Job │
                                  │  (every 60 s)       │
                                  └─────────────────────┘

   ┌────────────────────────────────────────────────────────────┐
   │  FastAPI Backend  ←→  React/TS Dashboard  (REST + WS)      │
   │  Prometheus /metrics  ←→  Grafana  ←→  Alertmanager        │
   │  OpenTelemetry traces  ←→  Tempo/Jaeger                    │
   └────────────────────────────────────────────────────────────┘
```

### 6.2 Process View
- **`ingest`** (1 process): WebSocket consumer, writes Redis + Timescale.
- **`strategy`** (N processes, one per strategy): subscribe Redis, emit signals.
- **`risk_exec`** (1 process): consumes signal queue, runs risk, sends orders.
- **`api`** (1 process, Uvicorn workers): FastAPI for dashboard + research.
- **`scheduler`** (1 process): backups, reconciliation, EOD report, snapshot writer.
- **`watchdog`** (1 thread per process): heartbeats to Redis.

### 6.3 Deployment View
- **Local:** Docker Compose, 5 services + Grafana + Prometheus.
- **Prod:** Single EC2 (Ubuntu 22.04 LTS), Docker Compose under `systemd`. Postgres data on EBS gp3. S3 for backups. Route53 for `dashboard.quanta.<domain>`.

---

## 7. Component Designs

### 7.1 Ingestion Service
- Library: `alpaca-py` + raw `websockets` for L2 IEX feed.
- Maintains: in-memory L2 book (delegated to Rust extension at v2), last-trade dict.
- Emits: Redis `prices:<sym>` (string, TTL 5 s), `book:<sym>` (hash), pub/sub channel `ticks:<sym>`.
- Handles: WS disconnect → exponential backoff (1s, 2s, 4s, ..., max 30s); on reconnect, REST snapshot of last bar to bridge the gap.

### 7.2 Strategy Worker (template)
- Subscribes to one or more `ticks:<sym>` channels.
- Maintains rolling state (deque of last N ticks/bars) in process memory.
- Computes signal; if non-zero, emits `Signal(strategy_id, symbol, side, qty_target, signal_price, ts, features)` to the `signals` queue (Redis Streams).
- Each strategy is a class implementing `IStrategy`:

```python
class IStrategy(Protocol):
    id: str
    universe: list[str]
    def on_tick(self, tick: Tick, state: StrategyState) -> Signal | None: ...
    def warmup_bars(self) -> int: ...
    def params_schema(self) -> type[BaseModel]: ...
```

### 7.3 Risk Engine
- Synchronous, single-threaded, in-process with executor.
- Stateless API: `evaluate(signal, portfolio_snapshot, rules) -> Decision`.
- Loads rules from Postgres at startup; hot-reloads on Postgres NOTIFY.

### 7.4 Execution Layer
- Wraps broker adapter (`AlpacaBroker implements IBroker`).
- For each approved signal: sizing → child-order schedule (TWAP/VWAP/IS) → submit children → track fills.
- Writes every state transition to `orders` and `fills` tables.
- Computes slippage (bps) immediately on each fill, writes to `tca_events`.

### 7.5 Reconciliation Job
- Runs every 60 s.
- Pulls broker positions and open orders.
- Diffs against local DB; logs every discrepancy; auto-closes orphaned local orders that no longer exist at broker; creates an alert if positions drift.

### 7.6 FastAPI Backend
- Async; OpenAPI auto-generated; Pydantic v2 models everywhere.
- WS endpoint multiplexes (a) live tick prices, (b) portfolio updates, (c) risk state, (d) alert events.
- Backtest endpoints offload to a `ProcessPoolExecutor` to avoid blocking the loop.

### 7.7 React Dashboard
- Vite + React 19 + TypeScript + Recharts + Zustand + Tailwind.
- Single persistent WS with exponential backoff and *visible* reconnection banner.
- Routes: `/` (live), `/backtest`, `/strategies`, `/incidents`, `/about`.

### 7.8 Rust Hot Path (v2)
- Crate `quanta-book`: lock-free SPSC ring buffer + L2 book with intrusive linked list per price level.
- Exposed via PyO3 as `quanta_book.Book`.
- Benchmarks via `criterion` + HdrHistogram, results checked into `bench/` and rendered on the dashboard `/about` page.

---

## 8. Data Model & Schema

### 8.1 Core Tables (PostgreSQL 16 + TimescaleDB)

**`symbols`** — universe metadata
```
symbol VARCHAR PK, name TEXT, asset_class TEXT, exchange TEXT,
listing_date DATE, delisting_date DATE NULL, lot_size INT,
tick_size NUMERIC, active BOOLEAN
```

**`bars_1m`** *(hypertable, partition by `ts`)*
```
ts TIMESTAMPTZ, symbol VARCHAR, o NUMERIC, h NUMERIC, l NUMERIC,
c NUMERIC, v BIGINT, vwap NUMERIC, trades INT,
PRIMARY KEY (symbol, ts)
```
Compression policy: chunks > 7 days compressed.

**`ticks`** *(hypertable, partition by `ts`)* — optional, large
```
ts TIMESTAMPTZ, symbol VARCHAR, price NUMERIC, size INT,
exchange CHAR(1), conditions TEXT, tape CHAR(1)
```

**`book_snapshots`** *(hypertable)*
```
ts TIMESTAMPTZ, symbol VARCHAR, side CHAR(1),
levels JSONB,  -- [{price, size}, ...]
seq BIGINT
```

**`strategies`**
```
id UUID PK, name TEXT UNIQUE, version TEXT,
params JSONB, status TEXT CHECK (status IN ('disabled','paper','live')),
created_at TIMESTAMPTZ, updated_at TIMESTAMPTZ, updated_by TEXT
```

**`signals`**
```
id UUID PK, strategy_id UUID FK, symbol VARCHAR, side CHAR(1),
qty NUMERIC, signal_price NUMERIC, features JSONB,
generated_at TIMESTAMPTZ, decided_at TIMESTAMPTZ,
decision TEXT CHECK (decision IN ('approved','rejected','throttled')),
reject_reason TEXT NULL
```

**`orders`**
```
id UUID PK, broker_order_id TEXT UNIQUE, signal_id UUID FK,
symbol VARCHAR, side CHAR(1), qty NUMERIC, type TEXT, limit_price NUMERIC,
status TEXT, submitted_at TIMESTAMPTZ, terminal_at TIMESTAMPTZ,
parent_order_id UUID NULL,  -- for execution algo children
exec_algo TEXT
```

**`fills`**
```
id UUID PK, order_id UUID FK, qty NUMERIC, price NUMERIC,
fee NUMERIC, ts TIMESTAMPTZ, liquidity TEXT  -- 'maker'/'taker'
```

**`tca_events`**
```
fill_id UUID PK FK, signal_price NUMERIC, mid_at_signal NUMERIC,
mid_at_submit NUMERIC, mid_at_fill NUMERIC,
slippage_bps NUMERIC, markout_1s_bps NUMERIC, markout_10s_bps NUMERIC,
markout_60s_bps NUMERIC
```

**`portfolio_snapshots`** *(hypertable)*
```
ts TIMESTAMPTZ, total_value NUMERIC, cash NUMERIC,
unrealized_pnl NUMERIC, realized_pnl_today NUMERIC,
drawdown_from_peak NUMERIC, gross_exposure NUMERIC,
net_exposure NUMERIC, num_positions INT,
positions JSONB
```

**`risk_events`**
```
id UUID PK, ts TIMESTAMPTZ, severity TEXT, kind TEXT,
signal_id UUID NULL, payload JSONB
```

**`incidents`** — manually-curated postmortems linked to ranges
```
id UUID PK, started_at TIMESTAMPTZ, ended_at TIMESTAMPTZ,
severity TEXT, title TEXT, summary MD, root_cause MD,
fix_commits TEXT[], regression_test_path TEXT
```

**`audit_log`**
```
id BIGSERIAL PK, ts TIMESTAMPTZ, actor TEXT, action TEXT,
target TEXT, payload JSONB, ip INET
```

**`pit_facts`** — point-in-time data store
```
key TEXT, as_of_ts TIMESTAMPTZ, effective_ts TIMESTAMPTZ,
value JSONB, source TEXT,
PRIMARY KEY (key, as_of_ts, effective_ts)
```

### 8.2 Indexes
- `bars_1m (symbol, ts DESC)`
- `signals (strategy_id, generated_at DESC)`
- `orders (status) WHERE status NOT IN ('filled','cancelled','rejected')` — partial index for open orders
- `fills (order_id)`, `fills (ts DESC)`
- `audit_log (actor, ts DESC)`

### 8.3 Retention
- `ticks`: keep 30 days raw, then drop (research uses bars).
- `bars_1m`: keep forever, compress > 7 d.
- `book_snapshots`: keep 14 days raw.
- Backups: daily `pg_dump --format=custom` to S3 with 30-day retention, 1 yearly snapshot.

---

## 9. API Specification

### 9.1 REST Endpoints

| Method | Path | Auth | Purpose |
|---|---|---|---|
| GET | `/api/health` | none | Liveness + dependency status |
| GET | `/api/positions` | bearer | Current positions w/ unrealized P&L |
| GET | `/api/portfolio/snapshot` | bearer | Latest portfolio_snapshot row |
| GET | `/api/trades?from&to&symbol&strategy&limit&cursor` | bearer | Paginated fills |
| GET | `/api/orders?status` | bearer | Open / recent orders |
| GET | `/api/signals?strategy_id&since` | bearer | Signal stream view |
| GET | `/api/metrics/performance?strategy_id&window` | bearer | Sharpe, PSR, DSR, MaxDD, Calmar, profit factor |
| GET | `/api/metrics/tca?from&to` | bearer | Slippage + markout aggregates |
| POST | `/api/backtest` | bearer | Submit backtest job; returns `job_id` |
| GET | `/api/backtest/{job_id}` | bearer | Status + result |
| GET | `/api/backtest/{job_id}/events` | bearer | SSE progress stream |
| GET | `/api/strategies` | bearer | List strategies + status |
| POST | `/api/strategies/{id}/toggle` | bearer | Enable/disable; writes audit row |
| PATCH | `/api/strategies/{id}/params` | bearer | Update params (validated against schema) |
| POST | `/api/risk/kill` | bearer + phrase | Kill switch: cancel all + flatten + freeze |
| POST | `/api/risk/resume` | bearer + phrase | Re-enable trading; requires typed phrase |
| GET | `/api/incidents` | bearer | Postmortem list |
| GET | `/metrics` | none (internal) | Prometheus exposition |

### 9.2 WebSocket
`GET /ws/live` — multiplexed JSON messages:
```json
{ "type": "tick",       "symbol": "SPY", "price": 502.13, "ts": "..." }
{ "type": "portfolio",  "total_value": ..., "drawdown_from_peak": ..., ... }
{ "type": "risk",       "daily_pnl_pct": -0.6, "halt": false, "limits": {...} }
{ "type": "alert",      "severity": "P2", "title": "...", "body": "..." }
{ "type": "fill",       "symbol": "SPY", "qty": 5, "price": 502.10, "slippage_bps": 1.2 }
```

### 9.3 Auth
- Local dev: bearer token in `.env`.
- Prod: bearer token in AWS Secrets Manager + IP allowlist on EC2 security group. No public unauthenticated routes that touch money.

---

## 10. Strategies Catalogue

All strategies run on **Alpaca Paper** against live market data. Capital allocation refers to a notional split of the simulated USD 100k paper account.

| ID | Name | Class | Mode | Universe | Notional Allocation (paper) |
|---|---|---|---|---|---|
| S1 | `sma_atr` | Trend / breakout | Paper | SPY, QQQ, IWM | 35% |
| S2 | `xs_momentum` | Cross-sectional momentum | Paper | S&P 100 subset (50 names) | 35% |
| S3 | `pairs_spy_qqq` | Stat-arb (cointegration + Kalman β) | Paper | (SPY, QQQ) | 15% |
| S4 | `mm_avellaneda` | Market making | Paper | One liquid ETF | 15% |

### 10.1 Common Strategy Contract
- Warmup before first signal.
- All signals reference the **PIT** view of data — no `df.iloc[-1]` on the same bar that's being acted on; signals always lag by one bar.
- Every parameter has a Pydantic schema, JSON-serializable, validated on save.

### 10.2 S1: SMA + ATR
- Fast/slow SMA (default 10/30).
- ATR(14) for vol normalization.
- Position size: `qty = round_lot(risk_per_trade * portfolio / (k * ATR * price))`, `k = 2`.
- Stop: `entry - 1.5 * ATR` (long) / `entry + 1.5 * ATR` (short).
- Skip-bar enforcement via `signal = sma_signal.shift(1)`.

### 10.3 S2: Cross-Sectional Momentum
- Lookback 252 trading days, skip last 21.
- Rank by return; long top quintile, hold cash otherwise (long-only v1).
- Monthly rebalance, executed via TWAP over 30 minutes after open.
- Universe sourced from PIT membership table (survivorship-bias-free).

### 10.4 S3: Pairs (SPY/QQQ)
- Engle-Granger cointegration test on rolling 1-year window; refuse to trade if p > 0.05.
- Hedge ratio β estimated by **Kalman filter** (state-space model).
- Spread z-score; enter at |z| > 2, exit at |z| < 0.5.
- Hard time-stop at 10 trading days.

### 10.5 S4: Avellaneda–Stoikov MM (paper only)
- Reservation price `r = s − q γ σ² (T−t)`.
- Optimal half-spread `δ* = γσ²(T−t) + (2/γ) ln(1 + γ/k)`.
- κ fitted from observed fill arrivals as a function of distance from mid.
- Inventory hard cap; auto-flatten 5 minutes before close.
- Tracks **inventory PnL vs. spread PnL** separately for analysis.

---

## 11. Risk Engine Specification

### 11.1 Hard Rules (synchronous, in order)

| # | Rule | Default | Halt scope on breach |
|---|---|---|---|
| R1 | Max position notional per symbol | 10% portfolio | Order rejected |
| R2 | Max sector exposure | 30% | Order rejected |
| R3 | Daily loss limit (realized + unrealized since 00:00 UTC) | -2% portfolio | **Halt all trading** until 00:00 UTC |
| R4 | All-time max drawdown | -20% from peak | **Halt all trading** until human resume |
| R5 | Per-trade stop loss | 1.5 × ATR | Stop order placed on fill |
| R6 | Order rate (sliding 60 s) | 10 orders/min total | Order rejected, alert |
| R7 | Stale data guard | tick age > 10 s | Order rejected |
| R8 | Broker connectivity | last heartbeat > 30 s | **Halt all trading** |

### 11.2 State Machine
```
RUNNING ──(R3 breach)──► HALTED_DAILY ──(00:00 UTC tick)──► RUNNING
RUNNING ──(R4 breach)──► HALTED_DD     ──(operator resume + phrase)──► RUNNING
RUNNING ──(R8 breach)──► HALTED_FEED   ──(broker recovered)──► RUNNING
ANY     ──(kill switch)──► KILLED      ──(operator resume + phrase)──► RUNNING
```

### 11.3 Kill Switch
- Action: cancel-all open orders, market-close all positions, freeze risk engine in `KILLED`.
- UI: large red button + 5-second hold.
- CLI: `quanta risk kill --reason "..."`
- Re-enable requires typed phrase: `RESUME-TRADING-<YYYYMMDD>`.

### 11.4 Property-based Tests (must pass in CI)
- For any random portfolio + random rule set, `evaluate()` is **deterministic**.
- For any signal that violates rule R*i*, the decision **must** be `rejected` with `reject_reason` containing `"R*i*"`.
- Engine **never** sends an order while in `HALTED_*` or `KILLED`.

---

## 12. Execution Layer Specification

### 12.1 Execution Algos
- **`MARKET`** — immediate (default for stops).
- **`LIMIT`** — single shot at provided price; expires at end of session.
- **`TWAP(parent_qty, T_minutes, n_slices)`** — evenly-sliced child orders.
- **`VWAP(parent_qty, profile_table)`** — weighted by historical intraday volume profile.
- **`POV(parent_qty, max_pct=10)`** — child sizes bounded by % of trailing 1-min volume.
- **`IS(parent_qty, T, lambda_risk)`** — Almgren–Chriss closed-form schedule using own impact model.

### 12.2 TCA (Transaction-Cost Analysis)
- Captured per fill: signal_price, mid at signal/submit/fill, slippage bps, markouts at 1/10/60 s.
- Aggregates exposed at `/api/metrics/tca`.
- Self-fitted impact model (OLS on `Impact ~ Q/ADV + σ·sqrt(Q/ADV)`) re-trained nightly.

### 12.3 Order Lifecycle Invariants
- Every order has exactly one row in `orders` and ≥ 0 rows in `fills`.
- Every state transition is logged with monotonic `seq`.
- No order is *ever* sent to broker without first being persisted in `orders` (ID generated locally → reused as `client_order_id`).

---

## 13. Microstructure & Research Stack

### 13.1 Features Computed Per Tick
- **OBI** (top-k order book imbalance), **micro-price**, quoted spread, effective spread.
- **Trade sign** via Lee–Ready.
- **Realized vol**: 5-min, 30-min Garman–Klass and Yang–Zhang from bars.
- **VPIN** with volume buckets sized at 1/50 of ADV.

### 13.2 Backtester
- Two engines:
  - `bar_engine` — vectorized NumPy/Polars; for parameter sweeps.
  - `event_engine` — event-driven; replays ticks/bars in chronological order; supports execution algos.
- Both share the **same** strategy class; conformance test ensures their P&L matches within 1 bp on a deterministic fixture.
- **CPCV** module: combinatorial purged k-fold CV with embargo.
- **Stat tests** module: PSR, DSR, stationary block bootstrap, White's Reality Check, Hansen's SPA.
- **Reproducibility manifest**: every run writes `run.yaml` with `git_sha`, `data_sha256`, `seed`, `params_hash`, `image_sha`.

### 13.3 PIT Data Store
- All external facts (index membership, splits, dividends, fundamentals if used) stored in `pit_facts` keyed by `(key, as_of_ts, effective_ts)`.
- Backtest API takes a `view_date`; queries return only rows with `as_of_ts <= view_date`.

### 13.4 Survivorship-Bias-Free Universe
- `symbols.delisting_date` populated from a free or paid source; backtests at date *D* include every symbol with `listing_date <= D < coalesce(delisting_date, ∞)`.

---

## 14. Latency-Sensitive Hot Path (Rust/C++)

### 14.1 Scope (v2, post-MVP)
- Crate `quanta-book` (Rust, edition 2024).
  - SPSC ring buffer (`crossbeam` or hand-rolled) between WS reader thread and book updater.
  - L2 book using intrusive linked list per price level + B-tree of price levels.
  - O(1) best-bid/ask access.
  - PyO3 bindings: `Book.apply_delta`, `Book.snapshot`, `Book.bbo`.

### 14.2 Benchmarks (committed to repo)
- Microbench: `criterion` — apply\_delta latency distribution.
- Endbench: tick-arrival → strategy callback latency.
- HdrHistogram, p50 / p99 / p999 reported.
- Pinned threads (`taskset`), `chrt -r` for SCHED_FIFO, frequency scaling disabled, mlocked memory.

### 14.3 Acceptance
- p99 `apply_delta` < 1 µs.
- p99 in-process tick→callback < 50 µs on EC2 t3.small (subject to noisy-neighbor caveats explicitly noted).

---

## 15. Observability, Reliability, Ops

### 15.1 Metrics (Prometheus)
- Counters: `signals_total{strategy,decision}`, `orders_submitted_total`, `fills_total`, `risk_breaches_total{rule}`, `ws_disconnects_total`.
- Histograms: `tick_to_order_seconds`, `order_to_fill_seconds`, `slippage_bps`.
- Gauges: `portfolio_value_usd`, `daily_pnl_pct`, `drawdown_from_peak_pct`, `open_positions`, `broker_ws_connected`.

### 15.2 Tracing (OpenTelemetry)
- Single trace per signal: spans `tick.received` → `strategy.evaluate` → `risk.evaluate` → `broker.submit` → `broker.fill_received` → `db.persist_fill`.
- Exported to Tempo (or Jaeger locally).

### 15.3 Logging
- `structlog` JSON; mandatory fields: `ts`, `level`, `service`, `trace_id`, `signal_id?`, `order_id?`.
- Centralized in CloudWatch Logs (prod) / Loki (local).

### 15.4 Alerts (Alertmanager → Telegram + email)
| Severity | Trigger | Routing |
|---|---|---|
| P1 | Risk halt fired; broker WS down > 5 min; Postgres write failure | Telegram + SMS |
| P2 | Daily P&L within 50% of halt threshold; reconciliation discrepancy | Telegram |
| P3 | Latency p99 > 2× SLO for 5 min; CPU > 80% sustained | Email |

### 15.5 Watchdog
- Each long-running process writes `watchdog:<service>` to Redis with TTL 60 s.
- A small Lambda (or local cron in dev) checks every 30 s; missing key fires P1.

### 15.6 Backups & DR
- Nightly `pg_dump` → S3, 30-day retention.
- Quarterly restore drill — restore to a fresh container, run smoke test, document time taken.
- Disaster runbook in `docs/runbooks/disaster.md`.

### 15.7 Runbooks (in `docs/runbooks/`)
- `wsdrop.md`, `risk_halt.md`, `db_full.md`, `bad_deploy_rollback.md`, `disaster.md`, `kill_switch.md`.

---

## 16. Security Model

- **Secrets:** AWS Secrets Manager in prod; `.env` (git-ignored) locally; `detect-secrets` in pre-commit.
- **Network:** EC2 security group — SSH (22) from operator IP only; dashboard (443) behind Cloudflare with token-gated route or basic auth + IP allowlist; nothing else public.
- **TLS:** Caddy reverse proxy with auto-LetsEncrypt.
- **Broker key:** loaded into process memory via env var injected from Secrets Manager; never written to logs (custom `structlog` processor scrubs known patterns).
- **AuthN/AuthZ:** single-operator bearer token (rotated monthly); no multi-user.
- **Audit:** every state-changing API call writes an `audit_log` row; logs shipped to immutable bucket.
- **Dependencies:** `pip-audit` + `cargo audit` + `npm audit` in CI; weekly Dependabot.
- **OWASP-aware:** all DB access via SQLAlchemy parameterized queries; CORS restricted to dashboard origin; CSP header set.

---

## 17. DevOps, CI/CD, Environments

### 17.1 Environments
| Env | Purpose | Broker | Capital |
|---|---|---|---|
| `local` | Dev laptop | Alpaca paper (dev key) | simulated |
| `staging` | EC2 t3.micro mirror | Alpaca paper (staging key) | simulated |
| `prod` | EC2 t3.small | Alpaca paper (prod key) | simulated USD 100k |

> A **future** `live` environment is reserved but not built in v1. Promotion path is documented in `docs/runbooks/go_live.md` (gated on ≥ 6 months stable paper, PSR > 50%, and a peer review).

### 17.2 CI (GitHub Actions)
- **`lint`** — `ruff`, `black --check`, `mypy --strict`, `bandit`, `detect-secrets`, `cargo clippy`, `cargo fmt --check`.
- **`unit`** — `pytest -q`, `cargo test`.
- **`property`** — `hypothesis` suites (risk, book, PnL).
- **`backtest_regression`** — replay a fixed dataset; assert headline metrics within 1% of golden values; fail otherwise.
- **`integration`** — bring up Docker Compose; run smoke trade against Alpaca paper; tear down.
- **`security`** — `pip-audit`, `cargo audit`, `npm audit --omit=dev`.
- **`no_live_endpoints`** — grep guard from §2.5 Safeguard 4; fails the build if any live-endpoint string appears outside `tests/` and `docs/`.
- **`paper_only_runtime`** — spins up the API container and asserts `/about` reports `PAPER MODE · verified`.
- **`build`** — multi-arch Docker images, pushed to GHCR, tagged with git SHA.

### 17.3 CD
- Manual promotion from `staging` to `prod` via tagged release.
- Deploy = SSH → `git pull` (pinned tag) → `docker compose pull && up -d`.
- Post-deploy: smoke test hits `/api/health`; if it fails, auto-rollback to previous tag.
- Dashboard footer always shows: `version vX.Y.Z · sha abc1234 · up 3d 4h`.

### 17.4 Pre-commit
- `ruff`, `black`, `mypy`, `detect-secrets`, `end-of-file-fixer`, `trailing-whitespace`, `shellcheck`.

---

## 18. Testing Strategy

| Layer | Tool | What we test |
|---|---|---|
| Unit | `pytest` | Pure functions: indicators, sizing, PnL math, schema validators |
| Property | `hypothesis` | Risk engine invariants, order-book replay equivalence, PnL idempotence |
| Mutation | `mutmut` | Risk engine: any surviving mutant = missing test |
| Integration | `pytest` + Docker Compose | API ↔ DB ↔ Redis flows, WS reconnect |
| Contract | `schemathesis` | OpenAPI conformance for FastAPI |
| Backtest regression | custom | Sharpe of golden run within 1% |
| Latency bench | `criterion` + HdrHistogram | Hot path SLOs |
| Chaos (manual quarterly) | `tc qdisc` netem | Inject WS latency / packet loss; verify graceful degradation |
| End-to-end manual | scripted | Full paper trade cycle, kill switch, recovery |

Coverage target: **≥ 80% on `core/` (risk, execution, broker)**, ≥ 60% overall.

---

## 19. Project Plan & Milestones (18 Weeks)

### 19.1 Phases

**Phase A — Base System (Weeks 1–10)** — the original spec.
**Phase B — Jane Street–Tier Add-Ons (Weeks 11–18)** — see [JANE_STREET_TIER_ADDONS.md](JANE_STREET_TIER_ADDONS.md).

### 19.2 Milestone Table

| Wk | Milestone | DoD (objective) |
|---|---|---|
| 1 | Data layer | Alpaca WS live; Postgres + Timescale up; `bars_1m` populating for SPY/QQQ |
| 2 | Strategy engine v1 | S1 (SMA-ATR) emits paper signals; visible in DB |
| 3 | Backend API | `/api/positions`, `/api/trades`, `/ws/live` returning real data |
| 4 | Frontend core | Dashboard renders live equity curve + position table from WS |
| 5 | Risk engine | All 8 rules implemented; property tests green; mutation score ≥ 80% on `risk/` |
| 6 | Paper validation | 2 weeks paper trading, 3 strategies (S1, S2, S3) running, no crashes; reconcile = 100% |
| 7 | Deployment | Docker Compose on EC2; CloudWatch + Telegram alerts; auto-restart verified |
| 8 | Backtester v1 | Bar engine; event engine; conformance test passes; backtest UI works |
| 9 | 24/5 paper hardening | System survives a full week unattended; reconciliation 100%; first incident postmortem written |
| 10 | MVP write-up | README, architecture diagram, ≥ 50 commits, public GitHub |
| 11 | PIT + survivorship | `pit_facts` table; backtests take `view_date`; delisted tickers in `symbols` |
| 12 | Stat rigor | CPCV, DSR, PSR, bootstrap CI integrated into backtest reports |
| 13 | Microstructure | L2 ingestion; OBI / micro-price / markouts persisted; TCA dashboard live |
| 14 | Avellaneda–Stoikov | S4 paper-running; inventory vs. spread P&L decomposition shown |
| 15 | Rust hot-path | `quanta-book` crate; PyO3; benchmarks committed; latency table on `/about` |
| 16 | Execution algos | TWAP/VWAP/POV/IS implemented; own impact model fitted nightly |
| 17 | Ops upgrade | Prometheus + Grafana + OTel; kill switch (UI+CLI); stress-test panel |
| 18 | Packaging | Research memo PDF; 3+ postmortems; final README; live track record snapshot |

### 19.3 Resume-Update Cadence
- **Wk 4:** Project added with "in development" tag and tech stack.
- **Wk 6:** Add early paper metrics + "running 24/5 against live market data on Alpaca Paper."
- **Wk 10:** Add MVP metrics (Sharpe, MaxDD, months running, fills count).
- **Wk 18:** Final bullet — Sharpe + PSR + DSR + p99 latency + months running + fills.

**Resume framing tip (paper-only is fine):** Lead with the engineering and statistical claims, not the dollar P&L. Example bullet:

> *"Built a production full-stack algorithmic trading system (Python/FastAPI/React/Postgres+Timescale/Redis/Rust); ran 4 months unattended on EC2 against live US equity market data via Alpaca Paper, executing 500+ simulated fills across 4 strategies (trend, x-sectional momentum, Kalman-pairs, Avellaneda–Stoikov MM); Sharpe 1.1 / PSR 67% after CPCV + Deflated-Sharpe adjustment; Rust L2-book hot path at p99 < 50 µs tick→callback; Prometheus + Grafana + OpenTelemetry; verified kill switch and 99.6% market-hours uptime."*

---

## 20. Risk Register

| ID | Risk | Likelihood | Impact | Mitigation |
|---|---|---|---|---|
| RR-1 | Real-money loss exceeds tolerance | — | — | **Eliminated by design** — v1 is paper-only. R3/R4 risk halts + kill switch still implemented and tested as if live. |
| RR-2 | Broker API outage | M | M | Reconciliation; HALTED_FEED state; manual override doc |
| RR-3 | Look-ahead bug in backtest | H | H | PIT store; `shift(1)` lint rule; conformance test bar↔event |
| RR-4 | Strategy overfit to recent regime | H | M | CPCV + DSR; PSR < 50% gates live promotion |
| RR-5 | EC2 instance crash | L | M | Auto-restart; daily Postgres backup; runbook |
| RR-6 | Secret leak (broker key in git) | L | H | `detect-secrets`; pre-commit; key rotation; CI scan |
| RR-7 | Burnout on 18-week plan | M | M | Phase B is optional ladder; MVP at Wk 10 is already shippable |
| RR-8 | Recruiter cycle ends before Phase B | M | M | Wk 10 deliverable is resume-ready; Phase B = upside |

---

## 21. Definition of Done

The project is **DONE** when, simultaneously:

- [ ] System has been running on Alpaca **paper** against live market data for ≥ 4 months with documented uptime ≥ 99.5% during market hours.
- [ ] At least one strategy has paper PSR > 50% after CPCV + DSR adjustment.
- [ ] Public GitHub repo has README, architecture diagram, run instructions, license.
- [ ] Research memo (PDF, ≥ 6 pages) committed to `docs/`.
- [ ] At least 3 real postmortems written in `notebooks/postmortems/`.
- [ ] Rust hot-path benchmarks committed with HdrHistogram outputs.
- [ ] Grafana dashboard screenshot in README; OTel trace example in `docs/`.
- [ ] CI green on `main`; coverage badge ≥ 80% on `core/`.
- [ ] `mypy --strict` clean.
- [ ] Kill switch verified end-to-end at least once in prod (paper).
- [ ] All five paper-only safeguards from §2.5 are implemented; `no_live_endpoints` and `paper_only_runtime` CI jobs are green; the dashboard `/about` page shows **PAPER MODE · verified**.
- [ ] Owner can answer any question from the [interview signal map] without notes.

---

## 22. Appendix A — Glossary

| Term | Meaning |
|---|---|
| **PIT** | Point-in-Time — data view as it would have been known on a given date |
| **CPCV** | Combinatorial Purged Cross-Validation (López de Prado) |
| **PSR** | Probabilistic Sharpe Ratio |
| **DSR** | Deflated Sharpe Ratio |
| **OBI** | Order Book Imbalance |
| **Markout** | Mid-price change at horizon *h* after a fill, signed by trade direction |
| **VPIN** | Volume-Synchronized Probability of Informed Trading |
| **TCA** | Transaction Cost Analysis |
| **TWAP / VWAP / POV / IS** | Time/Volume/Participation/Implementation-Shortfall execution algos |
| **TOCTOU** | Time-of-Check-Time-of-Use race condition |
| **RTO / RPO** | Recovery Time / Recovery Point Objective |
| **MTTR** | Mean Time To Recovery |

---

## 23. Appendix B — Repo Layout

```
quanta/
├── README.md
├── LICENSE
├── docker-compose.yml
├── docker-compose.prod.yml
├── pyproject.toml
├── Cargo.toml                 # workspace
├── crates/
│   └── quanta-book/           # Rust L2 book + PyO3 bindings
├── apps/
│   ├── api/                   # FastAPI
│   ├── ingest/                # Alpaca WS consumer
│   ├── strategy/              # Worker entrypoints
│   ├── risk_exec/             # Risk + execution
│   └── scheduler/             # Cron-y jobs
├── core/
│   ├── broker/                # IBroker + AlpacaBroker
│   ├── risk/                  # Rules + state machine
│   ├── execution/             # Algos (TWAP/VWAP/POV/IS) + TCA
│   ├── strategies/            # S1..S4
│   ├── data/                  # PIT store, schemas (Pandera)
│   └── microstructure/        # OBI, micro-price, VPIN, Lee-Ready
├── research/
│   ├── backtest/              # bar_engine, event_engine
│   ├── stats/                 # PSR, DSR, CPCV, bootstrap
│   └── notebooks/
│       └── postmortems/
├── frontend/                  # Vite + React + TS
├── infra/
│   ├── terraform/             # EC2, S3, Secrets, Route53
│   ├── systemd/
│   ├── prometheus/
│   ├── grafana/
│   └── alertmanager/
├── docs/
│   ├── architecture.md
│   ├── runbooks/
│   ├── research_memo.pdf
│   └── adr/                   # Architecture Decision Records
├── tests/
│   ├── unit/
│   ├── property/
│   ├── integration/
│   └── regression/            # backtest golden values
├── bench/                     # criterion outputs, HdrHistogram dumps
├── scripts/                   # one-off ops scripts
├── .github/workflows/
└── .pre-commit-config.yaml
```

---

*End of design document. Companion file: [JANE_STREET_TIER_ADDONS.md](JANE_STREET_TIER_ADDONS.md).*
