---
name: product-roadmap
description: Phased product roadmap, priorities, dependencies, and Definition of Done for evolving Chess Coach Pro into a full chess coaching and multiplayer platform.
---

# Product Roadmap & Feature Development — Chess Coach Pro

## 1. Product Vision
Transform **Chess Coach Pro** into a cohesive hybrid chess platform uniting:
- A responsive, humanized AI opponent + optional deep analysis engine.
- An educational personal chess coach adapted to Beginner, Intermediate, and Master levels.
- Full post-game move-by-move review and real performance tracking.
- A structured training academy (tactics, openings, endgames).
- Server-authoritative online multiplayer with clocks, rooms, and ratings.

## 2. Phased Roadmap & Dependencies

| Phase | Goal | Key Deliverables | Depends On |
|---|---|---|---|
| **Phase 0** *(Current)* | Audit & Persistent Skills | Repo audit, baseline test run, 8 skills in `/skills/`, `AGENTS.md`, 4 architecture/status docs in `docs/`. | — |
| **Phase 1** | Core Product Quality & Parity | Shared C++/JS Perft & SAN test suite, fix JS SAN disambiguation + captured pieces bar + drag-and-drop + dual-piece castling + real move-history scrubbing, browser persistence (`localStorage`/`IndexedDB`) + PGN export/import, intentional mobile responsive layout. | Phase 0 |
| **Phase 2** | AI Engine & Pro Analysis | Modularize `docs/` JS, move browser AI into a **Web Worker** with Quiescence Search + TT + cancellation, evaluate optional Stockfish WASM for deep analysis, dedicated move-by-move **Analysis Mode** with critical moments & level-adapted explanations. | Phase 1 |
| **Phase 3** | Chess Training Academy | Curated & attributed tactical puzzle sets by motif (Forks, Pins, Skewers, Mates, Endgames), Daily Puzzle, adaptive difficulty, Opening Explorer (shared 70+ ECO database), Endgame Trainer, real local stats dashboard. | Phase 2 |
| **Phase 4** | Online Multiplayer | Backend selection (Supabase vs. WS server), Auth & Profiles, Public Matchmaking & Private Invite Rooms, server-authoritative move/clock validation, reconnection handling, Glicko-2/Elo ratings, game history & fair-play telemetry. | Phase 2 |
| **Phase 5** | Premium Ecosystem | Achievements, Leaderboards, Tournaments, Spectator Mode, optional WebGL 3D board, advanced customization. | Phase 4 |

## 3. Definition of Done (Every Milestone)
A feature is **Done** ONLY when:
1. Implementation is clean, modular, and free of placeholder/fake data.
2. C++ builds with **0 warnings** (`build.bat`) and passes all C++ tests (`build_tests.bat`).
3. Web edition passes JS syntax/unit/parity tests and loads cleanly on desktop & mobile viewports.
4. `docs/FEATURE_STATUS.md` and relevant `/skills/` files are updated to reflect reality.
5. Changes are committed cleanly without breaking GitHub Pages (`main:/docs`).
