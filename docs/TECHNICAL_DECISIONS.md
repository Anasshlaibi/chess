# Technical Decisions Log (ADR) — Chess Coach Pro

## ADR-001: Keep Dual Native C++17 + Static Web Architecture (No Full Rewrite)
- **Context**: The repository ships both a fast native Windows C++17 app (`chess_coach_2d.exe`, `chess_coach.exe`) and a static GitHub Pages web edition (`docs/`).
- **Decision**: Preserve and evolve both editions incrementally rather than deleting the C++ app or introducing a heavy frontend bundler prematurely.
- **Consequence**: To prevent silent rule divergence, Phase 1 introduces a shared JSON test fixture (`tests/shared_positions.json`) run against both engines.

## ADR-002: Zero-Flicker Win32 Rendering via `WS_CLIPCHILDREN` & Persistent Backbuffer
- **Context**: Animating at 60fps in Win32 caused button flicker when `BitBlt` painted over child `BUTTON` controls and allocated a fresh full-window bitmap every frame.
- **Decision**: Enable `WS_CLIPCHILDREN` on the main window, cache a persistent `HBITMAP` backbuffer recreated only on `WM_SIZE`, and double-buffer `WM_DRAWITEM` buttons.
- **Consequence**: Smooth 60fps rendering with zero button flicker and minimal GDI allocation overhead.

## ADR-003: Dual-Role AI Strategy (Lightweight Gameplay Engine vs. Deep Analysis Engine)
- **Context**: Gameplay needs instant, humanized, calibrated moves (Lv 1–10); post-game review needs deep tactical accuracy.
- **Decision**: Keep our embedded `SearchEngine` (C++) and upcoming Web Worker engine (JS) for fast offline gameplay, while integrating **Stockfish** (`UciClient` in C++, optional Stockfish WASM in browser in Phase 2) strictly for deep analysis and strong coaching.
- **License Note**: Stockfish is GPLv3. In C++, `UciClient` invokes an external `stockfish.exe` over pipes (no static linking). Before bundling Stockfish WASM in `docs/`, license obligations and WASM asset size must be explicitly reviewed.

## ADR-004: Zero-Asset Procedural Audio (WinMM PCM & Web Audio)
- **Context**: Shipping external `.wav`/`.mp3` files complicates single-binary distribution and relative working directory paths.
- **Decision**: Synthesize crisp wood-thock, capture-clack, castling, check, blunder, and fanfare waveforms in memory at startup (`SoundFx` in C++ and Web Audio in JS).

## ADR-005: Browser Persistence Strategy (Planned Phase 1–3)
- **Decision**: Use `localStorage` for small synchronous preferences (theme, expertise, mute, active game snapshot for instant crash/refresh recovery) and `IndexedDB` for multi-game history, analysis caches, and real player statistics. Never store auth secrets in `localStorage`.

## ADR-006: Multiplayer Backend Candidate Evaluation (Planned Phase 4)
- **Decision**: Evaluate **Supabase** (Auth + Postgres + RLS + Realtime) paired with server-authoritative move/clock validation (Edge Function or lightweight WebSocket room service) before writing Phase 4 code. No client-trusted move validation is permitted.
