# quanta

A long-running paper-trading system that ingests live Alpaca market data, runs strategies through a synchronous risk engine, and submits **paper-only** orders. A FastAPI backend serves a React dashboard over WebSocket. Everything runs in Docker Compose locally and on a single EC2 instance in production.

> **Paper trading only.** The codebase is structured so the live-trading endpoint is unreachable by construction.

## Documentation
- **[PROJECT_DESIGN.md](PROJECT_DESIGN.md)** — architecture, components, design decisions.
- **[SETUP_GUIDE.md](SETUP_GUIDE.md)** — hands-on, phase-by-phase setup instructions.
- **[CONVENTIONS.md](CONVENTIONS.md)** — branching, commits, style, tests, secrets.
- **[ADDONS.md](ADDONS.md)** — extension ideas and stretch goals.

## Quick start
See [SETUP_GUIDE.md](SETUP_GUIDE.md) — start at Phase 0.

## Status
Pre-1.0. Under active development. Not for live capital.
