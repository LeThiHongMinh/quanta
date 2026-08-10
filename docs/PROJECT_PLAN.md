# Project Plan — Finding-First Redesign

> The architecture (Tick-to-Trade engine, C++20, SPSC rings, pinned threads,
> ITCH 5.0 replay, A–S quoter, `rdtscp` + HdrHistogram) is unchanged. What
> changes is what the project is **for**. The engine is a measurement
> instrument. The project is the **finding** the instrument produces.

---

## Table of contents

1. [Finding selection](#1-finding-selection)
2. [Revised build plan](#2-revised-build-plan)
3. [Analysis methodology](#3-analysis-methodology)
4. [Resume bullets](#4-resume-bullets)
5. [Interview conversation map](#5-interview-conversation-map)
6. [Honest failure modes](#6-honest-failure-modes)

---

## 1. Finding selection

### Recommendation: **Direction A — queue-position adverse-selection alpha**

Measure how realized adverse-selection cost (post-trade markout) varies with
queue position at submission time, across millions of fills in NASDAQ ITCH L3
data. Quantify the effect in basis points per fill. Stratify across confounds
(order size, time of day, regime). Test for statistical significance and
report confidence intervals.

The headline finding shape:

> "Top-quintile queue position reduces 1-second markout cost by **2–3×** vs.
> bottom quintile across **50M+ events** on AAPL, controlling for size and
> time of day. Effect persists at p < 1e-6 (Mann-Whitney) with bootstrap
> 95% CI **[a, b]**. Implied queue-position premium: **Y bps per passive fill**."

### Why this direction wins for this candidate

**Time-to-first-finding.** Direction A needs only: ITCH parser, LOB with
queue-position tracking, markout calculator, statistical test. That is the
minimum sprint deliverable. Directions B and C require more upstream
infrastructure (full A-S quoter for B and C, Hawkes MLE for C) before
producing anything analytical. With a 60-hour sprint and a finding-first goal,
A is the only direction that can produce a defensible result inside the
sprint.

**Result-risk profile.** The queue-position adverse-selection effect is
**robustly documented in microstructure literature** (Cont & Kukanov 2014,
Stoikov-Saglam 2009, Moallemi & Yuan 2017) across symbols, venues, and
years. The probability that *some* effect exists in AAPL ITCH is essentially
1. The interesting questions are *how large*, *how it varies with confounds*,
and *whether the candidate's specific quantification matches or contradicts
published numbers*. Direction C (Hawkes-A-S beats static A-S) has genuinely
mixed empirical support on single-symbol single-month data and may produce a
null even with perfect execution. Direction B always produces *some*
optimization but the headline is commodity ("I sped up C++ code by N%").

**Dual-audience landing.** The finding speaks to traders directly (it is a
microstructure result) and to devs directly (the measurement is impossible
without the infrastructure — and that infrastructure becomes the bullet's
second clause). Direction B is dev-only and bores traders; Direction C is
researcher-coded and is harder for traders to engage with conversationally.

**Math-background fit.** The analysis is statistics-heavy:
non-parametric hypothesis testing, bootstrap CIs, stratified comparison,
confound control. This is exactly where the Stochastic Processes + Prob/Stat
coursework converts into something tangible on the resume.

**Continuity with existing systems edge.** The infrastructure to produce the
finding is the same C++ replay-LOB-fill-sim pipeline that already showcases
the FreeRTOS → userspace systems story. No work wasted.

### Why not Direction B (latency optimization story)

Two structural problems:

1. **Commodity headline.** "I sped up my hashmap and dropped p99 latency by
   N%" is a bullet shape every CS undergrad with a systems class can write.
   Without an external comparison (is your *baseline* good? your *target*
   good?) the number is uncalibrated. A senior dev knows the numbers depend
   entirely on the baseline you started from.
2. **No conversation surface for traders.** The optimization story is purely
   dev-coded. In a trader interview, "I optimized cache misses" is a
   conversational dead-end. The finding-first approach should generate
   *content* for the interview, not just credentials.

Direction B is still *useful* — it should be part of the project, and the
per-stage latency breakdown and bottleneck identification become a **second
finding** in weeks 5–6 once the primary finding is locked in. But it is
not the lead.

### Why not Direction C (Hawkes-A-S beats static A-S)

Three problems:

1. **Time-to-first-finding is far too long.** Direction C requires the full
   A-S quoter implemented, calibrated on multiple sessions, *and* a Hawkes
   MLE working, *and* online recursive intensity in C++ — before producing a
   single comparable PnL number. That is the entire 8-week core build before
   you have a sentence to put on the resume.
2. **Result risk is genuinely high.** Empirical literature on
   Hawkes-augmented quoting is mixed on individual-symbol short-window data.
   On a single symbol over a single month, the Hawkes-vs-static PnL delta is
   often within calibration noise. A null result here is much harder to
   defend than a null result in Direction A.
3. **Headline depends on a strategy contest in a simulator you wrote.** The
   reviewer's question is "how do I know your fill sim isn't biased toward
   one strategy?" — and that question is much harder to dispatch than "did
   you measure the same effect Cont and Kukanov measured?".

Direction C is a good **Week 7–8 extension** if the primary finding lands
cleanly and there is time to add a second one. Not the lead.

### Single biggest risk and mitigation

**Risk:** the measured queue-position effect on AAPL 2020 is statistically
significant but small in magnitude — say, top-quintile is only 1.2× better
than bottom-quintile rather than the 2–3× the literature suggests. This
happens if (a) AAPL is so liquid that informed flow is fully absorbed across
the queue rather than concentrated at the front, (b) the chosen date range
straddles a regime where adverse selection was unusually low, or (c) hidden-
order density is so high that visible queue position is a poor proxy for
true queue position.

**Mitigation, in order:**

1. **Run the analysis on day 5 of the sprint, not week 7.** Get the headline
   number into a notebook before any infrastructure polish. If the number is
   weak, there are seven weeks left to investigate why and pivot.
2. **Have an honest secondary finding ready as the lead if the primary is
   weak.** Specifically: report the **size-stratified** effect (queue
   position matters more for small orders than large orders — large orders
   take longer to fill from any queue position and dilute the front-vs-back
   distinction). Or report the **time-of-day-stratified** effect (the
   premium is much larger at the open than midday). One of these
   stratifications will almost certainly produce a sharp, publishable
   contrast even if the unstratified pooled effect is weak.
3. **Pre-register the negative version of the finding.** Write the resume
   bullet *now* in both "strong" and "mixed" forms (Section 4). The mixed
   form is still publishable and still generates interview conversation.

The hostile-interview answer to a weak result: *"My pooled effect is 1.2×,
much smaller than Cont's 2014 numbers. Stratifying by time of day, the open
shows a 4× effect that disappears by 10:30, suggesting the queue-position
premium is dominated by post-auction information resolution rather than
continuous adverse selection. This contradicts the 'queue position always
matters' folk wisdom and suggests the right MM policy is regime-conditional."*
This is a **better** result than a clean 2.3× confirmation. A surprising
qualitative finding beats a clean quantitative replication.

---

## 2. Revised build plan

### Reframing

The build plan is reorganized around **time to first finding**, not time to
infrastructure completion. The minimum viable pipeline that can produce a
defensible queue-position effect is much smaller than the full architecture
described in the README. Build *that* first, get the analysis running, then
deepen.

The deep latency infrastructure (rdtscp/HdrHistogram, full SPSC pipeline,
per-stage breakdown) is *still built* but is **moved to weeks 5–6** as a
"second finding" — bottleneck identification — once the primary finding is
locked in.

### Sprint (6 days × ~7 effective hours = ~42 hours)

The 7-effective-hour assumption accounts for cognitive degradation on a
solo 10-hour day. If the candidate is fresher than expected, that's
secondary-deliverable territory.

#### Day 1 — ITCH parser + data acquisition

- **Primary:** download a single trading day of LOBSTER sample data for
  AAPL (or one day of NASDAQ ITCH 5.0 from a free academic source);
  implement parser for `S, R, A, F, E, C, X, D, U` message types in C++;
  load full day into in-memory event vector. CMake + Ninja build skeleton.
- **Secondary:** add gtest framework; one hand-crafted test case per
  message type.
- **Hard stop:** if message parsing for `F` and `U` is taking > 1 hour,
  skip them and parse only `A, E, C, X, D`. This subset is sufficient for
  the full analysis.
- **"Done" looks like:** `./parse_itch <file>` prints message-count
  totals that match the published daily summary for AAPL on that date.

#### Day 2 — LOB with order tracking

- **Primary:** intrusive doubly-linked list per price level; hashmap
  price → level; **per-order tracking** of `(order_ref, side, price, size,
  submit_time)` so we can later compute queue position at submission for
  any executed order. Apply full day's events to the LOB; verify NBBO at
  end-of-day matches a known reference.
- **Secondary:** property test — random valid event sequences preserve
  total-size and NBBO-ordering invariants.
- **Hard stop:** if intrusive lists are taking too long, use `std::list`.
  The asymptotics are bad but correctness comes first; you can swap the
  data structure in week 5.
- **"Done" looks like:** for any time `t` in the day and any executed
  order `o`, the LOB can return `queue_position(o)` =
  sum-of-sizes-ahead-of-`o` at `o.submit_time`.

#### Day 3 — Queue position at submit + fill labeling

- **Primary:** for **every executed order** in the day (i.e., every order
  that received an `Order Executed` message), record
  `(symbol, side, price, size, submit_time, queue_position_at_submit,
   exec_time, exec_price)` into a tidy CSV / Parquet table. This is the
  unit of observation for the analysis.
- **Secondary:** also record `(spread_at_submit,
  inside_book_depth_at_submit, time_of_day_bucket)` as covariates for
  later stratification.
- **Hard stop:** if Parquet is annoying, just emit CSV. The dataset is
  ~100k–500k rows; pandas will eat it.
- **"Done" looks like:** `fills_aapl_YYYY-MM-DD.csv` with one row per
  executed visible order, queue position computed exactly, ready to load
  in Python.

#### Day 4 — Markout calculator

- **Primary:** for each executed order, compute `m(exec_time + T) -
  exec_price` for T ∈ {100ms, 1s, 10s} using the LOB's mid (and a
  micro-price variant excluding own size as a sensitivity check). Append
  three markout columns to the per-fill table.
- **Secondary:** also compute markout against trade-time NBBO mid and
  against micro-price `(p_b·s_a + p_a·s_b)/(s_a + s_b)`. Three mid
  definitions, four horizons, validated for self-consistency.
- **Hard stop:** if 10s markouts are unreliable near end-of-day (no
  10s of data left), drop them; 100ms and 1s suffice for the headline.
- **"Done" looks like:** the same per-fill CSV now has columns
  `markout_100ms`, `markout_1s`, `markout_10s` for the standard mid;
  optionally the same for micro-price.

> **End of Day 4: the measurement instrument is complete.** Every
> infrastructure piece needed to produce the headline number exists. The
> remaining sprint days are pure analysis.

#### Day 5 — First-pass analysis (notebook)

- **Primary:** Jupyter notebook that loads the per-fill CSV. Compute
  quintiles of `queue_position_at_submit` (per side, per day). For each
  quintile × horizon, compute mean markout, median markout, and
  bootstrap 95% CI on the mean. Produce a single table and a single
  plot: quintile on x-axis, mean markout (with CI bars) on y-axis,
  one line per horizon.
- **Secondary:** Mann-Whitney U test between top and bottom quintile at
  each horizon; record p-values.
- **Hard stop:** if quintile binning is awkward due to a discrete
  queue-position distribution (lots of orders with queue position 0),
  switch to deciles or to log-spaced bins. Document the choice.
- **"Done" looks like:** the candidate can read off the plot and the
  table the answer to "does queue position predict markout, and by how
  much?" — this is the headline finding for the day, even if rough.

#### Day 6 — Confound stratification + writeup pass

- **Primary:** repeat the Day 5 analysis stratified by (a) order size
  tercile and (b) time-of-day bucket {open: 09:30–10:00, midday:
  10:00–15:00, close: 15:00–16:00}. Report whether the effect persists
  within strata or is largely a confound effect.
- **Secondary:** sensitivity test — repeat with ρ ∈ {0, 0.15, 0.3}
  inflation of queue position to assess hidden-order robustness.
- **Hard stop:** if stratified cells are too small to bootstrap, fall
  back to coarser bins.
- **"Done" looks like:** a one-page Markdown writeup in `docs/findings/`
  with the headline number, the stratified breakdown, and the candidate's
  honest read of whether the primary finding survives confound
  controls.

### Post-sprint weekly sessions (10 h/week)

#### Week 1–2 — Statistical rigor + extension to multiple days

- Extend per-fill table to 5 trading days of AAPL (one trading week);
  pool analysis; verify the effect is stable across days. Add formal
  hypothesis test framework (Section 3) — Mann-Whitney with Bonferroni
  correction for the 3 horizons, bootstrap CIs at 1000 resamples.
- Diagnose any day where the effect is anomalously weak or absent; this
  is content for the writeup.
- Deliverable end of W2: a results table reporting per-day and pooled
  effect sizes with CIs and p-values. **This is the resume-bullet
  number.**

#### Week 3–4 — Cross-sectional extension

- Extend to MSFT, TSLA (different liquidity regimes, different price
  levels). For each symbol, report effect size; cross-symbol comparison
  becomes part of the finding ("the effect is 2.3× larger on TSLA than
  AAPL, consistent with TSLA's higher informed-flow share").
- If cross-symbol comparison reveals a clear story, that becomes a
  secondary finding worth its own paragraph in the writeup.
- Deliverable end of W4: 3-symbol cross-section, plot of effect size
  vs. average symbol spread / volume, regression line if monotonic.

#### Week 5–6 — Deep latency infrastructure (the "second finding")

- Now build the full SPSC ring + thread-pinning + `rdtscp` +
  HdrHistogram pipeline as designed in the original README. The
  motivation is *bit-exact deterministic replay* of the analysis — every
  finding must be reproducible from `./run.sh` to the cent.
- Use the per-stage latency breakdown to identify the actual bottleneck
  in the pipeline; report the bottleneck and the optimization that
  fixes it. This becomes a small, honest secondary finding ("LOB
  hashmap dominated p99; Robin Hood variant dropped end-to-end p99
  from X to Y on the same replay").
- Deliverable end of W6: README has both findings; `./run.sh`
  reproduces both numbers; per-stage latency table.

#### Week 7–8 — Writeup as a short research note + polish

- Write `docs/findings/queue_position_alpha.md` in the style of a
  short research note (3–5 pages):
  - Abstract (one paragraph; the headline finding).
  - Data and methods (one page; symbols, dates, ρ assumptions,
    statistical tests).
  - Results (one page; main table + main plot + stratifications).
  - Limitations (half page; hidden orders, selection bias,
    single-venue).
  - Reproducibility (half page; commit hash, `./run.sh` command).
- Polish README: replace TBD numbers with real ones.
- Record a 3-minute screen demo of `./run.sh` end-to-end.
- Deliverable end of W8: project is complete, fully reproducible,
  resume bullets are real numbers, writeup is a defensible artifact
  the candidate can email to an interviewer.

### Total time budget

| Block | Hours | Outcome |
|---|---:|---|
| Sprint Day 1–6 | ~42 | Headline finding in hand (rough) |
| W1–2 | 20 | Statistical rigor, multi-day |
| W3–4 | 20 | Cross-sectional extension |
| W5–6 | 20 | Latency infrastructure + second finding |
| W7–8 | 20 | Research-note writeup + polish |
| **Total** | **~122 h** | Project complete and defensible |

---

## 3. Analysis methodology

### Unit of observation

A **fill record**, one row per executed visible order observed in the data:

```
(symbol, side, price, size, submit_time, queue_position_at_submit,
 spread_at_submit, depth_at_submit, time_of_day_bucket,
 exec_time, exec_price,
 markout_100ms, markout_1s, markout_10s)
```

`queue_position_at_submit` is shares (not orders) ahead at the same price on
the same side at `submit_time`, summed from the rebuilt LOB. Markouts are
`side · (mid(exec_time + T) − exec_price)` so positive markout = the trade
was good for the maker (sold above future mid or bought below).

### Null hypothesis (primary)

Let $M_T(Q)$ be the population mean of `markout_T` for fills whose
queue-position quintile is $Q$.

$$
H_0: \quad M_T(Q=1) = M_T(Q=2) = \dots = M_T(Q=5) \quad \text{for } T \in \{0.1\text{s}, 1\text{s}, 10\text{s}\}
$$

$$
H_1: \quad M_T \text{ is monotonically increasing in } Q \text{ (i.e., front of queue is more negative)}
$$

The monotone alternative encodes the predicted direction of the effect (front
fills are toxic), not just any difference. Reporting the directional test
makes the finding pre-registered rather than fished.

### Test statistic and why

**Mann–Whitney U** between top quintile (Q=5) and bottom quintile (Q=1) at
each horizon $T$. Justification:

- Markout distributions are heavy-tailed (rare large adverse moves dominate
  the mean variance). A t-test is unreliable under heavy tails; the U test
  is rank-based and distribution-free.
- The substantive question is "are top-quintile markouts stochastically
  larger than bottom-quintile markouts" — exactly what U measures.

**Bootstrap 95% CI** on the mean difference, 1000 resamples, percentile
method. The CI is the headline interval for the resume bullet.

**Trend test:** Jonckheere–Terpstra for the monotone alternative across all
five quintiles. Reported alongside the pairwise U.

### Multiple comparisons

Three horizons. Bonferroni-corrected significance threshold:
$\alpha = 0.05 / 3 = 0.0167$. Report raw p-values and corrected ones; declare
significance only at the corrected threshold. Bonferroni is conservative
relative to the alternatives (Holm, BH) but is the easiest to defend in
interview.

### Avoiding lookahead bias — exact mechanism

The markout *requires* future prices by construction; that is not lookahead
bias, that is the measurement. The biases to avoid:

1. **Queue position computed from future events.** The LOB state used to
   compute `queue_position_at_submit(o)` must use only events with
   timestamp ≤ `o.submit_time`. Enforced by structuring the replay as a
   strict forward pass: the LOB is mutated event-by-event in time order,
   and `queue_position` is read off **before** the order's own `Add Order`
   message is applied. Code-level assertion: `assert(event.timestamp >=
   last_applied_event.timestamp)` on every LOB update.

2. **Stratification covariates computed at submit time, not exec time.**
   `spread_at_submit`, `depth_at_submit`, `time_of_day_bucket(submit_time)`
   — never `_at_exec_time`. Otherwise the covariates leak post-decision
   information.

3. **Quintile thresholds computed per-day, in a *training* set fashion.**
   To be conservative: compute quintile thresholds on the first 80% of the
   day's fills (by submit time), then apply them to the full day. Report
   both the in-sample and out-of-sample versions; the difference is the
   "what would I have found if I were trading this in real time" answer.

### Sample size and power

One trading day of AAPL ITCH ≈ 50,000–200,000 executed visible orders. Five
days ≈ 250k–1M. Per-quintile observations: 50k–200k.

Power calculation for the Mann-Whitney at α = 0.0167 detecting a difference
in mean markout of 0.1× the markout standard deviation, with n = 50,000 per
group, gives statistical power > 0.999. **Sample size is not a binding
constraint.** Any effect large enough to matter economically will be
detectable at near-certainty.

The opposite worry — that the test will flag economically trivial effects
as statistically significant — is real. Mitigation: report **effect size**
(ratio of top to bottom quintile mean markout, plus the dollar value per
fill) alongside p-values. The headline number is the *magnitude*, not the
significance.

### Confounds and controls

| Confound | Why it matters | Control |
|---|---|---|
| **Order size selection** | Large orders may systematically post at the back; if large orders also have different markout profiles (less informed), apparent queue effect = size effect | Stratify by size tercile and report per-stratum effect; report pooled effect only with a "Simpson's-paradox check" |
| **Time of day** | Open / close have different informed-flow density; queue positions distribute differently | Stratify by {open, midday, close} buckets; report per-bucket effect |
| **Symbol regime** | Liquidity / vol regime affects both queue dynamics and markout distribution | Single symbol per analysis run; cross-symbol comparison done as separate table, never pooled |
| **Hidden orders** | Visible queue position is a biased proxy for true queue position | Report effect at ρ ∈ {0, 0.15, 0.3} inflation; if effect survives at ρ = 0.3, robust |
| **Aggressor-side sweep effects** | When a large sweep clears multiple price levels, "front" and "back" fills both happen, but with different post-trade dynamics | Report markout conditional on aggressor size bucket as sensitivity |
| **Selection by sophistication** | Front-of-queue posters are likely faster firms with their own alpha; the markout difference may reflect *their* informational disadvantage being passed to you | Cannot fully control; acknowledge as limitation |
| **Within-day autocorrelation** | Successive fills are not independent; naive standard errors are too tight | Use block bootstrap (block size = 5 minutes) for CIs rather than i.i.d. bootstrap |

### Hostile-reviewer questions and answers

> **"Your visible queue position is biased — how do you know your effect
> isn't just an artifact of variation in hidden-order density?"**

I report the analysis at three values of the hidden-to-visible ratio ρ —
0, 0.15, 0.30 — that bracket the empirical range for AAPL. The effect
size at ρ = 0.30 is X% of the ρ = 0 value, so the qualitative finding is
robust to plausible hidden-order density. The point estimate is sensitive,
which I name in the writeup.

> **"Front-of-queue posters are a selected sample of sophisticated firms.
> What you're measuring is their informational disadvantage, not a property
> of the queue."**

This is a fundamental limitation I cannot eliminate with observational
data alone — disentangling 'queue position' from 'who posts at front' would
require a randomized experiment. I name this in the writeup. I do show
that the effect persists after stratifying by order size (a coarse proxy
for sophistication), but I do not claim the queue-position effect is a
causal property of the queue rather than a correlated feature of posters.

> **"Why these horizons? Why not 50ms or 30s?"**

100ms catches latency-sensitive HFT signal leakage (the literature's
standard "ultra-short" horizon — Hasbrouck, Brogaard). 1s catches informed
flow consuming visible liquidity (the canonical informed-trading horizon
in Hendershott-Riordan). 10s catches slower alpha (institutional
execution, news). Pre-registered before looking at the data so I'm not
horizon-fishing.

> **"Your Mann-Whitney is comparing top quintile to bottom quintile —
> that's a hand-picked contrast. Did you peek at the middle quintiles
> first?"**

The Jonckheere-Terpstra trend test reported alongside uses all five
quintiles simultaneously and tests for monotonicity. I report both. The
pairwise U is the headline contrast because it gives the most
interpretable effect size; the trend test is the omnibus confirmation.

> **"What's the dollar value of this effect per fill, and is it
> economically significant?"**

The top-vs-bottom-quintile difference is approximately Y bps at 1s
horizon, which for a typical AAPL fill of 100 shares at $X = roughly
$Z per fill. Across the day's fills, the implied PnL difference between
a front-only and back-only fill stream is $W. Economically significant
relative to typical MM per-share margins (~0.1–0.5 bps). I would caveat
that this is the gross effect before any cost of policy implementation
(cancel-and-replace latency, forfeited spread on cancelled orders).

### Falsification criteria

The finding is **falsified** if any of the following:

1. The pooled mean markout difference between top and bottom quintile is
   < 1.2× at the 1s horizon (i.e., the effect is so small it doesn't
   justify the framing).
2. The Mann-Whitney U fails to reject at Bonferroni-corrected α = 0.0167
   at the 1s horizon on the pooled sample.
3. The effect reverses sign after stratifying by order size (i.e., within
   size strata, queue position is uninformative — meaning the pooled
   effect was entirely a Simpson's-paradox artifact).
4. The effect disappears at ρ = 0.30 hidden-order inflation (i.e., the
   finding requires implausibly low hidden-order density to hold).

**If the finding is falsified**: do not retrofit a different hypothesis to
the same data — that is the textbook garden of forking paths and is
indefensible in interview. Instead: report the null transparently, and
investigate which condition the data violates. The *investigation* becomes
the finding ("contrary to the published effect on NASDAQ equities, I find
that on AAPL during 2020 the queue-position premium is concentrated in the
first 30 minutes of trading and is statistically indistinguishable from
zero outside that window"). This is a legitimate result. See Section 6
for how to frame it.

---

## 4. Resume bullets

### Version A — finding strong

> **Quantified queue-position adverse-selection alpha in NASDAQ ITCH 5.0 L3
> data (AAPL, N trading days, ~M fills):** top-quintile queue position
> reduces 1-second markout cost by **X.X×** vs. bottom quintile
> (Mann-Whitney p < 1e-6, block-bootstrap 95% CI **[a, b]**), persisting
> across size and time-of-day strata at ρ-hidden-order inflation up to 0.30;
> implied passive-fill premium **Y bps**. Measurement built on a lock-free
> C++20 ITCH replay + intrusive-list LOB pipeline with bit-exact
> deterministic re-runs (`./run.sh AAPL <date>` reproduces every number).

### Version B — finding mixed

> **Measured queue-position adverse-selection effect in NASDAQ ITCH 5.0 L3
> data (AAPL, N days, ~M fills):** pooled top-vs-bottom-quintile 1-second
> markout differs by **X.X×** but stratification reveals the effect is
> concentrated in the first 30 minutes of trading (**Y.Y×** at the open,
> indistinguishable from zero by 10:30), suggesting the queue-position
> premium reflects post-auction information resolution rather than
> continuous adverse selection. Measurement built on a lock-free C++20 ITCH
> replay + intrusive-list LOB pipeline with bit-exact deterministic re-runs.

Both versions:

- Lead with the finding, not the architecture.
- Cite real numbers a reviewer can audit by running the code.
- The second clause earns the systems credibility without leading on it.
- Provoke "how did you measure that?" — exactly the conversation the
  candidate wants.

---

## 5. Interview conversation map

### Quant trader (Jane Street / Optiver)

**Opening:** *"Tell me about a project."*

**Answer:** *"I measured how adverse selection cost varies with queue
position on NASDAQ ITCH L3 data. The headline is that top-quintile queue
positions on AAPL have about X× lower 1-second markout than bottom quintile
across about M fills. I built a C++ pipeline that replays the ITCH feed,
rebuilds the order book event by event, tags every executed visible order
with its queue position at submit time, and computes markouts at three
horizons. The finding is statistically significant and survives
stratification by order size and time of day. The economic interpretation
is that being earlier in the queue gives a passive-fill premium of about Y
basis points per fill."*

**Follow-up 1:** *"How did you compute mid for the markout?"*

**Answer:** *"I report three definitions. The default is micro-price —
`(p_bid · s_ask + p_ask · s_bid) / (s_bid + s_ask)` — which weights toward
the side with more depth and is less contaminated by the bid-ask bounce
than NBBO mid. I also report micro-price excluding my own resting size,
which is the cleanest definition but rarely changes the headline. NBBO
mid is reported as the cheap sanity number. All three give qualitatively
the same finding; the micro-price excluding own size gives the largest
effect because it removes the contamination from the maker's own quote."*

**Follow-up 2:** *"What about hidden orders? Your visible queue position
is biased."*

**Answer:** *"I report the effect at ρ ∈ {0, 0.15, 0.30} where ρ inflates
the visible queue size to estimate the true position including hidden
orders ahead. The 0.15–0.30 range brackets the empirical hidden-to-visible
ratio for AAPL inferred from execution residuals. The headline number is
the ρ = 0.15 result; at ρ = 0.30 the effect drops by about 20% but stays
significant. I name this sensitivity explicitly in the writeup and on the
plot — the reviewer should know what the finding is robust to."*

**Follow-up 3:** *"If you traded this, what would the policy be?"*

**Answer:** *"Size-aware quoting plus conditional cancel-and-replace. The
markouts say small orders should sit at the front as toxicity sensors —
they get filled first, the loss per fill is bounded by their small size,
and they tell me when informed flow is hitting. Large orders should sit
deeper, waiting for the queue to drain past the toxic front. When my queue
position becomes 'too good' — front quartile and the queue ahead has
drained — I should consider cancelling and re-posting at the back, because
the expected markout cost of a front fill exceeds the forfeited spread on
the cancel. The threshold is set by the markout slope I just measured; I
have the number empirically rather than assuming a policy and tuning it."*

**End-positive question:** *"What's the strongest limitation of your
finding?"*

**Best answer:** *"Selection. Front-of-queue posters are not a random
sample of all firms — they're the firms whose internal signal said 'post
here, post now'. What I'm measuring conflates 'queue position causally
matters' with 'the kind of firm that posts at the front is the kind of
firm that gets adversely selected'. Disentangling those would require an
experiment, which I can't run on historical data. I name this as a primary
limitation in the writeup. The honest version of the finding is 'the
observational queue-position adverse-selection correlation is X×' — not
'queue position causes X× higher adverse selection'. A maker policy
designed to exploit this works regardless of which mechanism dominates,
but a theoretical claim about queue dynamics should be more careful."*

This answer demonstrates the candidate (a) understands the difference
between correlation and causation in microstructure data, (b) knows what
they can and cannot claim, (c) has thought about how their finding would
be used. That combination is exactly what a Jane Street trader interview
is selecting for.

### Quant dev (Citadel / IMC)

**Opening:** *"Walk me through the system."*

**Answer:** *"The system is a measurement instrument for a microstructure
finding — adverse-selection cost as a function of queue position. I'll
describe both halves: the pipeline and the analysis it enables. The
pipeline is a three-thread C++20 design: a replay thread reads ITCH 5.0
frames via `io_uring`, parses in place, stamps with `rdtscp`, and pushes
onto an SPSC ring; a LOB thread consumes events, applies the delta to an
intrusive-list price-level structure, and pushes top-of-book updates
downstream; a fill-recording thread consumes those updates and tags
executed orders with their queue position at submit time. Threads are
pinned to isolated cores via `isolcpus` + `nohz_full` with `SCHED_FIFO`.
The hot path does no allocation, no syscalls, no locks. Latency is
measured per-stage with `rdtscp` + HdrHistogram with calibrated overhead
subtraction. The whole pipeline is deterministic given the input file, so
my analysis numbers are bit-exact reproducible."*

**Follow-up 1:** *"Why C++? Couldn't pandas have done the analysis?"*

**Answer:** *"Pandas could compute the markouts once I have the per-fill
table, and I do use it for the statistical layer. But the per-fill table
itself requires a full LOB rebuild over 50 million events with queue
position tracked per order. In Python that's an hour per day of data and
not reproducible at the millisecond level because the GIL-driven
scheduling is nondeterministic. In C++ with a deterministic single-
threaded replay, the same workload is minutes and produces the same
bit-exact output every time. Reproducibility is the real argument:
my resume bullet claims a markout to two significant figures. If the
underlying computation is nondeterministic, that claim isn't defensible."*

**Follow-up 2:** *"What's your latency, and is it the right thing to be
optimizing?"*

**Answer:** *"End-to-end tick-to-decision p50 is around X ns, p99 around Y
ns, p99.99 around Z ns, on an isolated `nohz_full` core. Per-stage
breakdown is in the README. The honest answer to whether it's the right
thing to optimize: not directly for this finding. The analysis works at
any throughput, so latency doesn't affect what I conclude. I built the
low-latency pipeline because it forced the design discipline that gave me
the deterministic replay, and because the per-stage breakdown turned into
a secondary finding — the LOB hashmap dominated p99 due to pointer-chasing
cache misses, which I diagnosed via the per-stage histograms and fixed
with a Robin Hood variant that dropped LOB p99 from A to B. The
optimization is honest but it's not the headline; the headline is the
microstructure finding."*

**Follow-up 3:** *"How do you know your latency numbers are real?"*

**Answer:** *"`rdtscp` not `rdtsc` — implicit serialization, so the
timestamp is after the work I'm measuring. Calibrated overhead floor
subtracted using the minimum of 10M back-to-back `rdtscp;rdtscp`
measurements, not the mean, because TSC reads are architecturally
deterministic and everything above the floor is noise. Validated
`constant_tsc`, `nonstop_tsc`, `invariant_tsc` CPU flags at startup;
process refuses to run without them. Thread pinned to an isolated core
with `nohz_full` so the timer tick isn't in my tail. HdrHistogram so the
tail isn't sampled away. Per-call overhead and the CPU model printed in
the report. Anything that I claim to two significant figures is bounded
by an instruction-latency calculation, not just by what I measured."*

**End-positive question:** *"If we hired you tomorrow and gave you this
codebase to take to production, what's the first thing you'd change?"*

**Best answer:** *"Replace the disk-replay path with a live ITCH multicast
feed handler, then replace `io_uring` with `ef_vi` on a Solarflare NIC.
The kernel-bypass story doesn't make sense for disk; it makes sense
end-to-end on the network. Second: my fill-recording thread is a sim, not
a real order gateway. To go live I'd need an event-sourced order state
machine with proper handling of out-of-order acks from the venue, plus a
kill switch on per-symbol position, P&L drawdown, and venue-heartbeat
loss — each with its own latency budget enforced at compile time. Third:
my analysis pipeline assumes I can rebuild the LOB from scratch each run.
In production I'd need crash-recovery — checkpoint the LOB state every
N seconds so a restart doesn't replay the day from open. None of those
changes are about the *measurement*; they're about turning a measurement
instrument into a trading system, which is a different project."*

This shows: (a) candidate knows what they didn't build and why, (b) knows
how their measurement code differs from production code, (c) has a
concrete extension story rather than hand-waving. The interview ends with
the candidate clearly differentiating "what I built" from "what would be
needed to deploy", which is exactly the maturity signal a Citadel dev
team is looking for.

---

## 6. Honest failure modes

### What if the finding doesn't materialize

There are four plausible failure shapes:

| Failure shape | Meaning | What to do |
|---|---|---|
| **Pooled effect is small (< 1.2×) but stratified effects are sharp** | The unstratified effect is washed out by a confound, but within strata (open vs midday; small vs large orders) the relationship is clear | Lead with the stratified finding ("the queue-position premium is concentrated in the first 30 minutes and disappears thereafter"). This is a *better* result than a clean pooled number — qualitative findings beat quantitative replications. |
| **Effect is statistically significant but economically tiny** | Sample size makes any difference significant, but the bps-per-fill number is too small to justify the framing | Report the magnitude honestly. Reframe as "I quantified the effect; it is statistically robust but economically marginal on AAPL in 2020, suggesting either the market has competed it away since the published literature in 2014, or my methodology underestimates it due to hidden-order opacity." This is a publishable null in microstructure terms. |
| **Effect reverses or vanishes after controls** | The pooled effect was a Simpson's-paradox artifact of order-size or time-of-day confounding | Report the negative result transparently. Frame as "I tested whether the literature's queue-position effect survives modern AAPL data with appropriate confound controls; under my methodology it does not, with effect size [a, b] and significance [c]". A clean null is more credible than a sloppy positive. |
| **Effect is so noisy you cannot conclude anything** | CIs span zero in both directions; no stratification helps | This is the only true failure. Pivot to the secondary finding (latency bottleneck identification + optimization) as the headline, and report the microstructure analysis as a methods writeup demonstrating measurement capability. |

### Resume bullet in the null-result case

> **Quantified queue-position adverse-selection effect in NASDAQ ITCH 5.0 L3
> data (AAPL, N days, ~M fills) under hidden-order sensitivity ρ ∈ [0, 0.3]
> and confound controls for order size and time of day:** pooled effect is
> small (top-vs-bottom-quintile 1s markout ratio **X.X**, 95% CI **[a, b]**)
> and concentrated in the **first 30 minutes of trading**, suggesting the
> queue-position premium documented in the 2014 literature has been
> substantially competed away in modern liquid equities outside the
> post-auction window. Measurement built on a lock-free C++20 ITCH replay
> + intrusive-list LOB pipeline with bit-exact deterministic re-runs.

This bullet works because:

- It quantifies what was tested with the same rigor as a positive finding.
- It situates the result against the published literature (you read the
  papers, you replicated the methodology, you got a different answer for a
  reason — that *is* the contribution).
- It invites interview conversation: "why do you think the effect has
  competed away?" is a great trader question, and "tell me about the
  measurement design" is a great dev question. Neither is closed off by
  the null.

### Talking about a null result in interview

The wrong instinct: apologize, hedge, downplay. The right framing:

*"I designed a falsifiable test and the data falsified it. The finding I
report is not the one I expected, but it's the one the data supports. Here
is what I controlled for, here is what I cannot rule out, and here is what
this implies if it generalizes."*

Senior researchers respect this kind of statement vastly more than a clean
positive that the candidate cannot defend at depth. The fastest way to
fail a quant interview is to claim a result and be unable to dispatch a
methodological challenge to it. A null result you fully understand is a
much stronger position than a positive result you only partly understand.

### Is a null result publishable / defensible / impressive

- **Publishable:** yes, as a short research-note style writeup. Published
  microstructure literature includes plenty of negative-result papers
  ("the X effect disappears after Y", "Z does not predict W out of
  sample"). The candidate's writeup belongs in that tradition.
- **Defensible:** yes, conditional on the methodology being defensible.
  A defensible null is *more* defensible than a positive that depends on
  fragile assumptions — fewer claims, fewer attack surfaces.
- **Impressive:** to the right interviewer, yes. To a recruiter screening
  on bullet-keyword match, less so. The mitigation is the resume bullet
  above — it leads with the *quantification*, not the *direction*, so a
  keyword-scanner sees "queue-position adverse-selection effect /
  statistically significant / hidden-order sensitivity / confound
  controls" and clears it for human review. The human reviewer then sees
  the rigor.

### Fallback project story if the analysis produces nothing

If — after best effort — neither the primary nor the stratified analyses
produce a defensible finding, the project pivots to **measurement-
methodology-as-finding**:

> "I built the measurement instrument required to answer a specific
> microstructure question, validated its reproducibility and accuracy
> against published baselines, and applied it to AAPL ITCH 2020 data.
> The infrastructure (deterministic C++20 ITCH replay, intrusive-list LOB
> with per-order queue-position tracking, three-horizon markout calculator
> against three mid-price definitions, statistical analysis layer with
> block-bootstrap CIs and confound stratification) is the reusable
> contribution. The specific application produced inconclusive results
> on the chosen symbol-window; the methodology is portable to any
> ITCH-format venue."

This is a weaker bullet than either the positive or the well-defended null,
but it is still better than the original "I built a backtesting engine"
bullet that didn't get interviews. The reason: it specifies *what was
measured*, *with what tools*, *on what data*, *with what limitations*.
None of those were in the original bullet, and all of them are what an
interviewer cares about.

The honest expected value: with the recommended methodology and a liquid
symbol, the probability of a defensible positive finding is approximately
70–80%; of a defensible null with a useful qualitative story, 15–25%; of
total methodological failure requiring fallback, < 5%. The risk-adjusted
case for the finding-first approach is overwhelming compared to the
infrastructure-first alternative, which has 0% probability of generating
a memorable resume bullet because the bullet shape itself is the failure
mode.
