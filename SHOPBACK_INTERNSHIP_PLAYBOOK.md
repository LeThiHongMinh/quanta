# ShopBack Internship Maximization Playbook

> A senior engineer's working manual for an introverted SWE intern about to start on the eSIM product line at ShopBack.
> Written as if I'd done the internship myself and was handing this to past-me.
> **Read this once cover-to-cover before Day 1. Then keep it open in a tab during the first 4 weeks.**

---

## How to use this document

- **Pre-internship (now → Day 0):** Sections 1 and 7.
- **Day 1 → end of Week 1:** Sections 2, 4, 5.
- **Daily reference:** Section 6.
- **Weekly reference:** Section 3.
- **When you feel like a fraud (every Friday at 4pm):** Section 7.

---

## Table of Contents

**Part I — Pre-flight + first weeks**
1. [Pre-Internship Technical Prep](#1-pre-internship-technical-prep)
2. [Communication Playbook (with templates)](#2-communication-playbook)
3. [How to Work and Code](#3-how-to-work-and-code)
4. [Knowledge Capture System](#4-knowledge-capture-system)
5. [Relationship Building Strategy](#5-relationship-building-strategy)
6. [Daily and Weekly Rhythm](#6-daily-and-weekly-rhythm)
7. [Mindset and Confidence](#7-mindset-and-confidence)
8. [Appendices: Templates Ready to Paste](#8-appendices-templates-ready-to-paste)

**Part II — Engineering judgment (sections 9–18 + meta)**
9. [Reading a Large Codebase Without Getting Lost](#9-reading-a-large-codebase-without-getting-lost)
10. [Reading PRs Effectively (your specific weakness)](#10-reading-prs-effectively)
11. [Engineering Notes That Compound](#11-engineering-notes-that-compound)
12. [Picking Tickets Strategically](#12-picking-tickets-strategically)
13. [How Senior Engineers Think Before Coding](#13-how-senior-engineers-think-before-coding)
14. [Asking Questions Like a Senior Junior](#14-asking-questions-like-a-senior-junior)
15. [Daily Learning System (Next.js/TS/Postgres edition)](#15-daily-learning-system)
16. [Debugging Production Systems Methodically](#16-debugging-production-systems-methodically)
17. [Becoming a High-Signal Intern](#17-becoming-a-high-signal-intern)
18. [Learning From Senior Engineers Intentionally](#18-learning-from-senior-engineers-intentionally)
19. [Operating Under Ambiguity](#19-operating-under-ambiguity)
20. [Writing PRs Senior Engineers Enjoy Reviewing](#20-writing-prs-senior-engineers-enjoy-reviewing)
21. [Building Engineering Intuition (the long game)](#21-building-engineering-intuition)
22. [Surviving Meetings as an Introvert (deeper)](#22-surviving-meetings-as-an-introvert)
23. [Turning This Internship Into Future Leverage](#23-turning-this-internship-into-future-leverage)
24. [Intern Failure Modes and Anti-Patterns](#24-intern-failure-modes-and-anti-patterns)
25. [META: How Strong Engineers *Think*](#25-meta-how-strong-engineers-think)

---

# 1. Pre-Internship Technical Prep

You have ~1–2 weeks. Don't try to learn everything. The goal is **vocabulary fluency** (you understand 80% of words in a meeting) and **map orientation** (you know which box a discussion lives in). Mastery comes from the job.

## 1.1 eSIM — what you actually need to know

### What an eSIM *is*, in one paragraph
An eSIM is an embedded chip (eUICC — "embedded Universal Integrated Circuit Card") soldered into a device that can hold **multiple subscriber profiles** and switch between them over-the-air. A "physical SIM swap" becomes a remote provisioning event. The standard governing this is **GSMA SGP.21/22 (Consumer)** and **SGP.31/32 (IoT/M2M)**.

### The five acronyms you must own
| Acronym | What it is | Why ShopBack cares |
|---|---|---|
| **eUICC** | The chip in the phone that stores profiles | The "target" of every provisioning flow |
| **SM-DP+** | Subscription Manager — Data Preparation Plus. Generates and securely delivers the eSIM profile. Owned by the **MNO** or the **aggregator**. | The system ShopBack's partner API talks to |
| **SM-DS** | Subscription Manager — Discovery Service. Tells the device where to find its profile. | Used in "push" / discovery flows |
| **LPA** | Local Profile Assistant — software on the device (iOS/Android) that the user interacts with to download/activate a profile. | The "client" side of the QR/activation code |
| **Activation Code / QR** | Format: `LPA:1$<SM-DP+ address>$<MatchingID>` | What ShopBack's API ultimately returns to the user's app |

### The flow (memorize this)
```
1. User buys "Japan 5GB / 7 days" in ShopBack app
2. ShopBack backend → eSIM aggregator API (Airalo / Truphone / 1GLOBAL / partner MNO)
3. Aggregator orders profile from SM-DP+, returns activation code + ICCID + metadata
4. ShopBack stores order + returns activation code (often as QR) to mobile app
5. User scans QR → phone's LPA contacts SM-DP+ → downloads profile to eUICC
6. User enables profile → device attaches to partner network → data session starts
7. Webhook/poll: aggregator notifies ShopBack of "installed" / "enabled" / "usage" events
8. ShopBack credits cashback after fulfillment confirmation
```

You should be able to **redraw this on a whiteboard from memory.** That alone puts you above 80% of new hires on the team.

### Things that go wrong (also memorize — this is half your job)
- User scans QR before SM-DP+ has the profile ready → "profile not found"
- User has eSIM-incompatible device → must catch *before* purchase
- User installs but doesn't enable → no data, looks broken, raises CS tickets
- Profile install succeeds but APN is wrong → no data on certain bands
- Aggregator webhook never arrives → ShopBack thinks the order is stuck
- User deletes profile → quota left on the shelf
- User in a country with carrier-locked devices (Japan, sometimes US) → install fails silently
- Refund cases: profile installed but unused vs. used 1MB vs. fully consumed

### Resources (study in this order)

**Day 1 essentials (2–3 hours total):**
- **GSMA "eSIM Whitepaper for Consumer"** — search "GSMA eSIM whitepaper consumer". Read the architecture section only.
- **Truphone / 1GLOBAL / Airalo developer docs** — pick whichever ShopBack uses (find out on Day 1; ask in the team channel). These are *much* more readable than the GSMA specs.
- **Apple's "Set up an eSIM" support page + Android's "Add an eSIM" page** — understand the *user* experience.

**Week 1 nice-to-haves (4–6 hours):**
- **GSMA SGP.22 v2.x** — the Consumer RSP spec. Skim the diagrams in section 3 and 4. Do not try to read it linearly.
- **Airalo's public API reference** (`partners.airalo.com/docs/api`) — even if you don't use Airalo, the vocabulary maps 1:1 to other aggregators.
- **YouTube: "How does eSIM work?" by Computerphile / Asianometry** — vibe-level intuition.

**Optional (when you have downtime):**
- ETSI TS 103 383 (the underlying eUICC standard) — only if you go deep on a provisioning bug.

### Self-test before Day 1
Can you:
- [ ] Explain the difference between **SM-DP+** and **SM-DS** in one sentence?
- [ ] Draw the flow from "user taps Buy" to "phone shows mobile signal" with the 6 main actors?
- [ ] Name three failure modes and where in the flow each fires?
- [ ] Explain what an **ICCID** is and why it's used as the eSIM's primary key in databases?
- [ ] Explain why a profile can be **installed but not enabled**?

If yes — you're ready.

## 1.2 Payments / cashback systems concepts

eSIM at ShopBack sits on top of a **cashback + commerce engine**. You need to know the vocabulary:

| Concept | One-line definition |
|---|---|
| **GMV** | Gross Merchandise Value — total transacted, before refunds/cancellations |
| **Take rate / commission** | % of GMV the platform earns from the merchant |
| **Cashback rate** | % of GMV given back to the user |
| **Net revenue** | (Commission − Cashback − Cost of fulfillment) per order |
| **Attribution** | Linking a user's purchase back to ShopBack's click (often via affiliate network: Impact / CJ / Awin or direct merchant integration) |
| **Tracking pixel / postback** | HTTP callback from merchant confirming a conversion |
| **Reconciliation** | Matching ShopBack's order records with merchant statements; often T+30 / T+60 |
| **Chargeback** | User disputes the charge; cashback must be clawed back |
| **Wallet ledger** | Double-entry accounting of cashback credits, debits, withdrawals |
| **Idempotency key** | Client-supplied unique ID so retries don't create duplicate orders/payouts |
| **Saga / outbox pattern** | How distributed systems guarantee "order paid → cashback credited" without lost updates |
| **Eventual consistency** | Cashback may appear minutes/hours/days after purchase — by design |
| **KYC / AML** | Know Your Customer / Anti-Money-Laundering — required before payouts |
| **PCI-DSS scope** | If you touch card data, this is a big deal. eSIM probably doesn't, but adjacent systems do |

### Resources

- **Stripe documentation** (read top-down: "Atlas Guide" + "Payments" intro) — the gold standard.
- **"Designing Financial Ledgers" — Modern Treasury blog** — best free intro to double-entry in software.
- **"Patterns of Distributed Systems" by Unmesh Joshi** (free at martinfowler.com/articles) — outbox, saga, leader election, etc.
- **High Scalability blog** — search "[company] architecture" for any company in fintech.
- **Sea / Gojek / Grab / ShopBack engineering blogs** — SEA-specific patterns. Read 5 posts from each before Day 1.

## 1.3 The likely ShopBack stack (you mentioned Go / Kotlin / Kafka / K8s / AWS)

For each, you don't need expertise; you need **enough fluency to read code and ask intelligent questions.**

| Tech | Pre-internship goal | Best free resource |
|---|---|---|
| **Go** | Write a small HTTP server with a Postgres handler, understand goroutines/channels, error wrapping (`errors.Is/As`), context.Context | "Tour of Go" + "Effective Go" + Mat Ryer's YouTube channel |
| **Kotlin** | Read Kotlin (don't write); know `data class`, coroutines, null-safety operators, sealed classes | Kotlinlang.org "Kotlin for Java Developers" Coursera (audit free) |
| **Kafka** | Producers / consumers / consumer groups / partitions / offsets / at-least-once vs exactly-once semantics | Confluent "Apache Kafka 101" free course (1 hr) |
| **Kubernetes** | Pod / Deployment / Service / Ingress / ConfigMap / Secret, `kubectl get/describe/logs/exec`, what a sidecar is | KodeKloud "Kubernetes for the Absolute Beginners" (~3 hrs) |
| **AWS** | EC2, RDS, S3, SQS/SNS, ALB, CloudWatch, IAM (roles vs users), VPC (basic) | AWS "Skill Builder" cloud practitioner essentials (free, 6 hrs) |
| **gRPC / Protobuf** | Likely used between services. Read a `.proto`; understand service stubs. | grpc.io quick-start in Go |
| **Postgres** | EXPLAIN ANALYZE, indexes, JSONB, transactions, isolation levels | use-the-index-luke.com |
| **Redis** | TTLs, pub/sub, sorted sets, Lua scripts | Redis University free courses |
| **OpenTelemetry / Datadog** | Spans, traces, metrics, logs correlation | OpenTelemetry docs "Concepts" page |

### Minimum Go warm-up exercise (do this!)
Build a 100-line Go service that:
- Exposes `POST /orders` (stores in Postgres)
- Publishes to a Kafka topic on success
- Has a `GET /orders/:id` endpoint
- Has structured logs (`slog`), context propagation, and one unit test

If you can do this in a weekend, you'll be productive in Week 1 instead of Week 3.

---

# 2. Communication Playbook

## 2.0 The meta-rule
> **Senior engineers are not judging you. They are *too busy* to judge you.** They want one thing: to know that giving you a task will not generate more work for them. Every communication should signal that.

The single biggest mistake introverted interns make: **silence is read as "I'm stuck and afraid to say so"**, not as "I'm thinking." Be vocally low-confidence rather than silently high-confidence. *"I think it's X but I'm only 60% sure — does that match your read?"* is **a senior-engineer move**, not a junior one.

---

## 2.1 First 1:1 with your tech lead (TL)

**Vibe:** Curious, prepared, deferential but not subservient. Treat them like a slightly older sibling who's been on the team longer.

**Before the meeting:**
- Read every PR they've authored in the last 30 days (5 minutes of skimming GitHub).
- Look up their LinkedIn — note past companies, conference talks if any.
- Write down 3 questions.

**Opening message (sent the night before, in DM):**
> Hey [name], looking forward to our first 1:1 tomorrow. I've put a quick agenda below — happy to drop anything if you'd rather steer:
> 1. Quick intro / how you like to work together
> 2. The eSIM area: what's the biggest thing on fire right now and where I can be most useful
> 3. How I should ramp in the first 2 weeks
>
> Anything you'd like me to prep beforehand?

**In the meeting — lead with this opener:**
> "Thanks for making time. Before I take notes — what's the ideal way for you to communicate with me? Slack, DM, async vs sync, how often you want updates?"

That one question saves you 6 weeks of guessing.

**Questions to ask (pick 3, not all):**
- "What does success look like for me in 12 weeks, in your eyes?"
- "Who on the team is the best person to learn the eSIM domain from, and who handles the trickiest production stuff?"
- "What's the biggest open architectural question you'd like solved if you had infinite intern time?"
- "Is there a 'no one wants to touch this' area I could start owning?"
- "How do you prefer code reviews — small PRs often, or larger PRs with more context?"
- "What's a mistake past interns made on your team that I should avoid?"  **← gold question**

**Closing line:**
> "This was super helpful. I'll write up notes and send them in our chat so we have a paper trail. Same time next week?"

**Then *actually* send notes within 2 hours.** Bullet form. Tag any action items as `[TODO me]` / `[TODO you, if okay]`.

---

## 2.2 First 1:1 with your Engineering Manager (EM)

**Vibe:** Slightly more formal than the TL. The EM is your career advocate, not your technical mentor. They want to know **you're growing and not at risk of failing**.

**Opening message (DM, night before):**
> Hi [name], looking forward to our 1:1 tomorrow. Quick agenda I had in mind:
> 1. Your expectations for me as an intern
> 2. How performance is evaluated here / how feedback flows
> 3. Anything I should know about the team's current priorities
> 4. (Open time for whatever you'd like to cover)

**Questions to ask (pick 2–3):**
- "What does a *great* intern at ShopBack look like to you? And what's the difference between a great one and a good one?"
- "How does the return-offer decision get made, and what's the timeline?"
- "Who else on the team or org should I make sure I get to know?"
- "How do you want me to flag if I'm blocked or struggling?"
- "Is there a non-eSIM area you'd want me exposed to during the internship?"

**Critical move (week 9 or 10):**
> "I want to make sure I'm tracking well for a return offer. If I had to do *one thing* in the remaining weeks for you to feel confident giving me a strong recommendation, what would it be?"

That single sentence has won more return offers than any LeetCode grind.

---

## 2.3 Daily standups

**Vibe:** Tight, factual, no rambling. Stand-up is **not** the place to debug — it's the place to **surface**.

**The format (memorize this, use it daily):**
> **Yesterday:** I finished [thing X] — PR is up for review.
> **Today:** I'm working on [thing Y]. I expect to have a draft by EOD.
> **Blockers:** [one specific blocker, or "none"].

**Examples:**

✅ Good:
> "Yesterday I finished the activation-code-format validation, PR #4123 is up — Hari is reviewing. Today I'm starting on the Airalo webhook handler — I'll have a stub with one passing test by EOD. No blockers, but I'd love to grab 10 minutes with whoever owns the order-state machine."

❌ Bad:
> "Yesterday I, um, was looking at the eSIM thing, I think I'm making progress, it's a bit complicated. Today I'll continue. I don't think I have any blockers."

**Rules:**
- **≤ 45 seconds.** Time it on your phone for the first week.
- **One blocker max.** If you have three, the standup is not the place — DM your TL after.
- **Always say one specific thing you "finished" yesterday.** Even tiny. Builds a "this person ships" reputation.
- **If you didn't ship yesterday**, say what you *learned* — "Yesterday I traced the activation flow through three services, here's a question that came up: …"

---

## 2.4 Sprint planning / backlog grooming

**Vibe:** Listen first, contribute when you have something specific to add. **Never** stay silent for the whole meeting.

**The minimum bar:** ask exactly one clarifying question per session about a ticket that *isn't even yours*. This signals engagement.

**Templates:**
- "Can someone walk me through what 'profile lifecycle' means in this ticket? I want to make sure I understand for context."
- "Sorry naive question — is the webhook in [ticket X] using the same retry policy we discussed last week, or a new one?"
- "Is this ticket blocked by [other ticket]? Looks related from outside."

**When asked "any thoughts?"** and you have none:
> "Nothing to add yet — still ramping on this area. I'll listen and follow up async if something comes to mind."

That is **a complete, professional, senior answer.** It is *not* a failure to contribute.

---

## 2.5 Ad-hoc Slack/chat to senior engineers

### The cardinal rule: ask a *question*, not for *time*.

❌ Bad: "Hey, do you have time for a quick call?" → makes them context-switch and *also* prepare.
✅ Good: "Hey, quick Q: when the SM-DP+ returns `profileNotReleased` on activation, is the right call to retry with backoff, or surface to the user immediately? I see we do retry in `orders-svc` but not in `esim-svc` and want to make sure I follow the right pattern."

### The "I tried first" structure (use *every time*):
> "Hey [name], working on [ticket]. I'm seeing [specific behaviour]. My hypothesis is [X] because [reason]. I've tried [Y, Z]. Before I go deeper, does this match a pattern you've seen?"

This signals: I respect your time / I'm not lazy / I've narrowed it down / I just need a steer.

### Use threads, not channel-floods
- Always reply *in a thread*, never in-channel.
- One question per thread.
- Resolve threads with `:white_check_mark:` reactji and a "Thanks — solved by X" comment so it's searchable.

### Timing
- Avoid messaging seniors before 10am (they're settling in) or after 5pm (you'll feel guilty when they reply at 9pm).
- For non-urgent questions, **batch them** and DM all at once: "Hey, two quick Qs when you're free — no rush."

---

## 2.6 Reaching out to PMs / product people you don't directly work with

**Why bother:** PMs see the product map. They'll mention features 6 months out and you'll know where the puck is going. Also: PMs talk to managers across the org — they're force-multipliers for your reputation.

**Cold DM template (week 2–3):**
> Hi [name], I'm [you], the new SWE intern on eSIM. I've been ramping up on the product and I'd love a 20-min chat to learn how you think about [eSIM / cashback / etc] from the product side — would help me write better code. Totally fine if no — and happy to grab coffee or just Zoom, whichever you prefer.

**In the meeting — ask these:**
- "What does the eSIM product look like in 6 months?"
- "What metric matters most to you for eSIM right now?"
- "What's the biggest user pain you wish engineering would solve?"
- "Who else on the product side should I talk to?"

**Always follow up with a thank-you DM the same day.** One sentence is enough.

---

## 2.7 Code review feedback

### Receiving feedback

**Default reaction:** treat every comment as a gift. The reviewer spent their time so you'd learn.

**Always reply within 24 hours.** Even if it's "Good point — pushing a fix today."

**Reply templates:**
- For "I'll fix it" → "Good catch, fixed in [commit hash]. Thanks!" + the resolve button.
- For "I disagree but…" → "Mm, I'd considered this — my reasoning was [X]. If you still prefer [Y], I'll go with that since you have more context. Want to chat for 5 min?" Never escalate disagreement in text.
- For "I don't understand" → "Sorry, can you say more about [specific part]? Want to make sure I get the right fix not just any fix."

**Forbidden replies:**
- "Done." (with no explanation)
- "ok" (without context)
- 🤷 emoji
- Silently force-pushing changes without comment

### Giving feedback upward

You **will** review senior engineers' PRs. Don't avoid it — it's how you learn the codebase fastest.

**Tone calibration:**
- **Tier 1 (style/preference):** start with "nit:" — signals "ignore freely."
- **Tier 2 (real bug or concern):** "I might be missing context, but should this also handle the case where the SM-DP+ returns 202? My read of the spec says we'd skip the install event."
- **Tier 3 (security / data loss / outage risk):** Speak up clearly. "I think this is a problem — without idempotency, a retry will double-credit the user. Worth a 5-min sync?"

**Never** write a review with only nits and no questions. Always ask one real question, even if it's a learning question:
> "Genuine question for my own learning: why are we using a sync HTTP call here instead of publishing an event to Kafka like in `orders-svc`? Trying to build my mental model."

That's the *correct* way to use code review as a learning vehicle.

---

## 2.8 The "introverted in meetings" problem — concrete tactics

### Tactic 1: Pre-load one contribution

Before any meeting, write down **one** thing you will say. Could be a question, a clarification, or "I shipped X." Saying *anything* in the first 15 minutes anchors you as a participant. After that, the bar drops to zero.

### Tactic 2: The "I'll take this offline" pivot

When you're put on the spot and your brain blanks:
> "Good question — let me think about it properly and follow up in the channel by end of day."

This is **what senior engineers do.** It is not a cop-out. It is a *signal of seniority*. Use it freely.

### Tactic 3: The "+1 with substance"

If someone says something you agree with:
> "+1 to [name]'s point. Also worth flagging: [one small concrete thing]."

Now you've spoken without having to originate the idea.

### Tactic 4: Async is your home turf

Introverts dominate in written async communication. Lean into it.
- Write better PR descriptions than anyone else on the team.
- Write better Slack updates.
- Write better design docs.
- Use the *quality of your writing* as your primary signaling channel.

In 12 weeks people will say: "Min thinks really clearly." That sentence is worth more than any meeting performance.

### Tactic 5: Reframe — you are not "shy," you are "thoughtful"

Stop using the word "shy" to describe yourself, internally or externally. If asked, say:
> "I tend to listen first and contribute when I have something specific to add."

This is the *exact same behaviour* with a different label, and the label changes how others — and you — interpret it.

### Tactic 6: The 1-on-1 advantage

Introverts are great at 1:1s. **Schedule more of them.** Group meetings drain you; 1:1s charge you. Bias toward weekly coffee chats with one person at a time. You'll build deeper relationships than the extroverts who network at big lunches.

---

# 3. How to Work and Code

## 3.1 The ticket-to-PR pipeline

A clean process you can apply to every ticket.

### Phase 0: Read (15–60 min, depending on complexity)
1. Read the ticket twice.
2. Open every link in the ticket.
3. Search the codebase for **one keyword from the ticket** (e.g. the affected service name) and skim 3 recent PRs in that area.
4. Search Slack for the same keyword — find the original discussion if any.
5. Write a 3-line summary in the ticket comments: *"My understanding: we need to do X because Y. Edge case I'm worried about: Z. Will start tomorrow unless I'm misreading."*

That comment is **insurance.** If you misread the ticket, your TL will correct you *before* you waste two days.

### Phase 1: Plan (30 min)
1. List the files you'll touch.
2. List the new tests you'll add.
3. List the rollout / rollback plan (feature flag? config change?).
4. Estimate: small (< 1 day), medium (1–3 days), large (> 3 days).
5. If large: **break it into smaller tickets** and propose the split in standup tomorrow.

### Phase 2: Build (the bulk)
- **Branch naming:** `feat/eSIM-1234-activation-validation` — include ticket ID.
- **Commit often, small.** Easier to review, easier to revert.
- **Write the test first** for any non-trivial logic. Even a stub failing test you fill in later.
- **Run linters and tests locally before every push.** Always.

### Phase 3: PR (high leverage — invest here)
A good PR description has 6 sections. Make a snippet for this.

```markdown
## What
One sentence.

## Why
Link to ticket. One sentence on user/business impact.

## How
Bulleted summary of the approach. Mention any non-obvious decisions.

## Test plan
- [ ] Unit tests added: …
- [ ] Manual test: curl … with response …
- [ ] Tested edge case: …

## Rollout
- Behind feature flag: `esim_new_validation`
- Default OFF. Will enable for 1% after 24h of metrics.

## Rollback
- Revert flag to OFF. No DB migrations.
```

PRs with this template get reviewed 3× faster because reviewers love them.

### Phase 4: Review iteration
- Address comments within 24h.
- Don't bundle "fix nit" + "refactor entire file" in the same PR. Push separately.
- When all comments are resolved, ping the reviewer politely: *"Updated — ready for another look when you have a moment."*

### Phase 5: Merge & monitor
- **Watch the metrics dashboard for 30 minutes after deploy.** Not joking. Bookmark the dashboard.
- Post in the team channel: *"Merged #4123 (activation validation). Metrics look clean: error rate flat, p95 unchanged. Flag enabled for 1%."*
- Move the ticket to Done with one line on what shipped.

### Phase 6: Document
- Update any wiki / README that the change makes outdated.
- If you fixed something tricky, write a *one-paragraph* "what I learned" entry in your journal.

---

## 3.2 Using Claude Code (and AI assistants) effectively

You'll be tempted to use AI to write everything. The interns who *thrive* use AI as **a smarter rubber duck**, not as a code generator.

### What AI is great at
- Explaining unfamiliar code in the codebase ("walk me through this function").
- Generating test scaffolding.
- Writing boilerplate (DTOs, mappers, mocks).
- Drafting PR descriptions, Slack messages, design doc skeletons.
- Brainstorming edge cases ("what could go wrong in this flow?").
- Translating Go ↔ Kotlin idioms.
- Writing one-off scripts (data fix, log parser).

### What AI is dangerous at (verify everything)
- **Anything that touches money or state.** Cashback amounts, payouts, refunds, ledger entries — read line by line.
- **Anything async / concurrent.** AI confidently writes race conditions.
- **Anything depending on internal company conventions** (auth middleware, logging style, error types). It will invent plausible-looking nonsense.
- **Library/API specifics** for fast-moving libs (Kafka clients, OpenTelemetry SDKs). It'll hallucinate methods.
- **Security-sensitive code** (token handling, signing, encryption).

### Prompting principles
1. **Give context, not just the question.** Paste the relevant file, the ticket, the error, the constraints. The first message should be 90% context, 10% question.
2. **Ask it to think before it writes.** "Don't write code yet — first explain how you'd approach this and what you'd verify."
3. **Ask for the failure modes.** "What's the weakest part of this code? Where would you expect a bug?"
4. **Require it to cite.** "Tell me which function in the codebase you used as a reference for this pattern."
5. **Iterate small.** Don't ask for 500 lines. Ask for 50, review, then more.
6. **Always read every line of generated code.** If you ship a line you don't understand, you'll be unable to defend it in review — and unable to debug it at 2am.

### A useful Claude Code workflow
1. Have Claude **explain** the existing area first (read-only).
2. Have Claude **plan** the change (markdown, no code).
3. Have Claude **draft** the change.
4. *You* read every line. Rewrite anything that smells off.
5. *You* run the tests.
6. Have Claude **review your final diff** as if it were a senior engineer.

### Red flags in AI output
- "This should work" / "This is correct" — when not run.
- Uses a library function with a name you can't find in the docs.
- Skips error handling.
- Comments like `// implementation here`.
- Suspiciously perfect code for a problem you just said is hard.

If you spot any: **slow down, verify, run the code in a small repro before trusting it.**

---

## 3.3 Asking for help without seeming incompetent

There's a sweet spot. Ask too early → "lazy, didn't try." Ask too late → "stuck for 2 days, why didn't you say?"

**The 30-min / 90-min / EOD rule:**
- **0–30 min stuck:** keep trying alone, take notes on what you've tried.
- **30–90 min stuck:** post in the team channel (not DM) with the "I tried first" template (§2.5). Public asks get faster answers *and* help the next person who searches Slack.
- **By end of day:** if still stuck, DM your TL directly with a 1-paragraph status: *"Stuck on X since 2pm. Tried A, B, C. Current hypothesis: D. Plan: try E tomorrow morning, will ping again at 11am if not unblocked. Not urgent, just flagging."*

**Phrases that lower the social cost of asking:**
- "Naive question, but…"
- "I might be missing context — …"
- "Just so I don't waste time going down the wrong path…"
- "I'd love a 5-min sanity check on my approach before I go deeper."
- "Where would you start with this?"

These phrases sound deferential but actually signal **senior judgment** — you know that 5 min of someone else's time saves 4 hours of yours.

---

## 3.4 Over-thinking vs under-thinking

**Symptoms of over-thinking:**
- You've designed 3 possible approaches but written 0 lines of code.
- You're worrying about hypothetical scale (1M QPS when current load is 100).
- You haven't pushed a commit in 2 days.
- You're trying to be "elegant" before you're "correct."

**Cure:** ship the dumbest thing that could work behind a feature flag. Iterate. *"Make it work, make it right, make it fast"* — in that order. Always.

**Symptoms of under-thinking:**
- You've changed code in 3 services without understanding the data flow between them.
- You haven't asked yourself "what happens if this call fails?"
- You haven't checked if there's an existing utility for what you're writing.
- You haven't asked "is this idempotent?"

**Cure:** before writing more code, write a 10-line markdown plan and post it in the ticket. Force yourself to articulate the *failure modes*.

**Diagnostic question to ask yourself:**
> "If a senior engineer asked me to defend every decision in this PR, could I?"

If yes → ship it.
If no → identify which decision you can't defend, and *that's* what to think about next.

---

# 4. Knowledge Capture System

Your job for 12 weeks is to **absorb a system that took 100 engineers 5 years to build.** Without a capture system you'll retain ~10%. With one, ~50%. That's the whole game.

## 4.1 Tooling
Use whatever you'll actually open daily. Recommendation: **Obsidian** (local markdown, links between notes, free). Alternative: a private GitHub repo with one folder per category, edited in VS Code. Either way: **plain markdown, version-controlled, yours forever**.

## 4.2 Folder structure

```
shopback-notes/
├── journal/
│   └── 2026-06-02.md
├── people/
│   ├── tech-lead-hari.md
│   └── em-priya.md
├── systems/
│   ├── esim-svc.md
│   ├── orders-svc.md
│   └── kafka-topics.md
├── concepts/
│   ├── esim-rsp-flow.md
│   ├── outbox-pattern.md
│   └── cashback-attribution.md
├── decisions/
│   └── 2026-06-12-retry-policy.md
├── questions/
│   └── open-questions.md
├── wins/
│   └── wins.md
└── glossary.md
```

## 4.3 Daily journal template

```markdown
# 2026-06-02 (Mon)

## What I shipped / did
- Reviewed PR #4198 (orders-svc).
- Read through esim-svc activation flow end-to-end.
- Sent first DM to PM Sarah.

## What I learned
- ICCID is the eSIM primary key; we also store the matchingID separately because some aggregators rotate it.
- We use an outbox table in Postgres + a Debezium connector to publish to Kafka — that's how we get exactly-once delivery semantics.
- `context.Context` cancellation propagates through our gRPC stubs but NOT through Kafka producers (had to manually pass a deadline).

## Decisions made
- Will follow team convention: small PRs, ≤ 300 lines.

## People notes
- Hari (TL): prefers Slack DMs over email; doesn't check Slack after 6pm; super responsive 9–11am.
- Sarah (PM): mentioned eSIM partner expansion in H2.

## Open questions (move to questions/open-questions.md tomorrow)
- Why do we have two activation-code formats in the DB?
- Where is the dead-letter queue for failed webhooks?

## Wins
- First standup contribution went well — said the prepared sentence, no awkwardness.

## Tomorrow
- Finish ticket #4220 (validation regex).
- Coffee chat with Diana from data team at 3pm.
```

**Time cost:** 7 minutes at end of day. Pays back at every 1:1, every performance discussion, every behavioral interview for the next 5 years.

## 4.4 System discovery notes

When you read a service, write a `systems/<name>.md` with:

```markdown
# esim-svc

## Purpose
One sentence.

## Owners
- Code: @hari, @diana
- On-call: payments-pod

## Tech
- Go 1.22, gin, sqlc, kgo

## Inbound
- HTTP from BFF: /api/v1/esim/{order, status, activate}
- Kafka consumer: order-events (consumer group: esim-svc-prod)

## Outbound
- HTTP → Aggregator A (Airalo)
- HTTP → Aggregator B (1GLOBAL)
- Kafka producer: esim-events

## DB
- Postgres `esim` schema
- Key tables: esim_orders, esim_profiles, esim_events

## Key files I should know
- internal/order/service.go
- internal/aggregator/airalo/client.go
- internal/webhook/handler.go

## Gotchas I discovered
- Aggregator A returns 202 on success (not 200) — easy to misread
- Webhook signatures are HMAC SHA256 with a per-partner secret

## Open questions
- Why is the retry policy different for activation vs install events?
```

Build one of these per service you touch. By Week 6 you'll have 8–12, and you will know the system better than half the team.

## 4.5 Decision log (ADR-lite)

When *you* make a non-trivial decision, write a one-pager:

```markdown
# 2026-06-12 — Retry policy for SM-DP+ 5xx errors

## Context
We see 0.4% rate of 5xx from Aggregator A's SM-DP+ proxy. Currently no retry.

## Options considered
1. Tight retry (3x, 100ms) — risk: thundering herd
2. Exponential backoff (3x, 1s/2s/4s) — current pattern in orders-svc
3. Async retry via Kafka DLQ — heaviest, but durable

## Decision
Option 2.

## Why
Matches existing pattern, idempotent because we use the order's UUID as the SM-DP+ matchingID.

## Trade-offs accepted
Up to 7s added latency on transient failures. Acceptable: activation is async from user POV.

## Reviewers
@hari approved 2026-06-12
```

You will thank yourself in 6 months when someone asks "why did we do it this way?"

## 4.6 Personal knowledge graph

By month 2, link your notes:
- `journal/2026-06-15.md` mentions `[[esim-svc]]` and `[[decisions/2026-06-12-retry-policy]]`
- `systems/esim-svc.md` links to `[[concepts/esim-rsp-flow]]`
- `people/tech-lead-hari.md` lists every chat with `[[journal/2026-06-02]]`

In Obsidian this generates a visual graph. Past-you helped present-you helped future-you.

## 4.7 Weekly review (Friday, 30 min)

Every Friday at 4pm, do this without exception:
1. Re-read this week's journal entries (10 min).
2. Update `wins.md` — write 1–3 concrete things, with numbers if possible.
3. Move questions from "open" to "answered" with the answer. Pick 1 still-open question to ask in next 1:1.
4. Update `glossary.md` with any new acronym/term.
5. Write a **3-bullet "what I learned this week"** in your journal — this becomes the source for your final intern presentation.

Treat this 30 min as non-negotiable, even if a deploy is on fire. Especially then.

---

# 5. Relationship Building Strategy

## 5.1 The map — who matters and why

Build relationships in this rough priority order:

| Person | Why they matter | First-meet by week |
|---|---|---|
| **Your TL** | Daily blocker-removal + technical mentor | Week 1 |
| **Your EM** | Return-offer decision + career advocate | Week 1 |
| **Other engineers on your pod (2–4 people)** | Your closest collaborators; the people who'll review your PRs | Week 1–2 |
| **The on-call engineer for eSIM** | Has all the prod knowledge in their head | Week 2 |
| **The PM for eSIM** | Strategic context + cross-org influence | Week 2 |
| **The QA / SDET for eSIM** | Knows every edge case you'll ever hit | Week 2–3 |
| **A data engineer / DS who works on cashback or eSIM funnels** | Numbers people — your bullets need their dashboards | Week 3 |
| **A DevOps / SRE who deploys your services** | The person who'll save you in an outage | Week 3 |
| **A senior IC on a *different* team** | Outside perspective, future internal reference | Week 4 |
| **One other intern (different team)** | Peer support + cross-team gossip | Week 1 |
| **Skip-level (EM's boss)** | Long-range advocacy | Week 6–8 (ask EM first) |
| **An alum from your university** | Loyalty + insider context | Week 2 |

## 5.2 Identifying the "hidden influential"

In every team there are 1–2 ICs who aren't managers but **everyone defers to them.** Find them by:
- In standup, watch who others *ask* questions to — not who *runs* the standup.
- In PRs, look for the reviewer whose nits get fixed without argument.
- In Slack, look for the person whose `:eyes:` reactji makes others pause and reread their own message.
- Ask your TL bluntly: "Outside yourself, who on the team should I learn the most from?"

Make sure that person knows your name by Week 4.

## 5.3 How to add value to senior people

You probably feel you have nothing to offer them. **Wrong.** Concrete ways:

- **Free up their time.** Pick up the small annoying tasks they keep deprioritizing — outdated docs, flaky tests, deprecated alerts, README updates.
- **Bring them findings.** "I was reading the activation flow and noticed [X looks weird]. Possibly nothing — wanted to flag." Treat yourself as a junior analyst presenting to a partner.
- **Connect them to information.** "Saw this paper on outbox patterns at scale — reminded me of our discussion last week. [link]" — but only when relevant.
- **Be reliably *correct* about small things.** If you say a PR is ready, it's ready. If you say something is shipped, verify before you say it. Reliability beats brilliance for relationship-building.
- **Remember details.** "How did your daughter's recital go?" or "How did the migration land?" — write these in `people/<name>.md` and reference before each 1:1.

## 5.4 The post-conversation follow-up

After every meaningful chat:
1. Same-day DM: "Thanks for the chat — particularly helpful was [specific thing]. Following up on [action item]."
2. Update `people/<name>.md` with what you discussed.
3. Schedule next interaction. Casual: "Coffee in 3 weeks?" Formal: actually put it on the calendar.

The follow-up is what separates "had a nice chat" from "built a relationship."

## 5.5 The end-of-internship reciprocity moment

In the final 2 weeks:
1. Send each key person a personalized thank-you with **a specific thing they taught you**.
2. Ask for a **LinkedIn recommendation** from your TL and one senior IC. They're 10x more likely to write one if you ask before you leave than 3 months later.
3. Offer to help: "Happy to keep helping on [X area] in a smaller way after I leave if useful."

---

# 6. Daily and Weekly Rhythm

## 6.1 The daily structure

| Time | Block | What |
|---|---|---|
| 08:30–09:00 | **Pre-standup prep** | Open ticket board. Review yesterday's work. Write the 3 standup sentences. Skim PRs assigned to you. |
| 09:00–09:15 | Standup | Speak your sentences. Note anyone you need to ping after. |
| 09:15–12:00 | **Deep work block 1** | Single most important task. Slack off. Phone in drawer. |
| 12:00–13:00 | Lunch | Do not eat alone every day. Sit with one team-mate at least 3× per week. |
| 13:00–14:30 | **Communication / shallow work** | Reply to PRs. Answer Slack. Read tickets. Quick syncs. |
| 14:30–17:00 | **Deep work block 2** | Continue main task or start second. |
| 17:00–17:30 | **Wind-down ritual** | Update tickets. Write journal entry. Plan tomorrow's first hour. Push WIP. |
| 17:30+ | Off | Genuinely off. Don't check Slack. Recovery is part of the job. |

## 6.2 Weekly cadence

| Day | Focus |
|---|---|
| **Monday** | Heavy planning. Review week's tickets. Re-read EM's priorities. Set 3 goals for the week (write them in journal). |
| **Tuesday** | Heaviest deep-work day. Try to ship one PR. |
| **Wednesday** | Coffee chat / 1:1 day. People-heavy. |
| **Thursday** | Heads-down. Push to finish week's tickets. |
| **Friday** | Demo / review / weekly note to manager (Appendix). Friday 4pm weekly review. |

## 6.3 Daily learning diet (15–30 min, non-negotiable)

Choose **one** per day:
- 1 chapter of *Designing Data-Intensive Applications* (Kleppmann) — the most resume-relevant book for your career.
- 1 article from one of the engineering blogs (rotate): Stripe, Shopify, Uber, Netflix, Slack, Cloudflare, Sea / Grab / Gojek / GoTo, Razorpay, Monzo, Wise.
- 1 conference talk on 2× speed (GopherCon, KubeCon, QCon, InfoQ).
- 1 chapter of *Designing Distributed Systems* (Brendan Burns) — free PDF, K8s patterns.
- 1 podcast episode while commuting: *The Pragmatic Engineer*, *Software Engineering Daily*, *Changelog*.
- 1 ShopBack engineering blog post — read **all of them** within the first month.

## 6.4 Compounding reading list — first 12 weeks

| Week | Topic | Source |
|---|---|---|
| 1 | eSIM RSP architecture | GSMA whitepaper + your chosen aggregator's docs |
| 2 | Go production patterns | *100 Go Mistakes and How to Avoid Them* (Teiva Harsanyi) |
| 3 | Distributed systems intro | DDIA chapters 1–4 |
| 4 | Kafka in depth | Confluent fundamentals + DDIA chapter 11 |
| 5 | Payment systems | Stripe docs + Modern Treasury "Building Ledgers" |
| 6 | Observability | Charity Majors' "Observability Engineering" — first 4 chapters |
| 7 | Postgres performance | use-the-index-luke.com (whole site) |
| 8 | gRPC / Protobuf | grpc.io + Google's API design guide |
| 9 | Concurrency in Go | *Concurrency in Go* (Katherine Cox-Buday) |
| 10 | Production incident management | Google SRE Book chapters on incident response |
| 11 | System design interviews | *System Design Interview* (Alex Xu) vol 1+2 — *for your next job* |
| 12 | Reflection — re-read your own notes | Yes, your own journal |

## 6.5 Energy management (introvert edition)

Meetings are batteries-draining. Protect your energy:
- **Block "no-meeting" times** on your calendar from Day 1. Two 90-min blocks per day, ideally morning.
- **Take a real lunch break** outside the building if you can. 30 min walking solo is recovery.
- **After heavy meeting days, schedule one async-only day** to catch up.
- **Decline meetings where you'll add nothing.** Reply: *"I won't add much here — happy to read notes after. Pull me in if needed."* Senior IC move.

---

# 7. Mindset and Confidence

## 7.1 Reframing shyness

Shyness is **not** a problem to fix. It is a *trait* that, properly channeled, makes you better at engineering than the average extrovert.

Replace these internal scripts:

| Old script | New script |
|---|---|
| "I'm too quiet in meetings." | "I listen first; my words land harder when I do speak." |
| "Everyone knows more than me." | "Of course they do — they've been here for years. I'm here to absorb, not compete." |
| "I sound stupid when I ask." | "Asking saves the team time. The 'stupid question' is the one nobody asked and we hit it in prod." |
| "I have nothing interesting to say." | "I have a fresh-eyes perspective. The team has been numb to obvious problems for a year." |
| "If I speak up I'll embarrass myself." | "If I never speak up, I'm invisible — which is worse than being wrong." |

## 7.2 When you feel lost / stupid / behind

You will feel this. Probably weekly. **It is not evidence of failure — it is evidence that you are at the edge of your competence**, which is where growth happens.

Concrete tactics for the moment:
- **Name it specifically.** Not "I'm stupid," but "I don't understand how the webhook signature is verified." Specific problems have solutions.
- **Open your `wins.md`.** Read it. You forget your own progress within a week.
- **Step away from the screen for 10 min.** Walk. Get water. Come back.
- **Tell one person.** Not "I'm failing," but "I'm in over my head on X right now — any advice?" People help when asked.

**The week-3 wall.** Almost every intern hits a "what am I even doing here" moment around week 3. It is *predictable* and *temporary*. When it hits, recognize it: "Ah, this is the week-3 wall. It will pass by week 4." It always does.

## 7.3 Expectation setting

### What you should expect of yourself
- Week 1: shipping nothing. Reading code. Asking dumb questions. **This is correct.**
- Week 2: first tiny PR (a doc fix, a log line). Celebrate it.
- Week 3: first real PR merged. Major milestone — celebrate.
- Week 4–6: 1–3 PRs per week. Picking up tickets independently.
- Week 7–9: owning a small feature end-to-end. Helping others.
- Week 10–12: shipping things people will use after you leave. Writing handoff docs.

### What others expect of you
- **Reliability** > **brilliance.** Show up. Hit deadlines you set. Update tickets.
- **Communication** > **coding speed.** Articulating what you're stuck on > silently grinding.
- **Curiosity** > **knowing the answer.** Asking "why?" five times is more valuable than fake-knowing.
- **Care** > **cleverness.** A reviewer wants to see you cared about edge cases, not that you wrote a one-liner.

## 7.4 The intern identity to build

Pick **one** thing to be known for. Concrete examples:
- "The intern who writes the clearest PR descriptions."
- "The intern who actually monitors metrics after every deploy."
- "The intern who knows the eSIM partner APIs better than the engineers."
- "The intern who turned the team's tribal eSIM knowledge into a wiki."
- "The intern who asks the question everyone else was too shy to ask."

Choose one early (Week 2–3) and *lean into it*. When you leave, you want one sentence that describes you. Engineer that sentence.

**My recommendation for you:** *"The intern who became the team's eSIM domain expert and wrote the docs that didn't exist."* Domain expertise + documentation is the rarest combination in junior engineers, both highly visible, and both perfectly suited to introverted strengths.

## 7.5 The deeper game

Most interns optimize for the return offer. **Optimize for the next 10 years.**

In 10 years, you won't remember:
- Which PR you merged in week 6.
- The specific Kafka topic name.
- The acronym for some payment gateway.

You will remember:
- The TL who showed you what production thinking looks like.
- The first time you debugged a real outage.
- The skip-level who took 20 minutes to talk to you.
- The habit of writing every day.

Build for **that** memory. The return offer is a side effect.

---

# 8. Appendices: Templates Ready to Paste

## A. Pre-1:1 DM (TL or EM)
```
Hey [name], looking forward to our 1:1 tomorrow. Quick agenda I had in mind:
1. [topic 1]
2. [topic 2]
3. (Open time for whatever you'd like to cover)
Anything you'd like me to prep beforehand?
```

## B. Friday "weekly note" to your manager
```
Hi [EM], quick wrap on this week:

**Shipped**
- #4123 activation-code validation (merged Tue, 1% rollout)
- #4140 webhook retry config (merged Thu)

**In flight**
- #4198 aggregator B integration — draft PR up, expecting merge Mon

**Learned**
- Outbox pattern in orders-svc — wrote a 1-pager (link)
- SM-DP+ 202 response semantics

**Blockers / asks**
- None. Could use 15 min next week to chat about the H2 roadmap.

**Goal next week**
- Land #4198. Start on #4220.
```

Send every Friday at 5pm. Senior signal, low effort.

## C. Cold DM to a senior IC outside your team
```
Hi [name], I'm Min, the new SWE intern on eSIM. I've seen your name come up in a few discussions on [topic / their domain]. Would you be open to a 20-min chat sometime in the next 2 weeks? I'd love to learn how you think about [specific area] — I think it'd help me a lot. Totally fine if not / no rush.
```

## D. Asking for help (the "I tried first")
```
Hey [name], working on [ticket]. I'm hitting [specific behaviour]:

[1–3 lines of detail or error / log]

My current hypothesis is [X] because [reason]. I've tried [Y] and [Z]. Before I go further, does this match a pattern you've seen, or am I looking in the wrong place?

No rush — happy to keep digging if you're heads-down.
```

## E. End-of-week wins update to yourself (in `wins.md`)
```
## Week 4 (2026-06-22)
- Shipped activation validation — 0 errors in 7 days at 100% rollout. Caught ~40 invalid orders/day that previously hit aggregator and wasted requests.
- Owned the outbox retry refactor solo. Reviewed by Hari with 2 nits, both stylistic.
- Wrote eSIM glossary wiki page (32 terms). Hari shared it with the wider team.
- Coffee chat with Diana (data eng) — got walkthrough of the cashback funnel pipeline.
```

These are *resume bullets in draft form.* By week 12 you'll have 30+ of them, and writing the final resume will take 20 minutes.

## F. PR description template (commit to your repo as `.github/pull_request_template.md` if allowed)
```markdown
## What
<one sentence>

## Why
Ticket: [ESIM-XXXX]
<one sentence on user/business impact>

## How
- bullet
- bullet

## Test plan
- [ ] Unit tests added
- [ ] Manual: <curl / command and observed result>
- [ ] Edge case: <what>

## Rollout
- Feature flag: `<flag_name>` (default OFF)
- Rollout plan: 1% → 10% → 100% over 48h, watching <metric>

## Rollback
- Disable flag. No DB changes.

## Screenshots / logs (if relevant)
```

## G. The 12-week self-review (write this in Week 11)
```markdown
# Internship Self-Review — Hong Minh, eSIM pod, Summer 2026

## What I shipped
- <feature 1>: <metric impact>
- <feature 2>: <metric impact>
- <ownership area>: <description>

## What I learned
- Domain: eSIM RSP flow, aggregator integrations, GSMA conventions
- Engineering: outbox/saga patterns, observability, Go production patterns
- Process: <specific>

## What I'd do differently
- <one honest thing>
- <one more>

## What's next
- <what you'll do in your final 2 weeks>
- <handoff plan>

## Thanks
- <people, by name, with specific things they taught you>
```

Share with your EM in your week-11 1:1. They'll write half of your performance review *from your own document.* Senior intern move.

---

## Final words

You're going into an internship with three advantages most don't have:
1. You **know you're shy** and you're preparing for it. Self-awareness is 80% of the work.
2. You've **already built a serious side project** (`quanta`). You think like an engineer who's shipped, not a CS student.
3. You're **reading this playbook**. That alone puts you ahead.

The two things this internship is *really* testing:
- **Can you operate in ambiguity?** (Most ICs can't, even senior ones.)
- **Do other people want to work with you?** (Everything else is downstream.)

If you can answer "yes" to both by week 12, the return offer is incidental. You'll have built something more durable: the habits of a senior engineer, ten years early.

**Now close this doc, open your notes app, set up `journal/2026-06-01.md`, and write your first entry — even before Day 1.** Write what you're afraid of. Write what you're excited about. Write what success looks like. That entry will be the most valuable one in the whole journal.

Go ship.

---

# Part II — Engineering Judgment

> **Stack correction note.** Part I was drafted assuming a Go/Kotlin/Kafka/K8s style backend. You've since confirmed the actual stack is **Next.js (App Router) + React + TypeScript + PostgreSQL** with the usual modern web infra around it (likely Vercel or a containerised Node runtime, Prisma/Drizzle/Kysely or raw `pg`, Redis for caching, a queue like BullMQ/SQS, S3/Cloudflare for assets, Datadog/Sentry/OpenTelemetry for observability). All examples from §9 onwards use that stack. Where Part I says "Go service" → read "Next.js Route Handler / Server Action / background worker." Where it says "Kafka" → read "queue (Redis/BullMQ/SQS) or DB outbox." Everything else in Part I still applies.

The rest of this document is about the part of being an engineer that nobody teaches you: **judgment**. How to read a codebase without drowning. How to read a PR in 5 minutes. How to pick the right ticket. How to think before you type. How to reason about uncertainty. How to make yourself trustworthy. The frameworks here are transferable — they'll outlive eSIM, outlive ShopBack, outlive Next.js. They're how the senior engineers around you actually operate, made explicit.

---

## 9. Reading a Large Codebase Without Getting Lost

You said this is your biggest weakness: *"I get lost easily. I spend too much time on one PR, dive too deep into implementation details too early."* This section is the cure. The cure is **a workflow with explicit stopping rules**, not "more discipline."

### 9.1 The core insight

A codebase is not a book. **You will never read it cover-to-cover and you should never try.** A codebase is a graph. You only ever need to understand the *subgraph* relevant to your current task. Senior engineers don't have more memory than you — they have **better stopping rules** about when to stop reading.

Two failure modes to name explicitly:
- **Depth-first drowning**: you open a function, follow it into a helper, into a util, into a library, into a config, into… 90 minutes gone, no understanding of the original feature.
- **Breadth-first paralysis**: you open 40 files, read 3 lines of each, retain nothing, feel overwhelmed.

The fix is a **phased approach** where each phase has a *time box* and an *exit criterion*.

### 9.2 The 14-day codebase ramp (do this in your first two weeks)

| Days | Mode | Goal | Stopping rule |
|---|---|---|---|
| 1–2 | **Bird's-eye** | Know what services/apps exist and how they talk | You can name every top-level folder and what it does in one sentence |
| 3–5 | **One-flow-deep** | Trace ONE user-visible flow end-to-end | You can draw the request path on paper without looking |
| 6–8 | **Data model** | Understand the core 5–10 tables | You can answer "what does an eSIM order look like in the DB?" |
| 9–11 | **Second flow** | Trace a second flow; notice patterns vs. the first | You spot 2 conventions the team uses (folder layout, error handling, auth, etc.) |
| 12–14 | **Your ticket area** | Deep-dive only the subgraph you'll modify | You can list every file your first PR will touch |

Notice: **you don't read the whole codebase. Ever.** You read 2 flows deeply + the area you'll modify. That's enough to be productive. The rest you learn lazily, as tickets demand.

### 9.3 Bird's-eye phase (Days 1–2) — concrete steps

1. Clone, install, run locally. Get the app rendering in your browser. (Half a day, easily.)
2. Open the repo root. List every top-level folder. For each, write ONE sentence:
   ```
   apps/web         → Next.js consumer-facing app (the storefront)
   apps/admin       → Internal admin panel
   packages/ui      → Shared React component library
   packages/db      → Prisma schema + migrations + typed client
   packages/esim    → eSIM domain logic (orders, activation, aggregator clients)
   services/worker  → BullMQ background jobs (webhooks, recon, emails)
   infra/           → Terraform / Pulumi / Docker
   ```
   If you can't write a sentence, **ask in Slack** — don't guess for 2 hours.
3. Open `package.json` (root + each workspace). Skim dependencies. Spot the 5 libraries that matter: ORM, queue, validation (zod?), auth (NextAuth/Clerk?), HTTP client.
4. Open the README and any `docs/` folder. **Skim, don't study.** Time-box: 30 min total.
5. Run `git log --oneline -50` on the main repo. Read recent commit messages. You'll learn the team's vocabulary and what's actively changing.

**Stopping rule for Day 2:** can you, without notes, tell another person: "We have a Next.js storefront and an admin app, both backed by Postgres via Prisma, with a worker service that handles webhooks from eSIM aggregators"? If yes, stop. Move to Phase 2.

### 9.4 One-flow-deep phase (Days 3–5) — the most important skill

Pick ONE flow. For an eSIM team, the obvious one is: **"user buys an eSIM and receives an activation QR."** Trace it end-to-end. This is how:

1. **Start at the UI.** Find the page. In Next.js App Router that's a `page.tsx` somewhere like `apps/web/app/(shop)/checkout/page.tsx`. Read it.
2. **Find the action.** Click in your editor on the form's submit handler. It'll be a Server Action, a Route Handler (`app/api/checkout/route.ts`), or a tRPC procedure. Open it.
3. **Follow the function calls outward, ONE LEVEL AT A TIME.** When you hit a function you don't recognise, do this:
   - Read the function signature and the first 5 lines.
   - Ask: "Do I need to know *how* this works, or just *what* it does?"
   - 90% of the time the answer is "just what it does." Write a one-line note (`createOrder(input) → inserts a row in orders + emits an event`) and **go back up**.
4. **Find the DB writes.** Search for the Prisma/SQL calls. Note which tables get written and in what order.
5. **Find the external calls.** Search for `fetch(`, the HTTP client name, or the aggregator SDK. Note which third-party endpoints fire and when.
6. **Draw it.** On paper or in a `.md` file. Boxes and arrows. Like this:

   ```
   [Checkout page] --submit--> [POST /api/checkout]
                                      |
                                      v
                            [validateCart()] ----> Postgres: read carts, products
                                      |
                                      v
                            [createOrder()]  ----> Postgres: INSERT orders, order_items
                                      |
                                      v
                            [chargePayment()] ---> Stripe API
                                      |
                                      v
                            [enqueue("provision-esim", orderId)]
                                                          |
                                                          v (worker service)
                                            [provisionEsim job]
                                                          |
                                                          v
                                            [aggregator.createProfile()] -> Airalo API
                                                          |
                                                          v
                                            Postgres: UPDATE orders SET status='provisioned',
                                                      INSERT esim_profiles
                                                          |
                                                          v
                                            [sendActivationEmail()] -> SendGrid
   ```

That diagram is gold. Save it in your notes. You will reference it for the entire internship. **The diagram is the artifact, not the reading.** Reading without drawing is what gets you lost.

### 9.5 The "what matters / what doesn't" heuristic

When reading code, classify every file/function into one of three buckets within 60 seconds:

| Bucket | How to recognise | What to do |
|---|---|---|
| **Core domain** | Business logic, DB writes, money/state changes, third-party calls | Read carefully. Take notes. |
| **Glue/plumbing** | Routing, middleware, dependency wiring, type definitions | Skim. Know it exists. Don't memorise. |
| **Infrastructure** | Logging, retries, config loading, test setup | Ignore unless your ticket touches it. |

Most interns waste time in buckets 2 and 3 because they look "important" (lots of files!). They aren't. **The core domain is usually 10–15% of the LOC and 90% of the meaning.**

### 9.6 New-codebase checklist (use this in your first week)

Print this. Tick boxes:

- [ ] I can `git clone`, install, and run the app locally
- [ ] I can run the test suite locally and watch it pass
- [ ] I have the DB running locally with seed data
- [ ] I can list every top-level folder and what it does
- [ ] I have traced ONE complete user flow end-to-end on paper
- [ ] I know the 5–10 core DB tables and their relationships
- [ ] I know where logs go (Datadog? Sentry? local stdout?)
- [ ] I know where the deploy pipeline lives and what triggers it
- [ ] I have submitted ONE trivial PR (typo, small refactor) just to learn the PR process
- [ ] I know who to ask about: domain, infra, code review, urgent prod

If any box is unticked after Week 2, **that's your priority**, not your ticket.

### 9.7 Hard rules to stop yourself getting lost

These are the rules. Write them on a sticky note:

1. **Time-box every "I'll just understand this" rabbit hole to 25 minutes.** Use a timer. When it rings, you stop, write down what you learned, and zoom back out.
2. **Never read more than 3 levels of call stack deep without writing a note.** If you find yourself 5 calls deep, you've lost the plot. Go back up and write what you learned.
3. **If you've opened 10+ files and don't have a diagram yet, stop and draw one.** The diagram forces synthesis.
4. **One question per rabbit hole.** Before opening a file, finish the sentence: "I'm opening this because I want to know ____." If you can't, don't open it.
5. **When in doubt, ask.** A 2-minute Slack message saves 2 hours of reading. (See §14.)

---

## 10. Reading PRs Effectively

Your other stated weakness: *"I spend too much time on one PR."* PRs are not articles to study; they're **signals to scan**. Different PRs deserve wildly different amounts of attention. Here's the system.

### 10.1 The 3-tier triage

Every PR you encounter (yours, teammates', random ones you're tagged on) falls into one of three tiers. Decide the tier in **30 seconds**, then commit to the corresponding workflow.

| Tier | Examples | Time budget | Workflow |
|---|---|---|---|
| **T1: Scan** | Renames, copy changes, dependency bumps, config tweaks, PRs unrelated to your area | 2–5 min | §10.2 |
| **T2: Learn** | Touches code near your ticket, introduces a pattern you don't know, reviewed by a senior you want to learn from | 15–30 min | §10.3 |
| **T3: Deep-dive** | Your own PR pre-submit, a PR you're a required reviewer on, a refactor of code you'll soon modify | 45–90 min | §10.4 |

**The mistake:** treating every PR as T3. You don't have the hours. Most PRs are T1. Be honest.

### 10.2 T1 — The 5-minute scan

1. Read the PR title and description. (30 sec.)
2. Look at the Files Changed count and total +/- lines. Form an expectation. (10 sec.)
3. Skim the file list. Note the folders touched. (30 sec.)
4. Open 1–2 representative files. Skim. (2 min.)
5. Read the top 3 review comments if any. (1 min.)
6. Done. Move on.

**What you take away:** "Team is migrating from X to Y" or "they're adding rate-limiting to the aggregator client" — a one-line mental note. Not understanding. Awareness.

### 10.3 T2 — The 20-minute learning read

1. Read description + linked ticket. Understand the *why*. (3 min.)
2. Look at the test file FIRST. The tests tell you the intended behaviour faster than the code. (5 min.)
3. Read the production code, top-down: entry point → core logic → helpers. (8 min.)
4. Read review comments and the author's responses. **This is where the gold is** — you see senior engineers' taste in action. (4 min.)
5. Write a 3-line note in your PR-learning journal (template in §11). (1 min.)

### 10.4 T3 — The deep-dive review

1. Pull the branch locally. Run it. (5 min.)
2. Read the ticket and any design doc linked. (5 min.)
3. Read tests. Run them. Try to break them with edge cases in your head. (15 min.)
4. Read production code carefully. Ask: *what could go wrong?* (20 min.)
5. Check: error handling, input validation, DB query performance (N+1?), security (authz checks?), observability (logs/metrics?), backward compatibility (migrations safe?). (15 min.)
6. Write thoughtful comments. Frame as questions, not demands. (10 min.)

### 10.5 PR-reading questions (the senior engineer's checklist)

When in T2/T3, scan for these. Each one is a thing you'll learn to spot:

- **What's the blast radius if this is wrong?** (One user? All users? Money?)
- **Is this change reversible?** (Code: yes. Migration: maybe. Data backfill: no.)
- **Are there silent failure modes?** (Try/catch that swallows errors? Missing await?)
- **Does the test actually test the behaviour, or just the implementation?**
- **What happens at the boundaries?** (Empty input. Maximum input. Concurrent calls. Network timeout.)
- **Who else depends on this code?** (Use editor "Find references" to check.)
- **If I joined the team next month and read this, would I understand *why*?**

You won't catch all of these as an intern. But every PR where you catch ONE is a level-up.

### 10.6 Your PR-learning journal

Keep a file `notes/pr-journal.md`. After every T2 or T3 PR, write:

```markdown
## PR #1234 — "Add idempotency keys to aggregator calls" (2025-01-15)
- **Why:** Aggregator sometimes returns 200 after we already retried, causing double-provisioning.
- **Approach:** Generate UUID at order creation, pass as `Idempotency-Key` header, aggregator dedupes.
- **What I learned:** Idempotency keys belong to the *caller*, generated *before* the call, stored so retries reuse them.
- **Pattern to remember:** Any external write should have an idempotency strategy. Either the API supports it (Stripe, Airalo) or you build a dedupe table on your side.
- **Question I had (and asked):** Why UUIDv4 not UUIDv7? Answer: aggregator doesn't care, v4 is fine.
```

After 3 months you'll have ~50 of these. That document is more valuable than any course you could buy.

---

## 11. Engineering Notes That Compound

Part I §4 covered the folder layout. Here we extend it with the **note templates that matter most** + a real worked example.

### 11.1 The four note types you actually need

| Type | When you write it | Purpose |
|---|---|---|
| **Daily log** | End of each day, 5 min | Cheap memory; future-you debugging "what was I doing on Tuesday?" |
| **System note** | When you finally understand a subsystem | Permanent reference; replaces re-reading code |
| **Decision note** | When you (or the team) chose A over B | Captures *why*; prevents re-litigating |
| **Debug note** | When you solve a non-trivial bug | The single highest-leverage note type |

### 11.2 Debug note template (use every time you fix a non-trivial bug)

```markdown
## [BUG] Webhook handler dropping aggregator status updates (2025-02-03)

### Symptom
~5% of provisioned eSIMs stuck in `pending` state in DB despite aggregator dashboard showing `active`.

### How I found it
- Started in Datadog → filtered `service:worker status:error` → no errors. Dead end.
- Then queried Postgres: `SELECT count(*), status FROM esim_profiles GROUP BY status` → ~5% pending older than 1h.
- Picked one pending order. Searched logs for that order_id. Found webhook received but handler logged "ignored, unknown event_type".
- Diffed event_type strings: aggregator changed `profile.activated` → `esim.activated` last week.

### Root cause
Hard-coded event_type strings in `handleWebhook()`. Aggregator changed their schema without notice. Our handler silently ignored unknown events instead of erroring.

### Fix
1. Updated string match.
2. Added: unknown event_type now logs at `warn` level + increments a metric → alert if > 0.
3. Backfilled the 47 stuck orders via one-off script.

### What I'd do differently
- Should have had the warn-on-unknown from day one. Silent ignore is a footgun.
- Should subscribe to the aggregator's changelog (asked TL to add to onboarding).

### Pattern
**Silent ignores are bugs in waiting.** Default to loud failure for anything you don't recognise.
```

This note will save someone (maybe you) 4 hours in 6 months when the aggregator changes their schema again.

### 11.3 System note template

```markdown
## SYSTEM: eSIM provisioning pipeline (last verified 2025-02-10)

### Purpose
Take a paid order → call aggregator → store profile → email QR to user.

### Components
- `apps/web/app/api/checkout/route.ts` — accepts order, charges, enqueues job
- `services/worker/jobs/provisionEsim.ts` — calls aggregator, writes profile
- `services/worker/jobs/sendActivationEmail.ts` — chained after provision
- `packages/esim/aggregators/airalo.ts` — Airalo HTTP client (retries, idempotency)
- DB tables: orders, order_items, esim_profiles, webhook_events

### Failure modes I've seen
- Aggregator 5xx → BullMQ retries 5 times with exp backoff → DLQ
- Aggregator returns 200 with `status: "pending"` (async provisioning) → webhook completes later
- Webhook arrives BEFORE our DB transaction commits → race condition handled by 3s retry in webhook handler

### Diagram
[see notes/diagrams/esim-provisioning.png]

### Last gotcha
Aggregator event_type names can change silently. We now alert on unknown event_types.
```

### 11.4 The compounding effect

After 12 weeks you'll have:
- ~60 daily logs (skim-able)
- ~15 system notes (permanent reference)
- ~10 decision notes (saves political/architectural debates)
- ~20 debug notes (each one a future-bug-prevented)
- ~50 PR-journal entries (your engineering taste, made explicit)

**Total: ~155 documents that didn't exist before.** That's a body of work. That's also what makes the difference between an intern who "had a good time" and an intern who "actually leveled up." You'll re-read these for the rest of your career.

---



## 12. Picking Tickets Strategically

Most interns take whatever ticket they're handed. That's fine for week 1, but by week 3 you should be **steering toward tickets that maximise growth**. Your TL will almost always say yes if you ask thoughtfully.

### 12.1 The ticket evaluation framework

For any ticket, score it on 4 axes (each 1–5):

| Axis | Question | Why it matters |
|---|---|---|
| **Learning** | Will I learn a new concept, pattern, or part of the system? | Internships are for learning. |
| **Visibility** | Will the result be observable by other engineers / PM / users? | Builds reputation, helps return offer. |
| **Ownership** | Is there a clear "done" and am I the driver? | Practice shipping. End-to-end is the skill. |
| **Risk** | What's the blast radius if I mess up? | Too low = boring. Too high = scary as intern. |

**Sweet spot:** Learning ≥ 3, Visibility ≥ 3, Ownership ≥ 4, Risk = 2–3.

### 12.2 Ticket archetypes

| Archetype | Example | Good for intern? |
|---|---|---|
| **Bug fix (small)** | "Wrong currency symbol on receipt" | Week 1 only. Easy win, low learning. |
| **Bug fix (deep)** | "Webhook drops 2% of events" | **GREAT.** Forces system understanding, teaches debugging. |
| **Feature (small, isolated)** | "Add filter dropdown to admin page" | Good week 2–4. Practice E2E. |
| **Feature (cross-team)** | "New eSIM region rollout: Japan" | **GREAT** week 5+. Visibility + ownership. |
| **Refactor (your call)** | "Migrate aggregator client to typed schema" | **GREAT** if scoped tight. Shows initiative. |
| **Infra (CI/build/deploy)** | "Add preview deploys per PR" | Risky as intern unless paired. |
| **Migration (DB schema)** | "Split orders into orders + order_items" | **DANGEROUS.** Don't drive alone — pair with senior. |
| **Performance** | "Checkout p95 from 2s → 500ms" | **GREAT** if you can measure. Teaches profiling. |

### 12.3 The "career-acceleration" ticket (aim for ONE of these)

Around week 4, pitch your TL on **one ticket that you own end-to-end, has a measurable outcome, and lasts 3–4 weeks**. Examples:

- "Reduce checkout failure rate from X% to Y% by improving aggregator retry strategy."
- "Add idempotency keys to all external write calls; eliminate one class of double-charge bug."
- "Build an internal dashboard for ops to see provisioning queue health."
- "Migrate webhook handlers from string match to typed Zod schema; alert on unknown events."

This is the project you'll talk about for the next 5 years of interviews. **Pick it deliberately.** It needs: a clear before/after metric, your name attached, and a senior willing to mentor.

### 12.4 How to ask for a better ticket (without being annoying)

Don't say: *"This ticket is boring, can I have a different one?"*

Do say (1:1 with TL):
> "I've finished the [X] ticket and learned [Y] from it. For the next thing I'd love something where I get to [touch the worker service / debug a real prod issue / own a small feature end-to-end]. Is there anything in the backlog that fits, or should I keep going with [current category]?"

You're (a) showing you finished, (b) showing you reflected, (c) asking for direction, (d) leaving the decision with them. They will almost always find you something good.

---

## 13. How Senior Engineers Think Before Coding

The biggest gap between a junior and a senior is **time spent before the first keystroke**. Juniors open the editor and start typing. Seniors spend 30–60% of ticket time *not coding*. Here's what they're doing.

### 13.1 The pre-code checklist (do this for every non-trivial ticket)

Before you write a line of code, write a short doc (in the ticket, in a `.md`, or in a Slack thread to yourself). Answer:

1. **Problem in one sentence.** Not the solution. The problem. ("Users see stale eSIM status because we cache the profile page for 60s and don't invalidate on webhook.")
2. **Who is affected? How often? How badly?** ("All eSIM buyers, ~1k/day, mostly cosmetic but causes support tickets.")
3. **What's the simplest fix?** Always articulate the dumb version. ("Remove the cache.")
4. **Why is the simplest fix not enough?** ("Removes 80% of page-load benefit, profile page is hot.")
5. **What are 2 other options?** ("Cache with shorter TTL"; "Cache with webhook-driven invalidation.")
6. **What does each option cost?** (Code complexity, infra, ongoing maintenance, blast radius if wrong.)
7. **What's my recommendation, and why?**
8. **What could go wrong with my recommendation?** (Pre-mortem.)
9. **How will I know it worked?** (Metric, test, manual check.)
10. **What's the rollback plan?** (Revert PR? Feature flag? Config toggle?)

This is ~30 min of writing. It will save you 5 hours of coding the wrong thing.

### 13.2 The architectural-considerations checklist

For any feature touching the backend, scan for these:

| Concern | Ask yourself |
|---|---|
| **DB schema** | New tables? New columns? Indexes? Migration safe to run with old code running? |
| **API contract** | Backward compatible? Versioning? Who else consumes this? |
| **Caching** | What's cached? Where? When does it invalidate? Stale-while-revalidate? |
| **Concurrency** | Can two requests race? Need a lock? Optimistic concurrency? |
| **Idempotency** | If client retries, does it double-write? |
| **Error handling** | What if external call fails? Retry? Surface to user? DLQ? |
| **Observability** | Logs at the right level? Metric for the new operation? Trace span? |
| **Security** | Authz check? Input validation? Rate limit? PII handling? |
| **Performance** | N+1 query? Unbounded loop? Big payload? |
| **Feature flag** | Should this ship dark? Gradual rollout? |
| **Tests** | Unit (logic), integration (DB/HTTP), E2E (user flow)? |
| **Rollback** | If broken in prod, what do we do at 2am? |

You don't need a perfect answer to all 12. You need to have **thought about each** so the PR reviewer doesn't have to remind you.

### 13.3 Worked example — a real ticket

**Ticket:** "Show 'Activate now' button on the eSIM detail page only when the profile is ready."

Junior approach (90 minutes, then a PR):
1. Add a state check in the React component.
2. If `status === 'active'`, show button. Else, don't.
3. PR.

Senior approach (40 min thinking, 50 min coding):
1. **Problem:** Currently we always show the button; clicking when not-ready returns an error toast. Bad UX.
2. **Who/how often:** All eSIM buyers, on every detail page view in the first 2 minutes after purchase.
3. **Simplest fix:** Hide button when status !== 'active'.
4. **Why not enough:** Status is stored in DB. Page loads with the status at fetch time. If status changes server-side (webhook fires), client UI doesn't update. User would have to refresh.
5. **Options:**
   - (a) Hide button + add manual "Refresh" button.
   - (b) Hide button + poll status every 5s while status === 'pending'.
   - (c) Hide button + WebSocket / SSE push from server on status change.
6. **Cost:**
   - (a) Cheap, ugly UX.
   - (b) Cheap, ~12 extra requests per pending order, fine at our scale.
   - (c) Real-time, but adds infra complexity (we don't have SSE yet).
7. **Recommendation:** (b). Ship now, revisit (c) if we add SSE for other reasons.
8. **Pre-mortem:** Polling forever if status stuck at pending → bug. Fix: stop polling after 5 min, show "Taking longer than expected" message + support link.
9. **Success metric:** Drop in "clicked activate while pending" error toast count (we already track it).
10. **Rollback:** It's a UI change behind no flag, but the change is small. If broken, revert PR.

Now they code. The PR is small, the description is clear, the reviewer approves in 10 minutes. **This is the difference.** It's not more talent. It's 30 minutes of structured thinking.

### 13.4 When to write a design doc vs. just think

| Ticket size | What to produce |
|---|---|
| < 1 day | Mental checklist + 2 lines in the ticket |
| 1–3 days | A short `### Design` section in the ticket |
| 3–10 days | A separate design doc, ~1 page, shared with TL before coding |
| > 10 days | Full design doc, reviewed by 2+ engineers, with diagrams |

As an intern, **err on the side of writing more than you think you need to.** Writing forces clarity. The doc is also evidence of your thinking for your performance review.

---

## 14. Asking Questions Like a Senior Junior

This extends Part I §3.3 (the 30/90/EOD rule). Here's the **quality** of questions.

### 14.1 The hierarchy of questions

From worst to best:

1. **"It doesn't work."** (Useless. Wastes everyone's time.)
2. **"How do I do X?"** (OK for week 1. Boring by week 3.)
3. **"I tried A and B, both failed in this way [paste]. I think it's because [hypothesis]. Is there a C I'm missing?"** (Good. Shows effort + hypothesis.)
4. **"I'm choosing between A and B. A is simpler but [downside]; B is more robust but [cost]. The ticket implies we care more about [X]. I lean B. Am I weighing this right?"** (Senior-junior. Shows judgment + invites mentorship.)

**Aim for level 3 by week 2, level 4 by week 6.**

### 14.2 Slack templates for technical questions (Next.js / Postgres edition)

**Bug help:**
> Hey, stuck on something in [ticket]. **Symptom:** the `/api/checkout` route returns 500 with [error] when [condition]. **What I tried:** (1) checked the Prisma query — runs fine in isolation; (2) added logs around the await — error happens before the DB call. **Hypothesis:** zod parse is throwing because the new `region` field isn't in the request schema. **Question:** should I add it to the request schema, or is the frontend supposed to be sending it differently? No rush.

**Design help:**
> For the activation-status feature, I'm picking between polling every 5s and adding SSE. Polling is ~12 extra requests per pending order; SSE means new infra. I lean polling because we don't have SSE elsewhere yet. Am I right that the scale is low enough to not worry, or is there a number I should check first?

**Context help:**
> Reading through `provisionEsim.ts` and I see we catch `AggregatorTimeout` and re-enqueue, but `AggregatorAuthError` is re-thrown. Is that intentional (auth errors should hard-fail because retrying won't help) or historical?

### 14.3 What to do BEFORE asking

Spend up to your 30-min budget on:

1. Read the error message *carefully*. (Most answers are in the stack trace.)
2. Search the codebase for the error string or function name. (`Cmd-Shift-F`.)
3. Check git blame on the relevant line. Who wrote it? Why?
4. Read the relevant test. Tests document intent.
5. Search Slack / your team's docs / Notion for prior discussion.
6. One Google / docs check.

If after 30 min you don't have a hypothesis, **ask**. If you have a hypothesis but want a sanity check, **ask**. Asking with a hypothesis is always welcome; asking with nothing is not.

### 14.4 Asynchronously > synchronously (usually)

Default: post in the team channel (or a thread). Why:
- Anyone available can answer.
- Answer is searchable for the next person.
- Doesn't interrupt one specific person.

Use DM or "tap on shoulder" when:
- It's blocking and time-sensitive (production issue).
- It's about social/career/personal stuff (1:1 vibes).
- The question is sensitive (something about a teammate, performance, etc.).

### 14.5 After you get an answer

Always:
1. Thank them.
2. Confirm understanding in your own words ("So the reason is X, and the fix is Y, did I get that right?").
3. Update your notes (§11).
4. If the answer revealed missing docs, **offer to add them**. ("I'll add a note to the README so the next intern doesn't hit this.") This is one of the highest-leverage things you can do as an intern.

---

## 15. Daily Learning System

Internship hours are limited. You can't read everything. Here's a **curated** learning system for the Next.js / TypeScript / Postgres stack.

### 15.1 Tier-1 sources (worth reading regularly)

| Source | Format | Why |
|---|---|---|
| **Next.js docs (App Router section)** | Reference | Authoritative; re-read sections as you encounter them at work. |
| **Lee Robinson's blog** (leerob.io) | Blog | Vercel DevRel; writes about Next.js patterns, Postgres, auth. Concrete. |
| **Josh Comeau's blog** (joshwcomeau.com) | Blog | Best writing on React / CSS / animations. Deep but readable. |
| **Dan Abramov — overreacted.io** | Blog | React mental models. Slow reads but they reshape how you think. |
| **Kent C. Dodds — epicweb.dev / blog** | Blog | Testing, React patterns, forms. Practical. |
| **PostgreSQL official docs** | Reference | Read one chapter a week. Start with "Performance Tips" and "Indexes". |
| **Hussein Nasser** (YouTube) | Video | Databases, networking, backend fundamentals. Long but excellent. |
| **ByteByteGo** (YouTube / newsletter) | Mixed | System design at a digestible level. |
| **TypeScript handbook** (the new one) | Reference | Read once cover-to-cover. Then refer back. |
| **Effective TypeScript** by Dan Vanderkam | Book | 83 items; ~20 min each; transforms your TS quality. |
| **Designing Data-Intensive Applications** by Kleppmann | Book | The book. One chapter every 2 weeks. Lifetime ROI. |

### 15.2 Tier-2 sources (occasional / topical)

- **Theo Browne** (YouTube) — Next.js + T3 stack, opinionated, fast-paced.
- **Web.dev** — performance, web platform.
- **The Pragmatic Engineer** (newsletter) — industry, career, company practices.
- **Increment magazine** archive — deep dives on infra/databases.
- **Use the Index, Luke** (use-the-index-luke.com) — SQL indexing, free book online.
- **High Performance Browser Networking** by Ilya Grigorik — networking fundamentals.

### 15.3 What to read about specifically

| Week | Topic | Why |
|---|---|---|
| 1 | Next.js App Router basics, Server Components vs. Client Components | You'll use these every day. |
| 2 | Server Actions, Route Handlers, data fetching patterns | Where most of the bugs live. |
| 3 | React Server Components mental model (Dan Abramov post) | The hardest part to internalise. |
| 4 | Postgres: indexes, EXPLAIN ANALYZE, common index types | Your first perf ticket needs this. |
| 5 | Transactions, isolation levels, row locking | Concurrency bugs you'll write. |
| 6 | TypeScript: discriminated unions, narrowing, generics | Cleaner code, fewer runtime bugs. |
| 7 | Caching: HTTP, CDN, Next.js cache, application cache | Critical for perf. |
| 8 | Observability: logs vs metrics vs traces; OpenTelemetry basics | Production thinking. |
| 9 | Idempotency, retries, exponential backoff, DLQs | Distributed systems 101. |
| 10 | Designing Data-Intensive Apps Ch 1–3 (reliability, scalability) | Vocabulary upgrade. |
| 11 | Webhooks, signatures, replay attacks | eSIM domain relevant. |
| 12 | Reflect: re-read your own notes; identify next 3-month learning plan | Compounding starts here. |

### 15.4 The 20-min daily learning slot

Block 20 minutes at the start of every day. Pick ONE thing from a tier-1 source. Read or watch. Write 3 lines in your daily log:
- What I read
- One thing I learned
- One thing I want to try at work

20 min × 5 days × 12 weeks = **20 hours of structured learning** beyond your work. That's a course.

### 15.5 Active learning > passive learning

Reading is the start, not the end. For each non-trivial concept, do one of:

1. **Build a tiny demo** in a scratch repo. (e.g., "polling with SWR" → 30-line `app/page.tsx`.)
2. **Find it in the production codebase.** (e.g., "how does our team do optimistic updates?")
3. **Explain it in your notes** as if teaching another intern. (Feynman technique.)
4. **Use it in your next PR.** Even a small use. The first time you write it for real cements it.

Passive reading is ~10% retention. Active use is ~70%.

---

## 16. Debugging Production Systems Methodically

This is the skill that separates good engineers from great ones. Most bugs in production are not algorithmic; they're **integration**, **state**, or **assumption** bugs. Here's the method.

### 16.1 The 30-minute debugging workflow

When you're on a bug:

| Minute | Activity |
|---|---|
| 0–5 | **Reproduce.** Can you make it happen on demand? If yes, you're 80% done. If no, that's a clue too (race? data-dependent?). |
| 5–10 | **Form 2 hypotheses.** Not 1 (tunnel vision). Not 5 (analysis paralysis). Two. |
| 10–20 | **Test the cheaper hypothesis first.** Logs, DB query, quick code read. |
| 20–25 | **Update hypotheses.** What does the new data eliminate? Add. |
| 25–30 | **If stuck, write down what you know and ask for help.** Don't waste a 4th hour. |

### 16.2 The triangulation toolkit

Three sources of truth. Use them together, not one at a time.

1. **Logs** — what the code *thought* was happening.
2. **Metrics** — how often, how fast, how many.
3. **Traces (distributed tracing)** — the path of a single request across services.
4. **Database state** — the ground truth.

For an eSIM "stuck order" bug:
- **Logs**: filter to one stuck order_id. What's the last log line?
- **Metrics**: is the "provision_succeeded" counter going up? Did it drop at a specific time?
- **Traces**: pull the trace for one stuck order. Where did the span end?
- **DB**: `SELECT * FROM orders WHERE id = X` + `SELECT * FROM esim_profiles WHERE order_id = X` + `SELECT * FROM webhook_events WHERE order_id = X ORDER BY created_at`.

You will find the bug at the intersection. One source alone is often misleading.

### 16.3 Narrowing the search space

The fundamental skill is **bisection**. Whatever the bug, you're trying to halve the search space each step.

| Type of bisection | How |
|---|---|
| **Time** | "Worked yesterday, broken today" → git bisect. |
| **Users** | "Affects 5% of users" → what do those 5% have in common? (Region? Plan? Browser?) |
| **Inputs** | "Fails on some orders" → diff a failing order's data vs. a passing order's. |
| **Code path** | Add a log halfway through the function. Did it reach there? Now halve again. |
| **Layers** | Frontend / API / worker / external. Eliminate from the outside in (or inside out). |

If you find yourself "trying random things," **stop and ask: what would halve the search space?**

### 16.4 Strong vs. weak debugging reasoning

**Weak** (don't do this):
> "I think the issue might be the cache. Let me clear it and see. … Still broken. Maybe it's the database. Let me restart the connection pool. … Still broken. Maybe it's…"

This is *guessing*. You're not learning anything between attempts. Each try costs time but produces no new information.

**Strong** (do this):
> "The bug is that webhook X isn't being processed. The webhook *arrives* (I see it in webhook_events). The handler *runs* (I see the entry log). The handler *exits without error* (I see the exit log). But the state isn't updated. Therefore the bug is between handler-entry and handler-exit, and isn't an exception. Two hypotheses: (a) the SQL UPDATE is running but matching 0 rows, (b) the UPDATE is wrapped in a transaction that rolls back. I'll test (a) first by adding a log of the row count returned by the UPDATE."

Each step **eliminates** possibilities. That's debugging.

### 16.5 Root cause vs. symptom

When you find "a" fix, ask: **is this the root cause, or just one symptom?**

Example: "Webhook handler crashes on null event.profile_id."
- **Symptom fix:** Add null check. Skip the event.
- **Root cause questions:** Why is profile_id null? Is the aggregator sending malformed events? Did we change our schema and forget to update the parser? Is there a new event_type that doesn't have profile_id?

Ship the symptom fix to stop the bleeding. **Then** investigate root cause. Often the symptom fix becomes permanent because root cause is in someone else's code, and that's OK — but only if you *consciously decided*.

### 16.6 The post-mortem habit

After any prod bug you fixed, write a debug note (§11.2). Include:
- Symptom
- How you found it (the actual path, including dead ends — dead ends teach)
- Root cause
- Fix (and whether it's symptom or root)
- What would have detected it earlier (test? metric? assertion?)
- Pattern (one-line lesson)

Read your own debug notes back every month. You'll see your patterns.

---

## 17. Becoming a High-Signal Intern

There is an invisible reputation system on every engineering team. The good news: most interns don't know it exists, so participating at all puts you ahead. Here's what actually moves the needle.

### 17.1 Signals seniors notice (positive)

- **Follow-through.** You said you'd do X by Friday. You did X by Friday. (Or you flagged Wednesday that you wouldn't and re-scoped.)
- **Closing the loop.** "Update on the thing you helped me with yesterday — fixed, here's the PR, thanks again."
- **Pre-loaded context in questions.** (See §14.)
- **Improving things you weren't asked to.** (Adding a missing doc; fixing a flaky test; updating onboarding when you hit a friction point.)
- **Calm under prod issues.** Not panicking, asking what to do, taking notes.
- **Saying "I don't know" + "I'll find out."** Confident humility.
- **Bringing receipts.** "We deploy 3x faster than last quarter — here's the chart." Even for small wins.

### 17.2 Anti-signals (the team notices these too, silently)

- Disappearing for half a day with no Slack activity and no progress to show.
- Asking the same question twice (you didn't take notes the first time).
- Over-promising scope and silently missing.
- "It's done" PRs that obviously weren't tested locally.
- Defensiveness in code review.
- Slack-presence theater (lots of green dot, low actual output).
- Always agreeing in meetings; never having an opinion.
- Saying "easy" or "trivial" about things you haven't done. (Seniors know.)

### 17.3 Status update template (weekly, async — strong version)

```
### Week 4 update — Hong Minh

**Shipped:**
- PR #1234 — webhook event_type validation (merged Tue)
- PR #1245 — backfill script for stuck orders (run Thu, 47 orders fixed)

**In progress:**
- [TICKET-567] aggregator idempotency keys — design doc up, implementing this week
  - Risk: schema migration on `orders` table; will pair with @sarah on rollout

**Learned:**
- How our BullMQ retry strategy works (notes added to team wiki)
- N+1 query I introduced was caught in review — added test that asserts query count

**Asks:**
- Need 15 min from @lee to review the idempotency design doc by Wed
- Would like to shadow on-call rotation in week 6 if possible

**Blockers:** none
```

vs. the **weak version**:

```
This week: worked on tickets. Made progress. No blockers.
```

The strong version takes 5 minutes to write. It is the single highest-ROI thing you do all week. Your TL forwards it to the EM. The EM remembers your name. The return-offer conversation goes well.

### 17.4 Ownership signals

When you "own" something, you do these without being asked:
- You monitor it after deploy. (Dashboards open for 30 min post-merge.)
- You write the runbook for it.
- You answer questions about it in Slack even when you're not on duty.
- You proactively flag risks. ("Heads up — this aggregator endpoint occasionally returns 502, I added retry but if it spikes we should fall back.")
- You teach someone else how it works.

You don't have to own much as an intern. Owning *one thing* completely beats touching ten things partially.

---

## 18. Learning From Senior Engineers Intentionally

You're surrounded by people whose judgment you want. Most interns absorb ~10% of what's available; you can absorb 50% with deliberate attention.

### 18.1 What to watch in architectural discussions

Sit in. Don't talk for the first 20 minutes. Take notes on these specifically:

- **What's the FIRST question the senior asks?** (Usually it's about constraints, scale, or "who needs this." That's the prioritisation lens.)
- **What do they assume vs. ask?** (They assume things you wouldn't. They ask things you wouldn't think to ask. Both are signal.)
- **When they disagree, how do they disagree?** (Do they frame as "I'd worry about X" vs. "you're wrong"? Note the language.)
- **What do they ignore?** (As important as what they discuss. They're filtering. You want their filter.)
- **What metaphors do they use?** ("This is like the cart abandonment thing in 2023" — that's pattern matching, and the pattern is reusable.)

After the meeting, write a note: *"In the [topic] discussion, [name] focused on [thing] first. I would have focused on [other thing]. The reason their priority is better is [reason]."*

### 18.2 What to watch in debug sessions

If you ever get to pair-debug with a senior, **say very little, watch a lot**. Note:

- What command/tool do they reach for FIRST?
- When do they form a hypothesis vs. keep gathering data?
- When do they read code vs. test in a REPL vs. check the database?
- How do they decide a hypothesis is dead?
- What do they do when stuck? (Take a break? Talk it out? Re-read the requirements?)

### 18.3 What to watch in code reviews

Read their review comments on others' PRs. This is the cheapest, highest-fidelity window into senior taste. For each comment, ask: *would I have caught this? Why not?*

Categories of senior review comments:
- **Naming** ("`x` should be `pendingOrderCount` — `x` will confuse the next reader")
- **Boundary** ("what happens when `items` is empty?")
- **Concurrency** ("two requests can hit this between the check and the update")
- **Observability** ("we need a log here so future-us can debug")
- **Simpler alternative** ("you could do this with a single SQL CASE instead of three queries")
- **Failure mode** ("if the third call fails, the first two writes are orphaned — wrap in tx or compensate")

Make a tally over a month. You'll see what they care about. Then you start catching it yourself before they have to comment.

### 18.4 Reverse-engineering reasoning

When a senior makes a call you don't understand, **ask afterwards** (DM, not in the meeting):

> "Quick one: in the design meeting you pushed back on the queue-per-region idea and suggested a single queue with region tags. I would have gone the other way — what was the consideration I missed?"

90% of seniors love this question. The 10% who don't, you've learned something else about.

### 18.5 The shadow week

In week 6 or 7, ask your TL: "Can I shadow you for a day or half-day? Just sit next to you, watch you work, ask questions in the gaps." Almost nobody asks this. Almost everyone says yes.

You'll see: how they triage Slack, how fast they read PRs, how they decide what to do next, how they handle interruptions, what their tools are, what shortcuts they use. **One day of shadowing > one week of reading blogs.**

---

## 19. Operating Under Ambiguity

Most intern tickets are well-defined. The interesting tickets aren't. Senior engineers' real skill is **moving forward when nothing is fully specified**.

### 19.1 The two reactions to ambiguity

- **Junior reaction:** Freeze. Ask for clarification on every detail. Wait for someone to tell them what to do. Make zero progress.
- **Senior reaction:** Reduce ambiguity by **acting + stating assumptions explicitly**. Ship a small thing. Learn from feedback. Move again.

Both ask questions. The difference is *which* questions, and what they do between asking and getting answers.

### 19.2 The assumption-stating technique

When a ticket is vague, write:

> "Here's how I'm interpreting this ticket: [your understanding]. I'm assuming: (a) [X], (b) [Y], (c) [Z]. If any of those are wrong, please correct me. Otherwise I'll start on (a) tomorrow morning."

This shifts the work to the requester to *disagree* (cheap) rather than to *fully specify* (expensive). Most people will skim, say "looks right," and you can move. If they correct you, you've saved a week.

### 19.3 What to ask vs. what to assume

| Type | Action |
|---|---|
| **Reversible, low-impact** (variable name, file location, internal API shape) | **Assume.** Note it. Move. |
| **Reversible, high-impact** (which DB index, which library, retry strategy) | **State assumption, proceed, mention in PR.** |
| **Irreversible, low-impact** (one-off migration, log format) | **Quick async ask.** Don't block. |
| **Irreversible, high-impact** (schema change, public API, security boundary, anything with money) | **Always ask.** Don't ever assume. |

The mistake interns make: asking about everything (looks unsure), OR assuming about everything (creates rework). The split above is the right split.

### 19.4 The shipping-to-learn loop

When you don't know, **the cheapest way to find out is often to build the smallest possible version and see what breaks**. This is not laziness; it's an information-gathering strategy.

Example: "Should we cache the eSIM detail page?" You could debate for a week. Or you could put a 30-second cache on it behind a feature flag, watch the metrics, and have data in 2 days. Pick the second one.

### 19.5 The "I'd appreciate a sanity check" move

Use sparingly, but powerfully. When you've made a non-obvious call:

> "Working on [thing]. I made a judgment call to [decision] because [reasoning]. I'd appreciate a 5-min sanity check — does that match how you'd approach it?"

You're not asking permission. You're inviting correction. Seniors love this.

---

## 20. Writing PRs Senior Engineers Enjoy Reviewing

Good PRs get reviewed in 10 minutes and merged the same day. Bad PRs sit for 3 days, accumulate 40 comments, and breed resentment. The difference is mostly **respect for the reviewer's cognitive load**.

### 20.1 The reviewer's experience

The reviewer opens your PR with: limited time, no context, multiple PRs to look at. Every choice you make either *adds* or *subtracts* from their effort.

### 20.2 Size matters most

| Lines changed | Review experience |
|---|---|
| < 100 | Reviewed quickly, well |
| 100–300 | Manageable |
| 300–600 | Painful; many things missed |
| > 600 | Reviewer rubber-stamps or rejects entirely |

**Aim for < 300 lines.** If your work is bigger, split it: scaffolding PR → behaviour PR → cleanup PR. Use feature flags or unused code to ship in pieces.

### 20.3 PR description template

```markdown
## Why
[The problem in 2–3 sentences. Link the ticket but don't make the reviewer click.]

## What
[The change in 2–3 sentences. NOT a line-by-line description — they can see the diff.]

## How
[Any non-obvious design decisions. "I considered X but chose Y because Z."]

## Testing
- [ ] Unit tests added for [logic]
- [ ] Integration test for the [flow]
- [ ] Manually tested: [steps]

## Risk / rollout
- Backward compatible: yes / no
- Migration: none / runs before / runs after deploy
- Feature flag: `esim_idempotency_v2`, default off
- Rollback plan: revert PR; feature flag off

## Screenshots / logs
[Before / after for UI; sample log lines for backend.]
```

### 20.4 Commit hygiene

Within a PR, split commits so they tell a story:
1. `refactor: extract aggregator client interface` (no behaviour change)
2. `feat: add idempotency key to aggregator calls` (the actual feature)
3. `test: integration test for duplicate-call dedup`
4. `chore: update README with idempotency notes`

Reviewer can read commit-by-commit. This is *much* easier than one giant diff.

### 20.5 Self-review before requesting review

Before you click "request review":

- [ ] Re-read your own diff top to bottom in GitHub UI (not your editor). You will catch ~5 things.
- [ ] Run tests once more.
- [ ] Check you didn't leave debug logs, commented code, or TODOs without context.
- [ ] Make sure the PR description is true (you didn't forget to update it after pivoting).
- [ ] Make sure CI is green BEFORE you request review.

### 20.6 Receiving review comments

Rules:
- Respond to every comment, even if just with 👍 or "done in [commit hash]".
- If you disagree, explain why — don't just close the comment.
- If a comment teaches you something, say so. ("Oh interesting, I didn't know about [thing]. Updated.")
- Never argue. Discuss. If a discussion is going > 3 turns in comments, switch to a 5-min call.
- Thank the reviewer when they merge.

---

## 21. Building Engineering Intuition

Intuition isn't magic. It's compressed experience — patterns you've seen enough times that you spot them without thinking. You build it deliberately by noticing patterns and naming them.

### 21.1 Patterns worth naming (the start of your library)

Each of these is a heuristic that will save you 100 times in your career:

| Pattern | What it tells you |
|---|---|
| **Silent catch** (`catch (e) {}`) | A bug waiting. Almost always wrong. |
| **String-typed enum** (`if (status === "active")` with no central definition) | Schema drift coming. Make a type. |
| **Two sources of truth** (same fact stored in two tables) | They'll diverge. Pick one source. |
| **N+1 query** (loop with DB call inside) | Will collapse under load. Batch. |
| **No idempotency on a write** | Retries will double-write. |
| **No timeout on an HTTP call** | Hangs forever; takes down your service. |
| **Cache without invalidation** | Staleness bugs. Always pair. |
| **Boolean flag growing into a state** (`isActive`, `isPending`, `isCancelled` as separate flags) | Promote to an enum / status field. |
| **Comments explaining what** (vs. why) | The comment is documenting confusing code; either rewrite or document why. |
| **Test that mocks the thing under test** | Tests pass, code is broken. |
| **"Should never happen"** | Will happen. Log it loudly. |
| **Migration without backfill** | Old rows have NULL. Plan for it. |

When you see one in code, write it in your notes. Over months, your list becomes your taste.

### 21.2 Fragility detection — the "what could go wrong" mode

Train yourself to read code with the question: *what's the failure mode here?* Run this mode for 10 minutes a day on a random file in your codebase. Examples:

```ts
// Original
const profile = await aggregator.getProfile(iccid);
return profile.activationCode;

// What could go wrong?
// - getProfile throws: caller hits a 500 with no helpful message
// - getProfile returns null: TypeError on .activationCode
// - getProfile times out: request hangs (does the client even have a timeout?)
// - profile exists but activationCode is null (different aggregator behaviour for pending profiles)
// - iccid is malformed: aggregator returns 400, we surface that or a generic error?
```

You don't have to fix all of these. You just have to *see* them. Once you see them, fixing is mechanical.

### 21.3 Taste development

Taste is preferences with reasons. To develop it:

1. **Read code by engineers you respect.** Open-source projects, internal seniors. Notice what's consistent.
2. **Re-read your own code from 3 months ago.** Cringe. That's progress.
3. **Write opinions and have them challenged.** Even if you're wrong. Updating beats not having an opinion.
4. **Notice when code feels wrong before you can articulate why.** Then sit with it until you can articulate.

Taste isn't memorising rules. It's the ability to *recognise good and bad* and explain it.

---

## 22. Surviving Meetings as an Introvert

Extends Part I §2.8. The tactics are sharper here.

### 22.1 Pre-meeting (your superpower)

Introverts win meetings by **arriving over-prepared**. The night before or 30 min before:

1. Read the agenda. If no agenda, ask the organiser for one. (Polite, helpful, normal.)
2. For each agenda item, write your one-sentence position. Even if you're unsure, write "I'm not sure but I lean X because Y."
3. Prepare 2 questions per agenda item.
4. Identify the ONE thing you want to say. Write it. Practice it once aloud.

You enter the meeting with a 1-page note. Extroverts wing it. You don't have to.

### 22.2 During the meeting

- **Take notes.** Visible note-taking signals engagement and gives you something to do with your hands. (And the notes are useful.)
- **Speak in the first 10 minutes.** Even just "Quick clarifying question — when you say X, do you mean Y?" After you've spoken once, speaking again is easier.
- **Use the chat.** Drop links, write your point in chat if you can't get airtime verbally. Equally valid.
- **Don't compete to interject.** Wait for the natural pause (there's always one in 5 min). Say "Can I jump in on the previous point?" — works almost every time.
- **Park what you can't say.** Open a notes doc; type the thought; raise it after the meeting in async.

### 22.3 The async follow-up move

After the meeting, message the relevant person:

> "Following up on [topic] from the standup — I didn't get a chance to say it, but I think we should also consider [point]. Want to think about it before the next sync?"

This is **100% legitimate**. Your contribution is the *idea*, not the delivery medium. Some of the best engineers do most of their thinking async.

### 22.4 When you have to present

- Write a script. Don't memorise it; outline it. 3–5 bullets per minute.
- Practice once, alone, out loud. (Not in your head. Out loud.)
- Slow down by 20%. Introverts speed up when nervous. Slow is clearer.
- Plant a friendly face in the audience. Look at them when you lose the room.
- Have one anticipated question + answer ready. ("If asked X, I'll say Y.")

### 22.5 Recovery time is real

After a high-load meeting (skip-level, demo, conflict), block 30 min after for solo work. Don't schedule back-to-back. Your output 30 min later is 2x better with the recovery slot.

---

## 23. Turning This Internship Into Future Leverage

The internship ends in 12 weeks. The career runs 40 years. What you do *during* matters less than what you *take away*.

### 23.1 Document everything (for yourself)

Throughout the internship, maintain:

- **Brag doc.** Every PR, every metric you moved, every fire you helped put out. Not for ego — for the next 1:1, the return-offer convo, the next 5 interviews. Write it as it happens; you'll forget by week 12.
- **Story bank.** STAR-format stories: Situation, Task, Action, Result. Aim for 8–10 by end of internship. These power every behavioural interview from now on.
- **Tech-learned log.** Everything you can now do that you couldn't before. (Useful for your resume + LinkedIn + self-confidence.)

### 23.2 The return-offer math

ShopBack will decide your return offer based on (in roughly this order):
1. **Did you ship?** (Tangible PRs in production.)
2. **Did your TL/EM want to work with you again?** (Reputation, communication, attitude.)
3. **Did you grow?** (Are you a much better engineer in week 12 than week 1?)
4. **Did you fit the team?** (Politics, culture; usually a low bar.)

Optimise in that order. **Shipping matters most.** A great attitude with no PRs doesn't get an offer. Average PRs with great attitude do.

### 23.3 Asking for the return offer

In week 9 or 10, in 1:1 with EM:

> "I'm really enjoying the team and I'd love to come back full-time after I graduate in [year]. What would I need to do in the remaining weeks to make that conversation easy?"

You're (a) signalling interest (some interns hide it), (b) asking for explicit criteria, (c) giving them time to advocate internally.

### 23.4 Network maintenance after you leave

The internship ends. The network doesn't have to.

- **LinkedIn-connect everyone you worked closely with**, with a personal note: "Thanks for the mentorship on [thing]. Hope we cross paths again."
- **Quarterly nudge** with the 3–4 people who mattered most: short note, no ask, just "saw [thing] and thought of our convo about [topic]."
- **Ask for ONE recommendation** (LinkedIn) from your TL when you leave. They're warm; do it now, not in 2 years.

### 23.5 The interview-leverage move

Two years from now, when you're interviewing at Stripe or Meta or whoever, you'll get asked: "Tell me about a project you're proud of." Pick the **career-acceleration ticket** from §12.3. By then it will be a 30-second pitch:

> "At ShopBack I owned the migration of webhook handling to typed Zod schemas. Before: ~5% of webhooks were silently dropped because of schema drift. I added typed validation, alerting on unknown events, and a backfill for stuck orders. After: zero dropped events for 6 months, two production bugs prevented, and the pattern was adopted across three other handlers. The hardest part was [interesting bit]."

That's the story. Build it now, on purpose.

---

## 24. Intern Failure Modes and Anti-Patterns

Each of these has killed a return offer. Each is *easy* to avoid if you know it's a trap.

### 24.1 The list

| # | Anti-pattern | Why it happens | Why it hurts | What strong interns do |
|---|---|---|---|---|
| 1 | **Stealth struggling** | Fear of looking dumb | TL finds out at week 6 you've been stuck for 3 weeks. Lost weeks = no return offer. | Surface struggles weekly; ask within 90 min when blocked. |
| 2 | **Scope creep without telling anyone** | "While I'm in this file…" | PR balloons; reviewers can't review; merge slips. | Open separate PR for each unrelated change. |
| 3 | **Overconfidence in week 1** | Imposter overcorrection | Promise too much; miss; lose credibility. | Under-promise then over-deliver for the first 3 weeks. |
| 4 | **Underconfidence in week 8** | Hit the wall (Part I §7.2) | Stop volunteering; stop shipping; coast. | Recognise the wall as expected; push through. |
| 5 | **Treating PRs like homework** | School mindset | Submit-and-wait; no monitoring; no learning from feedback. | Watch the PR; respond fast; learn from comments. |
| 6 | **Performing busyness** | Looking productive > being productive | Lots of typing, low output. | Track outcomes, not hours. |
| 7 | **Hoarding context** | "If I'm the only one who knows X, I'm valuable." | Bus factor of 1 = team can't promote you. | Document; teach others; raise team competence. |
| 8 | **Avoiding feedback** | Fear of criticism | No growth. | Ask for feedback explicitly: "What's one thing I could do better?" |
| 9 | **Defending your code in review** | Ego | Reviewer gives up; merges with issues. | Treat reviews as gifts; thank, then act. |
| 10 | **Skipping tests "to save time"** | Short-term thinking | Bug in prod week 5. | Tests save time within the same PR cycle. |
| 11 | **Cargo-culting** | Copy without understanding | Bugs you can't explain. | Always understand *why* before copying a pattern. |
| 12 | **Conflating activity with progress** | Comfort in motion | 80 hours, 0 shipped. | One PR shipped > five PRs in-progress. |
| 13 | **Not reading the README / docs** | Skipped because boring | Re-asks questions doc'd in 2019. | First action in a new area: search docs + Slack. |
| 14 | **Ignoring non-technical signals** | Tunnel vision on code | Misses that PM is anxious / team is rushing for a launch. | Notice context; adjust pace and communication. |
| 15 | **Late questions** | "I'll figure it out by EOD" → still not figured out next day | Whole day wasted. | 30/90 rule. |
| 16 | **Saying yes to everything** | Eager to please | Overcommit; miss everything. | "Yes, and which of A/B/C should I deprioritise?" |
| 17 | **Vague status updates** | "Made progress" | Manager has no signal; can't help; can't advocate. | Specific updates: what shipped, what's next, what's blocked. |
| 18 | **Skipping retros / 1:1s "to code"** | Coding feels more productive | Misses the meta-information that compounds. | Treat 1:1s as the most important meeting of the week. |
| 19 | **Not testing in staging / dev** | "It worked on my machine" | Prod incident with your name on it. | Always exercise the deploy path before merging anything risky. |
| 20 | **Leaving on the last day with nothing documented** | Out of energy | Team loses everything you learned. | Spend last week writing handoff docs. Future-you wants this too. |

Print this. Tape it to your monitor. Re-read every 2 weeks.

---

## 25. META: How Strong Engineers *Think*

Everything in this document is tactics. This section is the *operating system underneath the tactics*. If you internalise even half of it, you'll be in the top 10% of engineers anywhere.

### 25.1 They prioritise ruthlessly

Strong engineers know: **you cannot do everything, so the only question is what to drop.** Their default move when facing a list is to ask "which 20% of this gets 80% of the value, and what happens if I just skip the rest?"

For an intern: when you have 4 tasks and 1 day, **don't try to do all 4 in parallel slowly**. Pick the highest-value one. Finish it. Then the next. Throughput matters more than activity.

### 25.2 They reduce complexity, not display it

Junior instinct: prove competence by handling complexity. Senior instinct: **redesign so the complexity goes away.**

If your solution requires 5 nested try/catches, the question isn't "how do I get the try/catches right." It's "why is the control flow this complicated, and how do I make it linear?" Complexity is a signal of unsolved-design, not of difficulty conquered.

> **The best code is the code you didn't write.**

### 25.3 They reason from invariants, not from cases

Weak reasoning: "What if the user does X? What if the network does Y? What if two requests…?" — endless cases, paranoid checks.

Strong reasoning: **identify the invariants you want to hold** ("an order is paid OR refunded, never both"; "every charged order has an entry in `payments`"). Then design so the invariants are *structurally* preserved (DB constraint, transaction, type system), not maintained by vigilance.

The fewer things you have to remember, the fewer bugs you write.

### 25.4 They distinguish reversible from irreversible

This single mental model changes how you operate. **For reversible decisions, move fast and learn.** (Code style, file location, naming, internal API shape.) **For irreversible decisions, slow down and ask for help.** (Database schema, public API, data deletion, security boundaries, anything with money.)

Most interns slow down on everything (because everything feels scary). Seniors slow down on the right 10%.

### 25.5 They stay calm in confusion

When something doesn't make sense — a test fails for no reason, a metric spikes, a service starts returning the wrong data — the senior reaction is **curiosity**, not panic. "Interesting. What's the system actually doing? Let me find out."

Panic narrows your search. Calm widens it. You will not understand the world until you can sit with not-understanding without flinching.

> **Confusion is just unfinished investigation.**

### 25.6 They balance speed vs. correctness contextually

There is no universal answer to "should I ship fast or be careful." It depends on:
- **Blast radius** (one user vs. all users vs. payments?)
- **Reversibility** (revert vs. data corruption?)
- **Visibility** (internal tool vs. customer-facing?)
- **Learning value** (prototype vs. production?)

A prototype for a hackathon should be fast and messy. A migration on `payments` table should be slow and paranoid. Same engineer, different mode. **Knowing which mode you're in** is the meta-skill.

### 25.7 They separate signal from noise

Production is noisy. There are always warnings, slow queries, occasional errors. Strong engineers have a sense of **what's normal noise vs. what's a real signal**. They calibrate this by:

- Watching dashboards for a few weeks before they intervene.
- Asking "is this new, or has it always been like this?"
- Comparing absolute numbers, not just relative ("error rate doubled" — from 0.001% to 0.002%, who cares).
- Distrusting any metric they haven't personally validated.

As an intern: every time you see a "scary" number, ask a senior "is this normal?" before reacting. You're calibrating your noise filter.

### 25.8 They trade short-term pain for long-term leverage

Writing tests costs 30 min now, saves 4 hours next month. Writing a doc costs 1 hour now, saves 10 hours of repeated questions. Refactoring a confusing function costs 2 hours now, saves the next 5 people 1 hour each.

Strong engineers **default to investments that compound**, even when they could "just ship" without them. They do this because they've been burned enough to know the next-month cost is real.

### 25.9 They have opinions, lightly held

They take positions ("I think we should use Postgres for this, not Dynamo, because [reasons]"). They update when shown new information ("Oh, you've already tried Postgres and hit the partitioning issue? Then yes, Dynamo makes more sense"). They don't conflate their identity with their position.

The combination is: **confident in reasoning, humble about conclusions.**

### 25.10 They know what they don't know

Strong engineers can say "I don't know" easily — and they can be **specific about what they don't know**. Not "I don't know anything about databases," but "I haven't used Postgres logical replication; I'd need to read up before designing this."

That specificity makes them trustworthy. People know exactly where they can rely on you and where they can't.

### 25.11 They optimise for the next reader, not for themselves

Code will be read 10x more than it's written. The reader is usually a future-you with no context, or a stressed colleague at 2am during an incident. **Strong engineers write for that reader.**

Concretely: clearer names over clever ones; flatter control flow over fancy; explicit over implicit; one obvious way over three subtle ones; comments for *why*, not *what*.

### 25.12 They protect their attention

Engineering is a deep-work activity. Strong engineers treat their focus time as **sacred**. They batch Slack. They turn off notifications during code-time. They block hours on the calendar. They say no to non-essential meetings. They take real lunch breaks.

This isn't lazy. Sustainable depth produces 10x the output of constant shallow availability. As an intern: notice how your TL works. Copy the patterns.

### 25.13 They are kind, because they know they're not special

The best engineers you'll meet are usually generous with their time and patient with juniors. Not because they're saints — because they were juniors not long ago, they remember someone helping them, and they know that the engineer asking the dumb question today will be their tech lead in 5 years.

**Pay it forward early.** Help the intern who joins after you. Document the gotcha you hit. Answer the noob question in #help-channel. This is how the culture you want gets built — by you.

### 25.14 They keep their why

Engineering can become a grind: tickets, PRs, standups, on-call. Strong engineers, over a long career, **remember why they do this**. They love solving puzzles. They love that something they built helps a person. They love understanding how things work.

When you lose the why, the work becomes joyless and the quality drops. When you keep it, even the boring tickets have a thread of curiosity in them. Re-find your why every few months. It's the most important maintenance you do.

---

## Final Words for Part II

You now have:
- Tactics for the first day, week, and month (Part I).
- Frameworks for reading codebases, reading PRs, writing PRs, debugging, asking questions, picking tickets, owning work, being seen, and not failing (Part II §9–24).
- An operating-system view of how strong engineers think (Part II §25).

**This document is too long to read in one sitting.** That's fine. Read Parts I and II once before Day 1. Then keep this file open. Re-read **one section per week** during the internship — whichever matches the situation you're in. The repetition is where the value comes from.

You're better prepared than 95% of interns. The remaining 5% is showing up and doing the work. Twelve weeks is short. Make them count.

Go build something. Go ship.

---

# Part III — Day 1 Reality Update (Onboarding, 2 June 2026)

You now have actual facts on the ground. Re-baseline the strategy. Most of Parts I–II still applies, but the **priorities shift** because:

1. **Conversion rate is near zero.** Other interns confirm this. Treat it as the base rate.
2. **Pay is ~$100k/yr** for the FT role (good comp for SG new-grad SWE, but only matters if conversion happens).
3. **Team is tiny:** 1 EM (who is also TL), 2 seniors you haven't met, 3 interns (one offboarding this month). That's 6 people total including you.
4. **Async-first culture:** no daily standup; weekly standup + chat updates; weekly 1:1 with EM/TL.
5. **Team:** Voucher & Partnership. **Your scope:** eSIM + voucher products.

Everything below is the recalibration.

## 26. Recalibrating the Goal Function

If conversion is ~0, then **optimising for the return offer is optimising for a lottery ticket.** The return offer is still nice if it happens, but it cannot be the primary goal — your expected value is too low.

The replacement goal function, in priority order:

1. **Portfolio.** Ship 2–3 production-quality things you can talk about for the next 5 years of interviews. (§12.3 career-acceleration ticket — now even more important.)
2. **References.** Get 2 strong references: the EM, and at least one of the senior engineers. A great reference letter from a respected SG engineer compounds for every future application.
3. **Skill compounding.** Twelve weeks of real Next.js + Postgres + production work, done deliberately, is worth ~6 months of side-project learning.
4. **Network density.** Six people, deep relationships. In 3 years one of them moves to Stripe, GovTech, ByteDance, a YC startup — and you have a referral.
5. **Domain knowledge.** eSIM + voucher/partnership/affiliate is a *very* specific niche. Owning it makes you stand out in any consumer/fintech recruiting funnel.
6. **Return offer.** Nice if it happens. Don't bet on it. Don't act bitter if it doesn't.

The mindset shift is liberating: **you don't need to please anyone.** You need to learn, ship, and leave a trail. Pressure off. Curiosity on.

## 27. Tiny-Team Dynamics (1 EM + 2 seniors + 3 interns)

A 6-person team is fundamentally different from a 20-person team. The implications:

| Reality | What it means for you |
|---|---|
| **You cannot hide.** Every PR is seen. Every Slack message is read. Every week your EM knows exactly what you did. | Quality of output > quantity of activity. One thoughtful PR per week beats 5 sloppy ones. |
| **You cannot rotate mentors.** It's the same 3 people for 12 weeks. | Burn ZERO bridges. Even one bad interaction is 1/3 of your senior relationships. |
| **Seniors are spread thin.** With only 2 seniors covering 3 interns + their own work, their attention is the scarcest resource. | Be a low-cost intern: ask high-quality questions, batch, don't interrupt for trivia. |
| **EM = TL.** Your 1:1 is also your tech review. There's no separation of "career talk" and "code talk." | Come to 1:1s prepared on BOTH axes (see §29). |
| **3 interns** — comparison is inevitable, even if no one says it. | Don't compete with peers; compete with your past self. But know that you're being benchmarked. |
| **One intern offboarding in June.** | This is a *gift*. See §28. |

### 27.1 First-day moves with each person

| Person | First-day action |
|---|---|
| **EM/TL** | Listen. Take notes. Ask: "How do you prefer I update you between 1:1s — chat thread, async stand-up post, end-of-day summary?" and "What does a strong intern look like on this team?" |
| **Senior 1 (haven't met)** | Intro DM today: "Hi [name], I'm Hong Minh, new intern on the team. Looking forward to working with you. Would love a 15-min coffee chat this week or next if you have time — no agenda, just want to get to know the team." |
| **Senior 2 (haven't met)** | Same template. Stagger the requests (don't both on the same day). |
| **Intern leaving in June** | **Today or tomorrow** — ask for 30 min: "I'd love a brain-dump from you before you leave. What do you wish someone had told you on Day 1? What gotchas have you hit? Who do I go to for what?" This is the single highest-value conversation of your first month. |
| **Other 2 interns** | Casual: lunch, coffee, Slack chit-chat. These are peers, not competition. They'll see things your seniors won't share. |

## 28. The Departing-Intern Brain Dump (do this in week 1)

The intern leaving in June has been you, ~3 months ago. They've already paid the cost of every gotcha you're about to hit. They have no incentive to hide anything. **Get the download before they leave.**

Ask for 30–45 min. Bring this question list:

- What's the codebase actually like? What folder/service is a swamp? Where's the clean part?
- Who do I go to for: domain questions? infra/deploy? code review? urgent prod?
- What's the EM's communication style? What gets them excited? What annoys them?
- What's the unwritten culture? When do people log on/off? Is Slack-after-hours expected?
- Which seniors are best to learn from, and how do you approach each?
- What tickets / projects did you wish you'd picked? Which ones did you regret?
- What's broken about the dev environment? What's the workaround?
- Where are the docs that aren't obvious? (Internal Notion pages, old design docs, runbooks.)
- What stupid mistake did you make that I should not repeat?
- What's the realistic conversion picture you saw — did anyone get an offer? Why or why not?
- If you were starting over, what would you do differently in your first 4 weeks?

Take notes. Save in `notes/departing-intern-handoff.md`. Re-read every week for the first month. **This conversation alone can compress your ramp from 6 weeks to 2.**

If they're willing, get their personal contact (LinkedIn at minimum). They become alum #1 in your network.

## 29. The Weekly 1:1 Is the Whole Game

In an async-first culture with weekly 1:1s, your relationship with the EM/TL lives or dies in **48 minutes per month** (4 × ~12 min). You must arrive prepared every single time.

### 29.1 1:1 prep template (write this 30 min before every 1:1)

```markdown
## 1:1 with [EM] — [date]

### Shipped since last 1:1
- [PR #X] — short description, link

### In progress
- [Ticket Y] — status, expected completion, any concerns

### Blocked / need decisions from you
- [item] — context, options, my lean

### Things I'm thinking about (lower priority)
- Architectural question / domain confusion / process suggestion

### Asks
- Feedback on [PR/approach/communication]
- Time to discuss [topic]
- Permission to try [thing]

### My questions for you
- [1–2 questions max]
```

Send this in chat **before the meeting** (even 10 min before). They glance at it; the meeting becomes 80% productive instead of 80% catch-up. This is the single behaviour that will most impress your EM.

### 29.2 What to ask in your FIRST 1:1 (this week)

1. "How do you measure a successful internship for you and the team?" *(Get the success criteria explicitly.)*
2. "What's your preferred way to be updated between 1:1s — chat thread, async standup post, end-of-day summary, only-when-blocked?"
3. "How direct do you want feedback to be? I'd rather you be very blunt with me."
4. "Are there 1–2 things the previous intern did that you'd want me to repeat or avoid?"
5. "What's the most useful thing I could ship in the first 4 weeks?"

Take notes during. Send a short recap in chat after: *"Thanks for the chat. To confirm: you'd like weekly standup post + ad-hoc when blocked; success looks like X and Y; first focus area is Z. I'll come back next week with a concrete plan."* This recap is 90 seconds of your time and is *enormous* signal of competence.

### 29.3 What to ask in your second 1:1 (next week)

- Walk them through your 4-week plan. Get them to push back / re-prioritise.
- Ask "what does the team's roadmap look like for Q3? Where can I contribute?"
- Ask for one piece of feedback on your first week.

## 30. Async-First Tactics (chat is the office)

No daily standup means **chat is where your reputation is built**. Every message is a brick in the wall.

### 30.1 Chat hygiene

- **Be on Slack during work hours.** Not performatively, but reliably. Respond within ~30 min on average.
- **Use threads.** A team channel with no threading becomes unreadable. Set the example.
- **Post your own status proactively** even if not required. Once a day, in your DM with EM or a personal channel: "Started on X this morning. Found Y. Will likely push a PR by EOD tomorrow." Tiny effort, massive signal.
- **Don't ghost.** If you're going AFK for >2 hours (lunch, gym, errands), say so. "AFK 1–2pm, back after." Builds trust that you're not slacking.
- **Use 👀 / ✅ reacts.** When someone @s you, react with 👀 ("I see you, working on it") and ✅ ("done"). Reduces "did they see my message?" anxiety for the sender.

### 30.2 Weekly standup post template

Since standup is weekly + written, the post is your **most-read artifact of the week**. Don't phone it in.

```markdown
**Hong Minh — Week N**

🚢 Shipped
- [PR #X] voucher-redemption: handle duplicate redeem attempts (merged Wed)
- [PR #Y] eSIM aggregator client: add request-id logging (merged Fri)

🛠 In progress
- [TICKET-123] add idempotency to voucher webhook — design doc draft up, will share Mon
- Pairing with @senior1 on the aggregator timeout investigation (~30%)

🧠 Learned
- How our voucher attribution joins to orders (notes in #team-wiki)
- Why we use SERIALIZABLE on the redemption transaction (rabbit hole, worth it)

🤔 Asks
- Need 10 min from @em this week to align on the idempotency design before I build
- Would love a code-review pairing session with one of the seniors next week

⛔ Blockers
- None
```

Format consistency matters. Use the same emojis / sections every week. People skim; your structure makes you skimmable.

### 30.3 The async-meeting-replacement

You won't have daily face-time. Replace it deliberately with **micro-touches**:
- Drop a "TIL" in team channel once or twice a week ("TIL Postgres has `INSERT ... ON CONFLICT DO UPDATE` — used it in PR #X to make voucher upsert idempotent.")
- React to others' messages with thoughtful emojis (not just 👍).
- Drop a useful link occasionally ("This blog post on idempotency keys is good, especially section 3 — relevant to what we're doing on vouchers.")

These cost nothing, signal engagement, and make you a member of the team rather than a ghost in the system.

## 31. The Voucher & Partnership Domain (your actual job)

Quick orientation on what your team likely owns. Verify with your EM in week 1.

### 31.1 Voucher mental model

A voucher = a string code (e.g., `WELCOME20`) that, when redeemed at checkout, **mutates an order** in some way: price discount, cashback boost, free item, free eSIM data, etc. Core questions to learn:

- **Lifecycle:** issued → distributed → redeemed → settled. Where in the DB does each step live?
- **Validity rules:** date range, max redemptions, per-user limits, product/region restrictions, stacking rules with other vouchers/promos.
- **Attribution:** if a voucher came from Partner X's campaign, how is the redemption attributed back to them for cost-sharing / commission?
- **Fraud:** what stops a user from generating / sharing / mass-redeeming codes? (Rate limits, single-use, user binding, signature checks.)
- **Reconciliation:** at end-of-month, how does finance reconcile voucher-related liabilities?

### 31.2 Partnership mental model

A partner is an external company (e.g., a telco for eSIM, a brand for cashback) that ShopBack has a commercial contract with. Core questions:

- **Onboarding flow:** how does a new partner get into the system? Manual config or self-serve?
- **Integration:** REST API? Webhook? Daily file dump? All of the above?
- **Commercials:** revenue share? CPA? CPC? Hybrid? Where in the code does this live?
- **SLA:** what uptime do we promise? What do they promise us?

### 31.3 eSIM specifics (re-applying Part I §1.1)

For voucher × eSIM intersection, learn:
- How does a voucher discount apply to an eSIM purchase specifically? (Bundled? Just the data plan?)
- Is the voucher applied before or after the aggregator call? (Affects refunds.)
- What happens if the aggregator fails after we've consumed the voucher? (Refund the voucher? Re-credit?)

### 31.4 Week-1 learning targets

By end of week 1, you should be able to draw:
- The voucher redemption flow end-to-end (UI → API → DB → settlement).
- The eSIM purchase flow with voucher applied.
- The data model: which tables are vouchers, voucher_codes, redemptions, attributions, settlements.

Pick this as your Day 3–5 "one-flow-deep" target from §9.4. The eSIM × voucher intersection is also where your career-acceleration ticket (§12.3) likely lives — there's almost certainly a known pain point at that boundary your EM would love an intern to own.

## 32. 12-Week Plan, Recalibrated

Given the new context, here's the rough shape:

| Weeks | Focus | Deliverable |
|---|---|---|
| **1** | Onboarding. Departing-intern brain dump. Intro 1:1s with both seniors. Local env running. First trivial PR. | Working dev env. Notes doc started. 1 PR merged. |
| **2** | One-flow-deep on voucher redemption. Second flow on eSIM purchase. First real ticket (small bug fix). | Diagram of both flows. 1–2 PRs merged. |
| **3** | Second ticket (small feature). Start identifying career-acceleration ticket candidates. | Pitch 2–3 candidate projects to EM in 1:1. |
| **4** | Begin career-acceleration project: design doc draft. Continue small tickets in parallel. | Design doc shared with EM + at least 1 senior. |
| **5–6** | Build career-acceleration project. | First slices merged behind flag. |
| **7–8** | Continue + first measurable result. | Metrics showing improvement. |
| **9** | Polish + write up. Ask EM about return-offer criteria (even if you expect no). | Project fully shipped. Brag doc up to date. |
| **10–11** | Second medium project OR deep-dive into a sub-area. | Second body of work. |
| **12** | Handoff documentation. Final demo / write-up. Get LinkedIn recommendations. References secured. | Handoff doc. 2 reference commitments. |

## 33. The Conversion Question (handled honestly)

You will be tempted to either: (a) pretend conversion doesn't matter, or (b) obsess over it. Neither is right.

**The honest position:** play the game well, ask for the offer in week 9 (§23.3), and accept the outcome without bitterness. If conversion happens, great. If not, you've already won — see §26. You walk out with portfolio, references, skills, and a network. That's worth more than the offer anyway, because it's *portable*.

**One concrete behaviour:** in week 9 1:1, ask the EM directly: *"I'd love to come back full-time. Realistically, what's the team's headcount situation, and what would I need to do in the remaining weeks?"* You're asking for **information** and **criteria**, not begging. If the answer is "headcount is frozen, nothing you do matters" — you've saved yourself two months of false hope and can pivot effort to references / portfolio polish. If the answer is "show X and Y," you have a concrete target. Either way, knowing > guessing.

## 34. Today's Concrete TODO (onboarding day)

Tape this to your monitor for today:

- [ ] Get laptop set up, accounts provisioned, 2FA on everything.
- [ ] Find the 3 most important channels and join them.
- [ ] Create `notes/` folder; create `notes/daily/2026-06-02.md` and start writing.
- [ ] Get the repo cloned and the app running locally (or at least started — finish tomorrow if blocked).
- [ ] Intro DM to both seniors (template in §27.1).
- [ ] Ask the departing intern for 30 min this week (§28).
- [ ] In your first 1:1 (this week), use §29.2 question set.
- [ ] Write your first daily journal entry tonight: what you're afraid of, what you're excited about, what success looks like in 12 weeks.
- [ ] **Breathe.** It's day 1. You're allowed to be confused. Take notes; don't pretend.

You're now better prepared than every other intern joining today. The plan is on paper. The relationships, the projects, the skills — those happen one day at a time, starting now.

Go.
