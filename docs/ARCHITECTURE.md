# Architecture & System Design — Plain-English Overview

> Companion to `README.md` (the spec) and `docs/PROJECT_PLAN.md` (the finding-
> first plan). This file explains **what the project is for**, **how the
> components fit together**, and **the plan from here to the result** — in
> plain language, for someone learning the codebase.

---

## 1. The goal — what this project is actually for

There are two layers. Never confuse them:

- **The instrument** (the C++ engine): replays real market data and
  reconstructs exactly what the order book looked like at every microsecond of
  a trading day.
- **The finding** (the research result): one measured, defensible sentence
  about market microstructure that the instrument lets you prove.

**The specific finding (Direction A in `PROJECT_PLAN.md`):**

> How much does your position in the queue affect how badly you get picked off?

In plain English: when you place a passive limit order, you join a line (the
queue) at that price. If you're at the **front**, you get filled first — but
sometimes you get filled precisely because a smart trader is about to move the
price against you (**adverse selection**). The question: **does being at the
front vs. back of the queue change how much money you lose to adverse
selection, and by how many basis points?**

That is the whole project. Everything exists to put a number on that sentence.

### Why this is a good project

- **Measurable** — the answer is a number in basis points, with a confidence
  interval. Not "I built a thing," but "I measured X."
- **Dual-audience** — traders care about the microstructure result; engineers
  care that the measurement is impossible without serious infrastructure
  (268M events, L3 book reconstruction). One project, two interview
  conversations.
- **Low result-risk** — the effect is documented in literature (Cont &
  Kukanov 2014, etc.), so you won't spend weeks and find nothing. The
  interesting part is *your specific number* and how it varies.

---

## 2. System design — components and data flow

```
┌─────────────┐   typed      ┌─────────────┐   fills +    ┌─────────────┐   one row    ┌─────────────┐
│  ITCH       │   messages   │  ORDER      │   queue pos  │  FILL       │   per fill   │  ANALYSIS   │
│  PARSER     │─────────────►│  BOOK       │─────────────►│  RECORDER   │─────────────►│  (Python)   │
│  (M1 done)  │  on_add_order│  (M2 now)   │  at submit   │  (M3)       │   CSV        │  (M4/M5)    │
└─────────────┘  on_executed └─────────────┘              └─────────────┘              └─────────────┘
   mmap bytes    on_delete...   reconstructs                tags each                    stats:
   → structs                    the live book               execution with              markout by
                                per order_ref               its queue rank              queue rank
```

Each box knows the box before it only through a **narrow contract** (a struct,
or a CSV schema). You can rebuild one box without touching the others. That
decoupling is the core system-design lesson, and it mirrors how real exchange
feed handlers are built.

### Box 1 — Parser (DONE)
- **Input:** raw bytes (mmap'd file).
- **Output:** typed C++ structs, delivered by calling `on_add_order(...)`,
  `on_order_executed(...)`, etc.
- **Contract:** "I call your handler once per message, in file order, with a
  decoded struct. I don't know or care what you do with it."

### Box 2 — Order Book (M2, current work)
- **Input:** the parser's `on_*` callbacks.
- **Output:** a reconstructed live book + the ability to answer *"what was the
  queue position of this order when it was submitted?"*
- **Contract:** it's a `MessageHandler` subclass. It maintains state across
  millions of messages. After applying message N, it knows the exact state of
  every resting order.

### Box 3 — Fill Recorder (M3)
- **Input:** every `on_order_executed` (a fill), plus the book state from
  box 2.
- **Output:** one CSV row per fill: `(symbol, side, price, size, submit_time,
  queue_position_at_submit, exec_time, exec_price)`.
- **Contract:** this is the **unit of observation** for the science. Each row
  = one data point.

### Box 4 — Analysis (M4/M5, Python)
- **Input:** the CSV.
- **Output:** the finding. Group fills by queue position, measure the markout
  (price drift after the fill), test for significance.

---

## 3. How the parser and book interact (the visitor pattern)

The parser/book seam uses the **visitor pattern** (`MessageHandler` in
`src/itch/parser.hpp`). One event end to end:

1. `parse_buffer` reads a frame, sees type `'A'` (AddOrder).
2. It calls `dispatch` → `decode_add_order` → fills an `AddOrder` struct →
   calls `handler->on_add_order(m)`.
3. *Your* `OrderBook::on_add_order` runs: "insert order #12345, buy, $150.00,
   200 shares, at the back of that price level's queue. Remember how many
   shares were already queued ahead of it."
4. Later, type `'E'` (Execute) arrives for order #12345.
5. Your `OrderBook::on_order_executed` runs: "order #12345 got filled. It was
   submitted at queue position 800 shares deep. Emit a fill record."

The parser is a **dumb, fast pump**. The book is the **stateful brain**. They
meet at exactly one interface: the `on_*` virtual functions. Building M2
requires **zero changes to the parser** — you just subclass `MessageHandler`.

### The five messages the book cares about

| Msg | Meaning | Effect on book |
|---|---|---|
| `A` AddOrder | new resting order | insert at (side, price), at **back** of that price level's queue |
| `D` OrderDelete | order fully gone | remove order entirely |
| `X` OrderCancel | partial cancel | reduce order's shares |
| `E` OrderExecuted | order (partially) filled | reduce shares; **this is a trade** |
| `U` OrderReplace | cancel + re-add | remove old `order_ref`, insert `new_order_ref` (loses queue priority) |

Every order is identified by a unique `order_ref` (uint64) — the primary key.

---

## 4. The pipeline of stages already built (M1)

1. **`parse_file` — bytes onto memory via mmap (not read).** The file's pages
   are mapped directly into the address space; touching a byte page-faults the
   kernel into pulling it from disk. `MADV_SEQUENTIAL` = "I read front-to-back,
   read ahead aggressively, drop pages behind me." That's the 4.2 GB/s.
   *Interview hook:* zero-copy, kernel-managed paging, pure forward scan.

2. **`parse_buffer` — the framing loop.** ITCH on disk is
   `[u16 length][1 byte type][body…]` repeated. The **length prefix is ground
   truth**, not the type — even an unknown message is skipped correctly because
   its length is known. That's why totals reconcile perfectly.

3. **Big-endian readers (`rd_u16/32/48/64`).** Can't just
   `reinterpret_cast` because (a) the wire is big-endian, x86 is little-endian,
   and (b) unaligned casts are undefined behavior. Byte-by-byte reads are
   always safe and *are* the endian swap.

4. **`dispatch` + decoders → the visitor.** Switch on type, fill a struct,
   call the matching `on_*` hook. This is the seam the order book plugs into.

---

## 5. The implementation plan — from here to the finding

| Milestone | What you build | "Done" looks like |
|---|---|---|
| **M1 (done)** | Parser | Counts match NASDAQ totals (verified: 268M msgs) |
| **M2 (now)** | Order book + per-order tracking + queue position | For any order, book returns `queue_position(o)` = shares ahead of it at submit time |
| **M3** | Fill recorder | `fills_aapl_*.csv`, one row per executed order |
| **M4** | Markout analysis (Python) | Headline number: bps of adverse selection by queue rank |
| **M5** | Stratify + significance | Effect holds controlling for size + time of day, p < threshold |

### The single most important design decision in M2

When an `Execute` message arrives, it gives you **only an `order_ref`** — no
price, no side, no queue info. You must instantly find that order *and* know
what its queue position was *at the moment it was added, possibly hours
earlier*.

That one requirement dictates the entire data structure:
- a hashmap `order_ref → location` (find any order instantly),
- price levels holding orders in FIFO order (queue priority),
- and a **running-total trick** recorded at insert time so you don't re-scan
  the queue later.

So M2 isn't "just a hashmap" — it's a hashmap, two sorted price ladders, and
one clever counter, working together.

---

## 6. Non-goals (so M2 stays small)

From `README.md` — state these in interviews; they signal maturity:

- No live trading, no FPGA, no kernel bypass beyond mmap.
- No ML on top of the book.
- One symbol, the historical event stream only.

You are **not** building a matching engine or an exchange. You're building a
*read-only reconstruction* of what already happened, just enough to ask one
question.

---

## Mental model to carry into M2

> "I'm building the **stateful brain** behind the parser's dumb pump. It
> reconstructs the live order book from the event stream, and its one special
> power is: for any order that gets filled, it can tell me where that order
> stood in line when it was placed. Everything is in service of one measured
> sentence about adverse selection."
