---
name: development-workflow
description: Git practices, commit conventions, incremental change rules, dependency policy, and reporting standards for Chess Coach Pro.
---

# Git & Development Workflow — Chess Coach Pro

## 1. Repository & Branching
- **Remote**: `origin` -> `https://github.com/Anasshlaibi/chess.git`
- **Primary branch**: `main` (GitHub Pages deploys automatically from `main:/docs`).
- **Safety rules**:
  - Always check `git status` before starting work and preserve uncommitted user changes.
  - Use short-lived feature branches (`feat/<topic>`, `fix/<topic>`) for multi-step changes; keep `main` always buildable and passing all tests.
  - Never force-push `main` or rewrite published history.

## 2. Commit Conventions
Use concise, imperative commit messages describing **what** changed and **why**:
- `feat(engine): add quiescence search to web worker AI`
- `fix(ui): prevent button flicker with WS_CLIPCHILDREN and cached backbuffer`
- `test(parity): add shared Perft and SAN parity tests for C++ and JS`
- `docs(skills): update chess-engine skill with Stockfish WASM worker protocol`

## 3. Focused Changes & Anti-Rewrite Discipline
- Inspect existing code before proposing edits.
- Never rewrite a working module from scratch without a documented technical reason in `docs/TECHNICAL_DECISIONS.md`.
- Do not bundle unrelated refactors into a bugfix or feature PR.
- Keep `chess_coach.exe` and `chess_coach_2d.exe` rebuilt and verified before pushing C++ changes if binaries are tracked, or document clearly when binaries are regenerated.

## 4. Dependency Policy
Before adding **any** external library, npm package, or WASM binary, document in `docs/TECHNICAL_DECISIONS.md`:
1. Why it is necessary and what problem it solves.
2. Why the existing codebase cannot cleanly solve it without the dependency.
3. License compatibility (MIT/Apache-2.0/GPLv3 implications — e.g. Stockfish is GPLv3!).
4. Bundle size and maintenance impact.

## 5. Mandatory Reporting Format
Every completed task report must explicitly distinguish:
- **Completed** (implemented + verified with executed tests/checks)
- **Partially Completed** (what works vs. what remains)
- **Not Implemented** (deferred to a later phase)
- **Blocked** (missing credentials, external service, or decision required)

Update `docs/FEATURE_STATUS.md` and affected `/skills/*/SKILL.md` files whenever architecture or feature state changes.
