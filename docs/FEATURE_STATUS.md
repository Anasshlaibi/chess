# Feature Status Inventory — Chess Coach Pro

> Honest audit of every feature across the **Native C++ App** and **Web Edition (`docs/`)** as of Phase 0 (`6321480`).
> Legend: **Working** = implemented & verified · **Partial** = exists with known gaps · **UI-Only** = element exists in DOM/UI without full behavior · **Not Implemented** = planned in roadmap.

| Feature | Native C++ (`chess_coach_2d.exe`) | Web Edition (`docs/`) | Notes & Known Gaps |
|---|---|---|---|
| **FIDE Rules (Castling, EP, Promo, Check/Mate/Stalemate)** | **Working** (Perft verified) | **Working** (not yet Perft tested) | Shared C++/JS Perft test suite needed in Phase 1. |
| **Draw Rules (50-move, 3-fold, Insufficient Material)** | **Working** (tested) | **Working** (untested) | Both handle same-color bishops; needs automated JS tests. |
| **FEN Import / Export** | **Working** (`loadFen`, `toFen`) | **Working** (`loadFen`, `toFen`) | Both editions support full 6-field FEN. |
| **SAN Notation** | **Working** (full disambiguation) | **Working** (full disambiguation) | Both editions handle `Nbd2`, `O-O`, `+`, `#`. |
| **PGN Export / Import** | **Partial** (Export SAN PGN) | **Not Implemented** | Neither edition supports PGN import yet; Web lacks PGN export. |
| **Save / Load Local Game** | **Working** (`moves_save.txt`) | **Not Implemented** | Web loses game on refresh; needs `localStorage`/`IndexedDB`. |
| **Embedded AI Engine** | **Working** (Alpha-Beta + QSearch + TT + PSTs, 10 levels) | **Partial** (Depth 1–3 sync Alpha-Beta) | Web AI lacks QSearch, TT, and runs on main thread (no Web Worker). |
| **Stockfish Integration** | **Working** (`UciClient` MultiPV-2 if `stockfish.exe` present) | **Working** (`docs/engine-worker.js` Stockfish MultiPV-2 Web Worker + local fallback) | Uses single-threaded Stockfish in a Web Worker for GitHub Pages compatibility. |
| **Humanized Bot Pacing** | **Working** (620–1700ms + Thinking indicator) | **Working** (680–1580ms + Thinking pill) | Works in both editions. |
| **Per-Move Grading (Both Sides)** | **Working** (11 Chess.com Expected Points grades + MultiPV-2) | **Working** (11 Chess.com Expected Points grades + Stockfish MultiPV-2) | Includes `Forced`, `Book`, `Brilliant`, `Great`, `Best`, `Excellent`, `Good`, `Inaccuracy`, `Mistake`, `Miss`, `Blunder`. |
| **Beginner Threat Radar & Danger Dots** | **Working** (tested) | **Working** | Detects hanging pieces & unsafe legal squares. |
| **2-Step Prediction Arrows (`H`)** | **Working** (Cyan + Dashed Red) | **Working** (Cyan + Dashed Red) | Solid cyan suggested move + dashed red predicted reply. |
| **Board Themes (4) & Reference Piece Artwork** | **Working** (Zero-flicker GDI+) | **Working** (Canvas2D vector) | Classic Caramel default + Emerald, Midnight, Obsidian. |
| **Dual-Piece Castling Animation** | **Working** | **Partial** | Web animates King only; Rook teleports. |
| **Drag-and-Drop Pieces** | **Working** | **Not Implemented** | Web currently supports click/tap-to-move only. |
| **Captured Pieces & Material Advantage** | **Working** | **Working** | Both editions show captured piece symbols and `+N` material lead. |
| **Move History Review Scrubbing** | **Working** (`Left`/`Right`/`Home`/`End`) | **Working** (`⏮ ◀ ▶ ⏭`, keys, clickable moves) | Full ply-by-ply navigation + Stockfish Game Review. |
| **Chess Clocks (Casual, 5+3, 10+5)** | **Working** | **Working** | Low-time visual alert & timeout handling. |
| **Premoves** | **Working** | **Working** | Queued crimson highlight executes after bot move. |
| **Built-in Tactical Puzzles** | **Working** (10 verified puzzles) | **Working** (10 puzzles) | Needs motif categories, daily puzzle, & adaptive progression (Phase 3). |
| **Dedicated Post-Game Analysis Mode** | **Not Implemented** | **Not Implemented** | Planned in Phase 2. |
| **Player Stats Dashboard (Multi-Game)** | **Not Implemented** | **Not Implemented** | Planned in Phases 2–3. |
| **Online Multiplayer, Auth, Rooms, Ratings** | **Not Implemented** | **Not Implemented** | Planned in Phase 4. |
