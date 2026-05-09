# Conventions

These are the project-wide rules for working in this repo. They exist so future-you (and any collaborator) doesn't have to argue with past-you. Update this file via PR — not unilaterally.

## Branching
- **Trunk-based.** `main` is always deployable.
- All work happens on **short-lived** branches off `main`:
  - `feat/<topic>` — new functionality
  - `fix/<topic>` — bug fixes
  - `chore/<topic>` — tooling, deps, refactors with no behavior change
  - `docs/<topic>` — documentation only
- Branches should live **< 3 days** before merging. If it's bigger than that, split it.
- **Squash-merge** into `main`. No merge commits, no rebase-merges. The squashed commit message follows the Conventional Commits rule below.
- Delete the branch immediately after merge.

## Commit messages — Conventional Commits
Format: `<type>: <imperative one-liner>`

Allowed types:
- `feat:`     — new user-visible functionality
- `fix:`      — bug fix
- `chore:`    — build, deps, repo plumbing
- `docs:`     — documentation only
- `refactor:` — code change that neither fixes a bug nor adds a feature
- `test:`     — adding or fixing tests
- `perf:`     — performance improvement

Rules:
- One sentence, **imperative mood** ("add X", not "added X" / "adds X").
- Lowercase after the colon. No trailing period.
- ≤ 72 characters for the subject line.
- Body (optional, separated by blank line) explains *why*, not *what*.
- Breaking changes: append `!` after the type and add a `BREAKING CHANGE:` footer, e.g. `feat!: drop python 3.11 support`.

Examples:
- `feat: add SMA-ATR strategy with paper-only execution guard`
- `fix: prevent duplicate order submission on websocket reconnect`
- `chore: bump alpaca-py to 0.30.0`

## Versioning & releases
- Semantic Versioning: tags are `vMAJOR.MINOR.PATCH` (e.g. `v0.3.1`).
  - **MAJOR** — breaking change to public API, CLI, or config schema.
  - **MINOR** — backwards-compatible feature addition.
  - **PATCH** — backwards-compatible bug fix.
- Pre-1.0: minor bumps may break things; document the break in `CHANGELOG.md`.
- `CHANGELOG.md` is updated **in the same PR** as the change, under an `## [Unreleased]` heading. On release, that heading is renamed to the new version + date.
- Release cut: tag `main` with `git tag -a vX.Y.Z -m "..."`, push the tag, GitHub Actions handles the rest.

## Python style
- Formatter: **`black`** (line length **100**).
- Linter: **`ruff`** (rules configured in `pyproject.toml`); ruff also runs auto-fix.
- Imports: managed by ruff (isort rules); no manual reordering.
- Type hints: **required on every function signature and class attribute**. CI runs **`mypy --strict`** — no `# type: ignore` without a comment explaining why.
- Docstrings: Google style, but only on public modules / classes / functions. Private helpers (`_foo`) don't need them.
- No `print()` in library code — use the `logging` module. `print()` is allowed in `scripts/` and notebooks.

## TypeScript / Frontend style
- Formatter: **Prettier** (defaults except `printWidth: 100`).
- Linter: **ESLint** with `@typescript-eslint/recommended-type-checked`.
- `tsconfig.json` runs in **strict mode** (`"strict": true`, `"noUncheckedIndexedAccess": true`).
- No `any` without an `// eslint-disable-next-line` + reason comment.
- React components: function components only, hooks for state. No class components.

## Secrets
- **Never** commit secrets, API keys, tokens, or `.env` files. Ever.
- `.env` and `.env.*` are gitignored; `.env.example` (with placeholder values) **is** committed and is the source of truth for which variables exist.
- `detect-secrets` runs in **pre-commit** and in CI. A failing scan blocks the commit / PR.
- If a secret leaks: rotate it **first**, then rewrite history (`git filter-repo`), then force-push. Notify the team in the same hour.

## Tests
- Every PR **adds or modifies at least one test**, OR the PR description has a `### Why no test` section explaining why (e.g. "pure rename", "doc only", "infra-only change validated by deploy").
- Test layout mirrors source: code in `core/risk/limits.py` is tested in `tests/unit/risk/test_limits.py`.
- Test types and where they live:
  - `tests/unit/`        — fast, no I/O, no network. Must run in < 1s each.
  - `tests/property/`    — Hypothesis-based property tests for invariants.
  - `tests/integration/` — touches Postgres / Redis / Docker. Marked `@pytest.mark.integration`.
  - `tests/safety/`      — paper-only guards, kill switches, "must not call live endpoint" assertions.
  - `tests/regression/`  — one test per past production bug, named `test_regression_<issue>_<short>.py`.
- CI must be green before merge. No exceptions.

## Pull requests
- Title follows Conventional Commits (it becomes the squash-merge commit).
- Description must include: **What**, **Why**, **How tested**, and (if user-facing) a screenshot / log snippet.
- At least **one approval** required on `main`. Self-merge of trivial chores is OK only if you have no reviewers available *and* CI is green.
- Don't merge your own PR if a reviewer requested changes that you haven't addressed.

## Code review
- Be kind, be specific. Point at lines; suggest concrete diffs.
- Block on: correctness, safety (esp. trading guards), tests, security. Don't block on style — the linters do that.
- Approve fast. A 24-hour-old PR is a stale PR.
