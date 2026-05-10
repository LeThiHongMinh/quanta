# Hands-On Setup Guide — `quanta` Trading System

> **Read this first.** This guide is written so *you* do every step. I have intentionally **not** scaffolded the repo for you — every command you type, every error you debug, every config you tweak is the muscle memory the project is meant to build. When something breaks (it will), resist the urge to copy a solution; read the error, form a hypothesis, test it. That loop is the entire point.
>
> **How to use this doc:** Work top-to-bottom, one section per sitting. At the end of each section there's a **"Definition of Done"** — don't move on until those bullets are objectively true. Each section also has a **"What you should now understand"** list — if any item is still fuzzy, re-do the section.

---

## Table of Contents

0. [Prerequisites & Mental Model](#0-prerequisites--mental-model)
1. [Phase 0 — Tooling on Your Machine](#1-phase-0--tooling-on-your-machine)
2. [Phase 1 — Empty Repo, Conventions, First Commit](#2-phase-1--empty-repo-conventions-first-commit)
3. [Phase 2 — Python Project Skeleton](#3-phase-2--python-project-skeleton)
4. [Phase 3 — Pre-commit & Linters (catch yourself early)](#4-phase-3--pre-commit--linters-catch-yourself-early)
5. [Phase 4 — Alpaca Paper Account & Local `.env`](#5-phase-4--alpaca-paper-account--local-env)
6. [Phase 5 — Docker Compose: Postgres + Redis](#6-phase-5--docker-compose-postgres--redis)
7. [Phase 6 — Database Schema & Migrations (Alembic)](#7-phase-6--database-schema--migrations-alembic)
8. [Phase 7 — Broker Adapter + the 5 Paper-Only Safeguards](#8-phase-7--broker-adapter--the-5-paper-only-safeguards)
9. [Phase 8 — Ingestion Service: First Live Tick](#9-phase-8--ingestion-service-first-live-tick)
10. [Phase 9 — FastAPI Backend Skeleton](#10-phase-9--fastapi-backend-skeleton)
11. [Phase 10 — Frontend Skeleton (Vite + React + TS)](#11-phase-10--frontend-skeleton-vite--react--ts)
12. [Phase 11 — First Strategy: SMA-ATR (Paper Signals End-to-End)](#12-phase-11--first-strategy-sma-atr-paper-signals-end-to-end)
13. [Phase 12 — GitHub Actions CI + the `no_live_endpoints` Guard](#13-phase-12--github-actions-ci--the-no_live_endpoints-guard)
14. [Phase 13 — Deploy to AWS EC2 Free Tier](#14-phase-13--deploy-to-aws-ec2-free-tier)
15. [Phase 14 — Observability (Prometheus + Grafana, local first)](#15-phase-14--observability-prometheus--grafana-local-first)
16. [What Comes After This Guide](#16-what-comes-after-this-guide)
17. [Appendix A — Common Errors and How to Read Them](#17-appendix-a--common-errors-and-how-to-read-them)
18. [Appendix B — A Daily Working Loop](#18-appendix-b--a-daily-working-loop)

---

## 0. Prerequisites & Mental Model

### 0.1 Tools you'll install (one-time, in Phase 0)
- **WSL2 Ubuntu** (you already have this).
- **Python 3.12+** managed by `uv` (fast, modern, replaces pip+venv+pip-tools).
- **Docker Desktop** (with WSL2 backend) — for Postgres, Redis, Grafana.
- **Node.js 20 LTS** managed by `nvm`.
- **Git** + a **GitHub** account (free).
- A **VS Code** extension set: Python, Pylance, Docker, ESLint, Prettier.

### 0.2 Mental model — what you're building, in one paragraph
A long-running Python process listens to Alpaca's WebSocket, dumps every tick into Postgres and Redis, runs strategy code on each tick, asks a synchronous risk engine for permission, and submits paper orders. A FastAPI server reads from those same databases and pushes live state to a React dashboard via WebSocket. Everything runs in Docker Compose locally and on a single EC2 instance in prod. **All trading is on Alpaca Paper** — and your code is structured so that the live endpoint is *unreachable* by construction.

### 0.3 The "discomfort budget"
Expect to spend **30–50% of your time** on environment, networking, and tooling — not algorithms. This is normal and is a major chunk of the skill quant firms hire for. When you get stuck, time-box yourself to **45 minutes** of solo debugging. After that, write down your hypothesis and current state in a comment, then ask for help.

---

## 1. Phase 0 — Tooling on Your Machine

> **Goal:** every command in the rest of this guide just works.

### 1.1 Verify WSL & basics
```bash
uname -a            # should say Linux ... WSL2
lsb_release -a      # should say Ubuntu 22.04 or later
git --version
```

### 1.2 Install `uv` (Python tool manager)
```bash
curl -LsSf https://astral.sh/uv/install.sh | sh
# Re-open shell or:
source $HOME/.local/bin/env
uv --version
```

`uv` will manage Python interpreters, virtualenvs, and dependencies. It is ~10x faster than pip and is what most modern Python projects use in 2026.

### 1.3 Install Python 3.12 via uv
```bash
uv python install 3.12
uv python list
```

### 1.4 Install Docker Desktop (Windows side)
- Download Docker Desktop for Windows.
- In Settings → General, enable **"Use the WSL 2 based engine"**.
- In Settings → Resources → WSL Integration, enable for your Ubuntu distro.
- Restart your WSL shell.
- Verify:
```bash
docker --version
docker compose version
docker run --rm hello-world
```

#### Troubleshooting: `docker: command not found` in WSL
If you see this when running `docker --version`:

```
The command 'docker' could not be found in this WSL 2 distro.
We recommend to activate the WSL integration in Docker Desktop settings.
```

It means Docker Desktop is installed on Windows but is **not exposing its CLI into this Ubuntu distro**. Walk this checklist top-to-bottom and stop when `docker --version` works:

1. **Is Docker Desktop actually running on Windows?**
   - Open the Docker Desktop app on Windows. Wait until the whale icon in the system tray says "Docker Desktop is running" (not "starting").
   - If it won't start, reboot Windows once and try again before touching anything else.

2. **Is the WSL2 engine enabled?**
   - Docker Desktop → Settings → **General** → check **"Use the WSL 2 based engine"**. Apply & Restart.

3. **Is *this* distro toggled on under WSL Integration?**
   - Docker Desktop → Settings → **Resources → WSL Integration**.
   - Confirm **"Enable integration with my default WSL distro"** is on.
   - Under "Enable integration with additional distros", flip the toggle for your Ubuntu distro **on** (the exact name shown in `wsl -l -v` from PowerShell, e.g. `Ubuntu` or `Ubuntu-22.04`).
   - Click **Apply & Restart**.

4. **Restart the WSL distro itself** (the integration only attaches on a fresh shell):
   - Close all WSL terminals.
   - In **Windows PowerShell**: `wsl --shutdown`
   - Open a new Ubuntu terminal and re-test: `docker --version`.

5. **Confirm the distro is WSL2, not WSL1** (Docker Desktop only integrates with v2):
   - In PowerShell: `wsl -l -v`
   - The `VERSION` column for your Ubuntu must be `2`. If it's `1`, convert it: `wsl --set-version <DistroName> 2`.

6. **Check `PATH` inside WSL.** Docker Desktop relies on Windows `PATH` being inherited so its CLI shim is visible:
   ```bash
   echo $PATH | tr ':' '\n' | grep -i docker
   which docker
   ls /usr/bin/docker /mnt/wsl/docker-desktop/cli-tools/usr/bin/docker 2>/dev/null
   ```
   - If nothing prints, Windows `PATH` interop is likely disabled. Check `/etc/wsl.conf` — under `[interop]` make sure `appendWindowsPath = true` (or that the line is absent, which defaults to true). Then `wsl --shutdown` and reopen.

7. **If you previously installed `docker.io` via apt inside WSL**, uninstall it — it conflicts with the Desktop integration:
   ```bash
   sudo apt remove --purge docker docker-engine docker.io containerd runc
   ```
   Then redo step 4.

8. **Last resort:** in Docker Desktop → Settings → **Troubleshoot** → **"Reset to factory defaults"**, then redo steps 2–4.

**Definition of fixed:** `docker --version`, `docker compose version`, and `docker run --rm hello-world` all succeed *inside* the WSL Ubuntu shell (not just PowerShell).

### 1.5 Install Node via nvm
```bash
curl -o- https://raw.githubusercontent.com/nvm-sh/nvm/v0.40.1/install.sh | bash
source ~/.bashrc
nvm install --lts
node --version    # should be v20.x or later
npm --version
```

### 1.6 GitHub setup
- Create a free GitHub account if you don't have one.
- Create a new SSH key: `ssh-keygen -t ed25519 -C "your.email@example.com"`.
- Paste `~/.ssh/id_ed25519.pub` into GitHub → Settings → SSH and GPG keys.
- Configure git:
```bash
git config --global user.name "Hong Minh"
git config --global user.email "your.email@example.com"
git config --global init.defaultBranch main
git config --global pull.rebase true
```

### Definition of Done
- [ ] `uv --version`, `docker run hello-world`, `node --version` all work.
- [ ] `ssh -T git@github.com` says "Hi <username>!".

### What you should now understand
- Why `uv` over `pip + venv` (lockfiles, speed, single tool).
- Why Docker Desktop with WSL2 backend (not Docker-in-WSL native).
- Why SSH keys for GitHub (no password prompts; required for many CI flows later).

---

## 2. Phase 1 — Empty Repo, Conventions, First Commit

### 2.1 Create the repo (local-first, GitHub later)
We deliberately initialize the repo **locally first**, make a real first commit, *then* connect it to GitHub. This is the safer order — you never push junk you didn't mean to, and you can throw the whole thing away with `rm -rf` if you mess up.

#### 2.1.1 Make sure git knows who you are
```bash
git config --global user.name  "Your Name"           # e.g. LeThiHongMinh
git config --global user.email "you@example.com"     # the email tied to your GitHub account
git config --global init.defaultBranch main
git config --global pull.rebase true
# Verify:
git config --global --list | grep -E '^(user|init|pull)\.'
```

#### 2.1.2 Create the folder and initialize
You can either reuse the existing `~/trading_project` folder *or* create a fresh `~/quanta`. Pick one and stick with it.

```bash
# Option A — use the folder you already have
cd ~/trading_project

# Option B — start fresh
# cd ~ && mkdir -p quanta && cd quanta

git init                 # creates a .git/ subfolder; this folder is now a repo
git status               # should say "On branch main" + list untracked files
git branch -M main       # force the branch name to 'main' if init created 'master'
```

> **Sanity check:** `ls -la` should now show a `.git/` directory. If it doesn't, `git init` didn't run in this folder.

#### 2.1.3 Add a `.gitignore` *before* you stage anything
This is non-negotiable. If you stage first and *then* add `.gitignore`, you'll commit secrets/junk by accident.
```bash
# Minimal starter — expand in §2.3
cat > .gitignore <<'EOF'
# secrets & local config
.env
.env.*
!.env.example

# python
__pycache__/
*.pyc
.venv/
.uv/

# node
node_modules/
dist/
build/

# data & databases
data/
*.db
*.sqlite
*.parquet

# editor / OS
.vscode/
.idea/
.DS_Store
EOF
```

### 2.2 Decide your conventions *now*
Before writing any code, write these down in `CONVENTIONS.md`. You'll thank yourself later.
- **Branch strategy:** trunk-based. `main` is always deployable. Feature work in short-lived branches `feat/<topic>` or `fix/<topic>`. Squash-merge into `main`.
- **Commit messages:** Conventional Commits — `feat:`, `fix:`, `chore:`, `docs:`, `refactor:`, `test:`, `perf:`. One sentence imperative.
- **Versioning:** `vMAJOR.MINOR.PATCH` git tags; `CHANGELOG.md` updated with every release.
- **Python style:** ruff + black; line length 100; type hints required (`mypy --strict`).
- **TS style:** ESLint + Prettier; strict mode on.
- **Secrets:** never in git. `detect-secrets` in pre-commit.
- **Tests:** every PR adds or modifies at least one test, or explains why not in the PR description.

### 2.3 First files
Create — by hand, not by copy-paste — these files. The act of typing them is the point.
- `README.md` — one-paragraph project description + "see PROJECT_DESIGN.md".
- `LICENSE` — MIT (https://choosealicense.com/licenses/mit/).
- `.gitignore` — start from `gitignore.io/api/python,node,vscode,linux,docker,terraform`, then add `.env`, `*.db`, `*.parquet`, `data/`.
- `.editorconfig` — 2-space indent for json/yml/ts, 4 for python, LF line endings.
- `CONVENTIONS.md` — the bullets from §2.2.

### 2.4 First commit (local only)
```bash
git add .
git status                                  # review what's about to be committed
git commit -m "chore: bootstrap repo with conventions"
git log --oneline                           # you should see exactly one commit
```
At this point the repo lives **only on your laptop**. That's fine — everything from §2.1–§2.4 works with no internet and no GitHub account.

### 2.5 Connect to GitHub (push your local repo up)

You have two ways to authenticate `git push`/`git pull` against GitHub. Pick **one**:

| | Option A — SSH key | Option B — HTTPS + Personal Access Token (PAT) |
|---|---|---|
| Setup pain | Medium (one-time keygen + paste pubkey) | Low (paste a token) |
| Daily use | Zero friction | Zero friction (cached after first use) |
| Works behind corporate proxy | Often blocked | Almost always works |
| Token rotation | Rarely needed | Every 90 days (you set the expiry) |

If you've never set up either, **Option B (HTTPS + PAT) is the easiest** and is what's documented in detail below. Option A is summarized after.

#### 2.5.1 Create the empty GitHub repo (do this first, regardless of auth method)
In the GitHub web UI: **New repository** → name it `quanta` (or `trading_project`) → **Private** → **do NOT** tick "Add a README", "Add .gitignore", or "Add a license" (you already have those locally). Click **Create repository**. Leave the page open — you'll need the URL.

#### 2.5.2 — Option B: HTTPS + Personal Access Token (recommended)

##### Step 1: Generate a fine-grained PAT
1. Open: **https://github.com/settings/tokens?type=beta** ("Fine-grained tokens").
2. Click **Generate new token**.
3. **Token name:** `quanta-wsl-laptop` (or anything memorable).
4. **Expiration:** 90 days.
5. **Repository access:** "Only select repositories" → tick `quanta`.
6. **Permissions → Repository permissions** — set the following two, leave everything else as "No access":
   - **Contents** → **Read and write**   ← required for `git push`
   - **Metadata** → Read-only (auto-selected and required)
7. Click **Generate token**.
8. **Copy the `github_pat_…` string immediately** — GitHub only shows it once. If you lose it, you have to regenerate.

> **Common mistake:** forgetting `Contents: Read and write`. If you only set `Metadata: Read`, the API works but `git push` fails with `403 Permission denied`. If that happens, edit the token, set Contents to Read+write, **Save** — the same token string keeps working.

##### Step 2: Configure git to remember the token
```bash
# Tell git where to store credentials (in plain ~/.git-credentials, chmod 600)
git config --global credential.helper store
```

> Plain-text storage is acceptable on a personal laptop. On a shared machine, use `credential.helper cache --timeout=86400` instead (in-memory, expires after a day).

##### Step 3: Add the remote and push
```bash
cd ~/trading_project       # or ~/quanta — wherever your repo lives
git remote add origin https://github.com/<your-username>/quanta.git
git remote -v              # verify the URL
git push -u origin main    # -u sets upstream so future pushes are just `git push`
```
On the very first push, git will prompt:
```
Username for 'https://github.com': <your-github-username>
Password for 'https://...':         <paste the github_pat_... token here>
```
The token is saved to `~/.git-credentials`. **Future pushes will not prompt.**

##### Step 4: Verify
```bash
git ls-remote origin       # should list 'refs/heads/main'
git log --oneline @{u}..   # should print nothing (local == remote)
```
Open `https://github.com/<your-username>/quanta` in the browser — your README should be visible.

##### When the token expires (in 90 days)
1. Generate a new PAT (same steps as Step 1).
2. Replace the cached one:
   ```bash
   sed -i '/github\.com/d' ~/.git-credentials   # remove the old line
   git push                                     # will prompt; paste the new token
   ```

#### 2.5.3 — Option A: SSH key (alternative)
Test first — if this already says "Hi `<username>`!", you can skip the keygen:
```bash
ssh -T git@github.com
```
If it says `Permission denied (publickey)`, generate and register a key:
```bash
# 1. Generate a key (press Enter at every prompt to accept defaults / no passphrase)
ssh-keygen -t ed25519 -C "you@example.com"

# 2. Print the PUBLIC key and copy the whole line
cat ~/.ssh/id_ed25519.pub

# 3. In your browser: https://github.com/settings/keys → "New SSH key"
#    Title: "WSL Ubuntu (laptop)"   Key type: Authentication Key
#    Paste the line from step 2 → "Add SSH key"

# 4. Re-test
ssh -T git@github.com       # expect: Hi <username>! You've successfully authenticated...

# 5. Add the remote (note: SSH URL, not HTTPS) and push
git remote add origin git@github.com:<your-username>/quanta.git
git push -u origin main
```

#### 2.5.4 Recovery: "I accidentally created the GitHub repo with a README"
Then GitHub already has its own first commit and your push will be rejected as non-fast-forward. Two options:
- **Easy:** delete the GitHub repo (Settings → bottom of page → Delete) and recreate it empty. Then re-run §2.5.2 / §2.5.3.
- **Manual:** rebase your local work on top of GitHub's:
  ```bash
  git pull --rebase origin main      # may prompt to resolve conflicts
  git push -u origin main
  ```

#### 2.5.5 Recovery: "I leaked my PAT (e.g. pasted it in a chat or commit)"
Treat the token as compromised:
1. Go to https://github.com/settings/tokens → click the token → **Revoke**.
2. Generate a fresh one (§2.5.2 Step 1).
3. Update local credentials:
   ```bash
   sed -i '/github\.com/d' ~/.git-credentials
   git push                  # prompts; paste the new token
   ```
4. If the leaked token was already used to push secrets, see §2.5.6.

#### 2.5.6 Recovery: "I committed a secret"
1. **Rotate the secret first** (e.g. regenerate the API key in the provider's dashboard). The git history fix is secondary — the leaked credential is the actual emergency.
2. Remove it from history: `git filter-repo --path path/to/file --invert-paths` (install via `pip install git-filter-repo`).
3. Force-push: `git push --force-with-lease origin main`.
4. Add the file/pattern to `.gitignore` so it can't recur.

### Definition of Done
- [ ] `git log --oneline` shows your first commit.
- [ ] `git remote -v` shows your GitHub origin.
- [ ] You can read your README on github.com.

### What you should now understand
- Why `.env` must be in `.gitignore` *before* you ever create the file.
- Why writing conventions on day 1 prevents future arguments-with-yourself.

---

## 3. Phase 2 — Python Project Skeleton

### 3.1 Create the package layout
```bash
mkdir -p apps/api apps/ingest apps/strategy apps/risk_exec apps/scheduler
mkdir -p core/broker core/risk core/execution core/strategies core/data core/microstructure
mkdir -p research/backtest research/stats research/notebooks/postmortems
mkdir -p tests/unit tests/property tests/integration tests/safety tests/regression
mkdir -p infra/{prometheus,grafana,alertmanager,systemd,terraform}
mkdir -p docs/runbooks docs/adr scripts bench
touch apps/api/__init__.py apps/ingest/__init__.py apps/strategy/__init__.py
touch apps/risk_exec/__init__.py apps/scheduler/__init__.py
touch core/__init__.py core/broker/__init__.py core/risk/__init__.py
touch core/execution/__init__.py core/strategies/__init__.py core/data/__init__.py
touch core/microstructure/__init__.py
```

### 3.2 Initialize `pyproject.toml` with `uv`
```bash
uv init --package --name quanta --python 3.12
```
This creates `pyproject.toml` and a `src/` layout. **Delete the auto-generated `src/quanta/`** — we use the multi-package layout above instead. Edit `pyproject.toml` to point at our layout:
```toml
# pyproject.toml (excerpt — write the rest yourself)
[project]
name = "quanta"
version = "0.0.1"
requires-python = ">=3.12"
dependencies = []

[tool.setuptools.packages.find]
where = ["."]
include = ["apps*", "core*", "research*"]
```

### 3.3 Add core dependencies (one at a time, with intent)
For each one, **read the docs page** before installing.
```bash
uv add fastapi uvicorn[standard] pydantic pydantic-settings
uv add sqlalchemy[asyncio] asyncpg alembic
uv add redis httpx websockets
uv add structlog python-json-logger
uv add alpaca-py
uv add numpy pandas polars
uv add --dev pytest pytest-asyncio pytest-cov hypothesis
uv add --dev ruff black mypy bandit pip-audit detect-secrets
uv add --dev pre-commit
```

### 3.4 Verify
```bash
uv sync
uv run python -c "import fastapi, sqlalchemy, redis, alpaca; print('ok')"
```

### Definition of Done
- [ ] `uv run python -c "import alpaca"` prints `ok`.
- [ ] `uv.lock` exists and is committed.
- [ ] Your directory tree matches the design doc (Appendix B in `PROJECT_DESIGN.md`).

### What you should now understand
- The difference between `dependencies` and `dev-dependencies`.
- Why a lockfile exists (reproducibility).
- Why a multi-package monorepo layout (you'll deploy `apps/*` independently).

---

## 4. Phase 3 — Pre-commit & Linters (catch yourself early)

### 4.1 Configure ruff, black, mypy
Add to `pyproject.toml`:
```toml
[tool.ruff]
line-length = 100
target-version = "py312"

[tool.ruff.lint]
select = ["E","F","W","I","B","UP","SIM","C4","PT","RET","N"]

[tool.black]
line-length = 100
target-version = ["py312"]

[tool.mypy]
python_version = "3.12"
strict = true
warn_unused_ignores = true
disallow_untyped_decorators = true
plugins = ["pydantic.mypy"]
```

### 4.2 Initialize secrets baseline
```bash
uv run detect-secrets scan > .secrets.baseline
```

### 4.3 `.pre-commit-config.yaml`
Write this file by hand. Hooks: `ruff`, `ruff-format` (or `black`), `mypy`, `detect-secrets`, `end-of-file-fixer`, `trailing-whitespace`, `check-yaml`, `check-merge-conflict`.

Then:
```bash
uv run pre-commit install
uv run pre-commit run --all-files     # will probably fail; fix every error before continuing
git add . && git commit -m "chore: pre-commit + lint config"
```

### Definition of Done
- [ ] `uv run pre-commit run --all-files` exits 0.
- [ ] A test file with a `SECRET = "AKIAIOSFODNN7EXAMPLE"` makes pre-commit fail (try it, then revert).
- [ ] `uv run mypy .` exits 0 (it should — there's no code yet).

### What you should now understand
- Why `mypy --strict` from day 1 is easier than retro-fitting types.
- Why a pre-commit hook beats "just remember to lint."

---

## 5. Phase 4 — Alpaca Paper Account & Local `.env`

### 5.1 Create the Alpaca paper account safely
1. Go to **alpaca.markets** → "Sign up."
2. Use an **email you've never used for any brokerage**. (This is Safeguard 1 from `PROJECT_DESIGN.md` §2.5.)
3. Sign up for **Trading API** (paper). **Do not** complete brokerage onboarding / KYC. Do not provide an SSN or fund anything. The paper API works without any of that.
4. Generate **paper API keys** in the dashboard. Note them once — you can't view the secret again.

### 5.2 Local `.env`
```bash
cat > .env <<'EOF'
ALPACA_API_KEY=PKxxxxxxxxxxxxxxxxxx
ALPACA_API_SECRET=xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx
# Note: NO base URL here. The base URL is hard-coded in core/broker/alpaca.py.
DATABASE_URL=postgresql+asyncpg://quanta:quanta@localhost:5432/quanta
REDIS_URL=redis://localhost:6379/0
LOG_LEVEL=INFO
EOF
```

Create `.env.example` with the same keys but empty values. **Commit `.env.example`. Never commit `.env`.**

### 5.3 Settings module
Create `core/settings.py`:
```python
from pydantic_settings import BaseSettings, SettingsConfigDict

class Settings(BaseSettings):
    model_config = SettingsConfigDict(env_file=".env", env_file_encoding="utf-8")
    alpaca_api_key: str
    alpaca_api_secret: str
    database_url: str
    redis_url: str
    log_level: str = "INFO"

settings = Settings()  # type: ignore[call-arg]
```

### 5.4 Smoke test
```bash
uv run python -c "from core.settings import settings; print(settings.alpaca_api_key[:4]+'...')"
```

### Definition of Done
- [ ] You can read your settings from Python without errors.
- [ ] `git status` shows `.env` is **not** tracked.
- [ ] You did **not** complete Alpaca brokerage KYC/funding.

### What you should now understand
- Why `pydantic-settings` over plain `os.getenv`.
- Why the broker base URL is *not* a setting (it's hard-coded — Safeguard 2).

---

## 6. Phase 5 — Docker Compose: Postgres + Redis

### 6.1 First `docker-compose.yml`
Write this file by hand. Two services to start:
- `postgres`: image `timescale/timescaledb:latest-pg16`, env `POSTGRES_USER/PASSWORD/DB=quanta`, volume `pgdata:/var/lib/postgresql/data`, port `5432:5432`, healthcheck via `pg_isready`.
- `redis`: image `redis:7-alpine`, port `6379:6379`, healthcheck via `redis-cli ping`.

### 6.2 Bring it up
```bash
docker compose up -d
docker compose ps              # both should be healthy
docker compose logs postgres | tail -20
```

### 6.3 Verify connectivity
```bash
psql postgresql://quanta:quanta@localhost:5432/quanta -c "SELECT version();"
redis-cli -u redis://localhost:6379 ping
```
If `psql` isn't installed: `sudo apt install postgresql-client redis-tools`.

### 6.4 Enable TimescaleDB
```bash
psql postgresql://quanta:quanta@localhost:5432/quanta \
  -c "CREATE EXTENSION IF NOT EXISTS timescaledb;"
psql postgresql://quanta:quanta@localhost:5432/quanta \
  -c "SELECT extname, extversion FROM pg_extension;"
```

### Definition of Done
- [ ] `docker compose ps` shows both services `healthy`.
- [ ] You can `psql` into the DB and `SELECT 1`.
- [ ] `redis-cli ping` returns `PONG`.
- [ ] `timescaledb` extension is installed.

### What you should now understand
- The difference between a container restart and a volume wipe.
- Why a healthcheck > `sleep 5; do_thing`.

---

## 7. Phase 6 — Database Schema & Migrations (Alembic)

### 7.1 Initialize Alembic
```bash
uv run alembic init -t async migrations
```
Edit `migrations/env.py` to read `DATABASE_URL` from `core.settings`.

### 7.2 Define your first models
In `core/data/models.py`, write SQLAlchemy 2.x typed models for the three smallest tables you need today:
- `symbols` (PK `symbol`)
- `bars_1m` (composite PK `(symbol, ts)`)
- `audit_log` (autoincrement PK)

Use the schema from `PROJECT_DESIGN.md` §8 as the spec.

### 7.3 Generate and apply the migration
```bash
uv run alembic revision --autogenerate -m "init: symbols, bars_1m, audit_log"
uv run alembic upgrade head
```

### 7.4 Make `bars_1m` a hypertable
Migrations and Timescale: write a *manual* migration step for the hypertable:
```python
op.execute("SELECT create_hypertable('bars_1m', 'ts', if_not_exists => TRUE);")
```

### 7.5 Verify
```bash
psql ... -c "\dt"
psql ... -c "SELECT hypertable_name FROM timescaledb_information.hypertables;"
```

### Definition of Done
- [ ] `alembic upgrade head` is idempotent.
- [ ] `\dt` shows the three tables.
- [ ] `bars_1m` appears in `timescaledb_information.hypertables`.

### What you should now understand
- Why migrations beat "I'll just edit the schema in psql."
- Why autogenerate is a draft, not a final answer (always read the diff).

---

## 8. Phase 7 — Broker Adapter + the 5 Paper-Only Safeguards

This is the safety-critical phase. Take it slowly.

### 8.1 Define the broker interface
`core/broker/interface.py`:
```python
from typing import Protocol
from pydantic import BaseModel

class Account(BaseModel):
    account_number: str
    cash: float
    equity: float

class IBroker(Protocol):
    def get_account(self) -> Account: ...
    def submit_order(self, ...) -> str: ...     # design these signatures yourself
    def cancel_order(self, order_id: str) -> None: ...
    def list_positions(self) -> list[...]: ...
    @classmethod
    def base_url(cls) -> str: ...
```

### 8.2 Implement `AlpacaBroker` with a hard-coded paper URL
`core/broker/alpaca.py`:
```python
from typing import Final
_PAPER_BASE_URL: Final[str] = "https://paper-api.alpaca.markets"
# Intentionally NO live URL anywhere in this file.

class AlpacaBroker:
    @classmethod
    def base_url(cls) -> str:
        return _PAPER_BASE_URL
    # ... rest using alpaca-py's REST client pinned to _PAPER_BASE_URL
```

### 8.3 The runtime guard
`core/broker/safety.py`:
```python
from .alpaca import AlpacaBroker

def assert_paper_only() -> None:
    url = AlpacaBroker.base_url()
    if "paper-api.alpaca.markets" not in url:
        raise SystemExit(f"FATAL: non-paper broker URL detected: {url}")
    acct = AlpacaBroker().get_account()
    if not acct.account_number.startswith("PA"):
        raise SystemExit("FATAL: account is not a paper account.")
```

Call `assert_paper_only()` at the top of every service `main()`.

### 8.4 The CI grep guard (script form)
`scripts/check_no_live_endpoints.sh`:
```bash
#!/usr/bin/env bash
set -euo pipefail
FORBIDDEN='api\.alpaca\.markets|live[-_]?api|REAL_MONEY'
if rg -n --glob '!tests/**' --glob '!docs/**' --glob '!*.md' "$FORBIDDEN" .; then
  echo "❌ forbidden live-endpoint reference in source"; exit 1
fi
echo "✅ no live endpoints"
```
`chmod +x scripts/check_no_live_endpoints.sh`. Run it now: `./scripts/check_no_live_endpoints.sh`.

### 8.5 Safety tests
`tests/safety/test_paper_only.py` should assert:
- `AlpacaBroker.base_url()` contains `paper-api`.
- The string `api.alpaca.markets` (without `paper-`) does **not** appear in any source file under `core/` or `apps/`.

Run: `uv run pytest tests/safety -v`.

### Definition of Done
- [ ] `uv run python -c "from core.broker.safety import assert_paper_only; assert_paper_only()"` prints nothing and exits 0.
- [ ] `./scripts/check_no_live_endpoints.sh` exits 0.
- [ ] `pytest tests/safety` is green.
- [ ] You manually edited the URL to a fake live one and watched all three checks fail. Then you reverted.

### What you should now understand
- Why a `Final[str]` constant is harder to misuse than an env-var lookup.
- The threat model for accidental live trading (Section 2.5 of `PROJECT_DESIGN.md`).

---

## 9. Phase 8 — Ingestion Service: First Live Tick

### 9.1 Goal
A long-running script that subscribes to Alpaca's WS, prints each tick for `SPY`, and writes a row to `bars_1m` every minute.

### 9.2 Build it
- `apps/ingest/main.py`: connect, subscribe, on each bar `INSERT INTO bars_1m`.
- Use `alpaca-py`'s `StockDataStream` (paper data feed: `IEX`).
- Wrap reconnect in exponential backoff (1, 2, 4, 8, ..., max 30 s).
- Call `assert_paper_only()` first.
- Log structured JSON via `structlog`.

### 9.3 Run it
```bash
uv run python -m apps.ingest.main
# Open during US market hours (09:30-16:00 ET) for live data
# Outside hours you'll see no ticks — that's correct.
```

### 9.4 Verify in Postgres
```bash
psql ... -c "SELECT count(*), max(ts) FROM bars_1m WHERE symbol='SPY';"
```

### Definition of Done
- [ ] During market hours you see at least one row per minute appear.
- [ ] Killing your network for 30 seconds, then restoring it, results in reconnect (no crash).
- [ ] No traceback on Ctrl+C; clean shutdown.

### What you should now understand
- Why WS reconnect logic is *the* most-tested code in any trading system.
- Why "no data" (after-hours) is different from "feed broken."

---

## 10. Phase 9 — FastAPI Backend Skeleton

### 10.1 Endpoints to implement first
- `GET /api/health` — returns `{"db": "ok", "redis": "ok", "broker": "paper"}`.
- `GET /api/bars?symbol=SPY&limit=100` — last N bars from Postgres.
- `WS /ws/live` — pushes a heartbeat every second (real data later).

### 10.2 Run it
```bash
uv run uvicorn apps.api.main:app --reload --port 8000
curl http://localhost:8000/api/health
open http://localhost:8000/docs   # auto-generated OpenAPI UI
```

### 10.3 Verify
- `/docs` renders.
- `/api/health` returns 200 with all components ok.
- Visit `/ws/live` in a browser tool (e.g. websocat or the Hoppscotch app) and see heartbeats.

### Definition of Done
- [ ] You can curl `/api/bars?symbol=SPY` and get JSON back.
- [ ] FastAPI auto-reload picks up changes when you save a file.
- [ ] `assert_paper_only()` is called in the lifespan startup.

### What you should now understand
- The difference between sync and async DB sessions.
- Why FastAPI's `lifespan` exists and what belongs there.

---

## 11. Phase 10 — Frontend Skeleton (Vite + React + TS)

### 11.1 Bootstrap
```bash
cd ~/quanta
npm create vite@latest frontend -- --template react-ts
cd frontend && npm install
npm install zustand recharts
npm install -D tailwindcss postcss autoprefixer eslint prettier
npx tailwindcss init -p
```

### 11.2 First components
- `<Health />`: fetches `/api/health` once, displays a green/red dot per dependency.
- `<PaperBanner />`: fetches `/api/health`, shows a fixed top banner **"PAPER MODE · verified"** if `broker === "paper"`, **red error banner** otherwise.
- `<EquityCurve />`: queries `/api/bars`, renders a Recharts line chart.

### 11.3 Run it
```bash
npm run dev
# open http://localhost:5173
```
Set `vite.config.ts` to proxy `/api` and `/ws` to `localhost:8000`.

### Definition of Done
- [ ] Dashboard renders without errors.
- [ ] Paper-mode banner is visible and green.
- [ ] You can see your SPY bars on the chart.

### What you should now understand
- Why a WS proxy in dev (avoids CORS).
- Why the paper banner is *computed*, not hard-coded.

---

## 12. Phase 11 — First Strategy: SMA-ATR (Paper Signals End-to-End)

This phase is the first time you make a paper trade.

### 12.1 Skeleton
- Implement the `IStrategy` Protocol from `PROJECT_DESIGN.md` §7.2.
- Implement `SmaAtrStrategy` in `core/strategies/sma_atr.py`. Fast 10 / slow 30 / ATR 14.
- Use `df["signal"] = sma_signal.shift(1)` to avoid look-ahead — trip yourself up *not* doing this first, see the bug, then fix it. That's the lesson.

### 12.2 Wire it into `apps/risk_exec/main.py`
- Pulls signals from a Redis stream.
- Calls a *placeholder* risk engine that for now just returns `approved`.
- Calls `AlpacaBroker.submit_order(...)` for one share (paper).
- Logs the submission and the fill.

### 12.3 Run it during market hours
```bash
# Terminal 1
uv run python -m apps.ingest.main
# Terminal 2
uv run python -m apps.strategy.main --strategy sma_atr
# Terminal 3
uv run python -m apps.risk_exec.main
```

Wait for a crossover. Watch your dashboard. Confirm in the Alpaca paper portal that an order appeared.

### Definition of Done
- [ ] You see a paper order in the Alpaca paper dashboard.
- [ ] You see a row in your `orders` and `fills` tables.
- [ ] The dashboard shows the new position.
- [ ] You wrote the no-look-ahead bug, observed it, fixed it, and added a regression test.

### What you should now understand
- Why "looks profitable in backtest, breaks in live" is almost always look-ahead.
- The exact path a signal travels: tick → strategy → queue → risk → broker → fill → DB → dashboard.

---

## 13. Phase 12 — GitHub Actions CI + the `no_live_endpoints` Guard

### 13.1 Workflows
Create `.github/workflows/ci.yml` with jobs:
- `lint` — runs ruff, black --check, mypy.
- `unit` — pytest with Postgres+Redis as services.
- `safety` — runs `tests/safety/` and `scripts/check_no_live_endpoints.sh`.
- `secrets` — `detect-secrets-hook --baseline .secrets.baseline`.

### 13.2 Verify
- Push a branch with a deliberate `api.alpaca.markets` reference outside `tests/`. CI should fail. Revert.
- Push a deliberate `assert False` in a test. CI should fail. Revert.

### Definition of Done
- [ ] `main` has a green CI badge in the README.
- [ ] Branch protection on `main`: PRs required, CI must pass before merge.

### What you should now understand
- Why CI and pre-commit overlap on purpose (defense in depth).
- Why a "deliberately broken" PR is the only way to know the guard works.

---

## 14. Phase 13 — Deploy to AWS EC2 Free Tier

### 14.1 Account & instance
- Create AWS account (12-month free tier).
- Launch an EC2 `t3.micro`, Ubuntu 22.04 LTS, 30 GB gp3.
- Security group: SSH (22) **from your IP only**. No other ports inbound for now.
- **Egress:** allow HTTPS only to `paper-api.alpaca.markets` and `data.alpaca.markets` (Safeguard 5). Get IPs via `dig`, pin them, add them to the egress list. Document this in `docs/runbooks/egress.md`.

### 14.2 Bootstrap the instance
SSH in, then:
```bash
sudo apt update && sudo apt install -y docker.io docker-compose-plugin git
sudo usermod -aG docker ubuntu
# log out and back in
git clone git@github.com:<you>/quanta.git
cd quanta
# create /etc/quanta/.env with your paper keys
docker compose -f docker-compose.yml -f docker-compose.prod.yml up -d
```

### 14.3 systemd unit
`/etc/systemd/system/quanta.service` runs `docker compose ... up` on boot. Enable + start. Reboot the instance and confirm it comes back up by itself.

### 14.4 Verify
- Hit `http://<ec2-ip>:8000/api/health` from your laptop (you'll need to *temporarily* open port 8000 to your IP).
- See SPY bars accumulating in Postgres on the EC2 instance.

### Definition of Done
- [ ] After `sudo reboot`, the system comes back up and resumes ingesting within 60 s.
- [ ] You documented the cost ($/month so far) in `docs/cost.md`.

### What you should now understand
- The difference between a Docker restart-policy and systemd auto-start.
- Why egress allowlists matter even on paper.

---

## 15. Phase 14 — Observability (Prometheus + Grafana, local first)

### 15.1 Add to `docker-compose.yml`
- `prometheus` (scrapes `host.docker.internal:8000/metrics`).
- `grafana` (datasource: prometheus).

### 15.2 Instrument FastAPI
```bash
uv add prometheus-fastapi-instrumentator
```
Add it to `apps/api/main.py`; expose `/metrics`.

### 15.3 Build one Grafana dashboard
- Panel: `signals_total{decision="approved"}` rate.
- Panel: `tick_to_order_seconds` p99 histogram.
- Panel: `portfolio_value_usd` line.

### 15.4 Verify
- `curl localhost:8000/metrics` shows Prometheus text.
- Grafana renders all three panels.

### Definition of Done
- [ ] Screenshot of the Grafana dashboard committed to `docs/screenshots/`.
- [ ] The README shows that screenshot above the fold.

### What you should now understand
- Why Prometheus pulls (scrapes), not pushes.
- Why p99 > p50 always — and why p99 is the only number that matters in trading.

---

## 16. What Comes After This Guide

Once Phase 14 is done, you have an MVP. From here, work through the **18-week milestone table in `PROJECT_DESIGN.md` §19.2**, *in order*. Specifically:
- Weeks 5–6: real risk engine + property tests + paper validation.
- Weeks 8–10: backtester + write-up.
- Weeks 11–18: every add-on in `JANE_STREET_TIER_ADDONS.md`.

Each of those weeks deserves its own setup-style document, but you should not need it — by then you'll be writing the doc *for yourself* before each phase. **That habit is itself the skill.**

---

## 17. Appendix A — Common Errors and How to Read Them

| Error you'll see | Likely cause | What to do |
|---|---|---|
| `psycopg.OperationalError: connection refused` | Postgres container not healthy yet | `docker compose ps`; check healthcheck; wait |
| `pydantic_core.ValidationError: 1 validation error for Settings` | Missing env var | Open `.env`; check `.env.example` for the canonical key set |
| `alpaca.common.exceptions.APIError: 401` | Wrong / expired keys | Regenerate paper keys; update `.env`; restart |
| `websockets.exceptions.ConnectionClosed` | Normal — broker rotates connections | Confirm your reconnect loop is exponential, not tight |
| `mypy: ... has no attribute "X" [attr-defined]` | Missing type stub or wrong annotation | Read the library's `py.typed` status; add `types-X` if missing |
| `docker: permission denied` | You're not in the `docker` group | `sudo usermod -aG docker $USER`; log out & in |
| `ImportError: cannot import name "..." from "core.broker"` | Forgot `__init__.py` or wrong package layout | `find core -name __init__.py`; check `pyproject.toml` packages |
| `sqlalchemy.exc.InvalidRequestError: Table 'X' is already defined` | Duplicate model declaration / shared `Base` confusion | One `Base = DeclarativeBase()` per project |

**General rule:** read the bottom of the traceback first, work upward to the first frame in *your* code, then form a hypothesis.

---

## 18. Appendix B — A Daily Working Loop

A loop that scales for the whole 18 weeks:
1. `git pull` + `git switch -c feat/<topic>`.
2. Re-read the relevant section of `PROJECT_DESIGN.md`.
3. Write the test first (or at least a failing assertion).
4. Implement.
5. `uv run pre-commit run --all-files` (locally).
6. `uv run pytest` (locally).
7. Commit (Conventional Commits).
8. Push, open PR, watch CI.
9. Merge (squash) → tag if it's a milestone.
10. **Write a one-paragraph note in `docs/journal/<date>.md`** about what you learned today.

That last step is the secret weapon. By Week 10 you'll have a journal that's worth more than the code itself.

---

*End of setup guide. Companion files:*
- *[PROJECT_DESIGN.md](PROJECT_DESIGN.md) — what you're building and why.*
- *[JANE_STREET_TIER_ADDONS.md](JANE_STREET_TIER_ADDONS.md) — what to add after the MVP.*
