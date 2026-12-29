# AGENTS.md — Instructions for AI Coding Agents

Welcome to **Chess Coach Pro** (`https://github.com/Anasshlaibi/chess.git`).

Every AI coding agent working in this repository **MUST** follow these rules before modifying any file.

---

## 1. Mandatory Reading Order
1. Read this file (`AGENTS.md`) completely.
2. Read the current project reality in:
   - [docs/PROJECT_ARCHITECTURE.md](docs/PROJECT_ARCHITECTURE.md)
   - [docs/FEATURE_STATUS.md](docs/FEATURE_STATUS.md)
   - [docs/DEVELOPMENT_ROADMAP.md](docs/DEVELOPMENT_ROADMAP.md)
   - [docs/TECHNICAL_DECISIONS.md](docs/TECHNICAL_DECISIONS.md)
3. Before modifying any subsystem, read the relevant persistent skill(s) in `/skills/`:

| Subsystem / Task | Required Skill |
|---|---|
| Repo layout, modules, build scripts | [skills/project-architecture/SKILL.md](skills/project-architecture/SKILL.md) |
| Chess rules, FEN/SAN/PGN, AI search/eval | [skills/chess-engine/SKILL.md](skills/chess-engine/SKILL.md) |
| Move grading, coaching, threats, predictions | [skills/ai-chess-coach/SKILL.md](skills/ai-chess-coach/SKILL.md) |
| Board artwork, themes, animations, responsive UI | [skills/ui-ux-design/SKILL.md](skills/ui-ux-design/SKILL.md) |
| Online multiplayer, auth, clocks, ratings, security | [skills/multiplayer-backend/SKILL.md](skills/multiplayer-backend/SKILL.md) |
| Unit tests, Perft, cross-engine parity, QA | [skills/testing-qa/SKILL.md](skills/testing-qa/SKILL.md) |
| Git workflow, commits, dependencies, reporting | [skills/development-workflow/SKILL.md](skills/development-workflow/SKILL.md) |
| Roadmap phases, priorities, Definition of Done | [skills/product-roadmap/SKILL.md](skills/product-roadmap/SKILL.md) |

---

## 2. Strict Engineering Rules
1. **Inspect before modifying**: Read existing implementations first; never assume a feature works just because a UI button exists.
2. **Preserve working functionality**: Do not delete or rewrite working C++ or JS modules without a documented technical reason in `docs/TECHNICAL_DECISIONS.md`.
3. **Never fabricate**: Never invent engine ELOs, fake statistics, placeholder multiplayer, or unverified test passes.
4. **Keep both engines consistent**: Verify FIDE rule changes across both C++ (`ChessEngine`) and JavaScript (`docs/chess_app.js`).
5. **Respect Git state**: Check `git status` first and preserve any uncommitted user changes.
6. **Verify after every change**:
   - C++ changes: run `cmd /c build_tests.bat` and `cmd /c build.bat` (must pass with **0 warnings**).
   - Web changes: run `node --check docs/chess_app.js` (and JS unit/parity tests once added in Phase 1).
7. **Keep docs & skills alive**: Whenever architecture, feature status, or conventions change, update `docs/FEATURE_STATUS.md`, `docs/TECHNICAL_DECISIONS.md`, and the relevant `/skills/*/SKILL.md`.
8. **Honest reporting**: Clearly separate **Completed**, **Partially Completed**, **Not Implemented**, and **Blocked** in every task summary.
