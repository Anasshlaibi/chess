# ♚ Chess Coach Pro 3D

> **🌐 Play Live in Your Browser (GitHub Pages):** https://anasshlaibi.github.io/chess/

A dual-edition chess coaching & tactical AI suite featuring:
- **Native Windows C++17 Desktop App** (`chess_coach_2d.exe` + `chess_coach.exe`) built with Win32 + GDI+ and zero external DLL dependencies.
- **Playable Web Edition** (`docs/`) ready for instant hosting on **GitHub Pages** — play on any PC or mobile browser!

---

## ✨ Key Features

- **100% FIDE Chess Rules**: Castling, En Passant, Underpromotions, 50-Move Rule, Insufficient Material (including same-color bishops), Threefold Repetition (Zobrist hashing), FEN import/export, and Standard Algebraic Notation (SAN) PGN export.
- **Embedded Smart AI Engine**: Iterative-deepening Negamax + Alpha-Beta Pruning + Quiescence Search + Transposition Table + Tapered Piece-Square Tables (10 calibrated difficulty levels, plus optional Stockfish UCI support on Windows).
- **Humanized AI Pacing**: Natural thinking time (`650ms–1700ms`) with live `🤖 Thinking...` status and **Premove queueing**.
- **Expertise Modes & Live Predictions**:
  - **🌱 Beginner (Guided)**: Danger Dots (`!`) on unsafe squares, live **Threat Radar** warnings for hanging pieces, and 2-step **Prediction Arrows** (solid cyan suggested move → dashed red predicted opponent reply).
  - **⚔️ Intermediate (Coach)**: Move grading, accuracy tracking, and on-demand predictions.
  - **👑 Master (Pure)**: Full tournament challenge with post-game analysis.
- **3D Tabletop Visuals & Audio**: Beveled wooden/obsidian 3D frame with gold trim, 4 switchable themes (`Royal Walnut`, `Emerald Club`, `Midnight Blue`, `Obsidian Gold`), sculpted Staunton pieces, capture particle bursts, checkmate fireworks, animated emoji toast banners, live evaluation advantage graph, and procedural acoustic wood/chime sound effects.
- **Real-Chess Controls**: Ticking **Chess Clocks** (`Casual`, `5+3 Blitz`, `10+5 Rapid`), Play as White / Black / 2-Player, **Resign** & **Offer Draw**, **Built-in Tactical Puzzle Trainer** (10 classic puzzles + streak counter), and **End-of-Game Summary**.

---

## 🖥️ Building & Running the Native C++17 App (Windows)

Supports **MSVC BuildTools (VS 2019/2022)** or **MinGW `g++`** automatically:

```bat
build.bat
```

This produces:
- `chess_coach_2d.exe` — 3D-styled Windows GUI application
- `chess_coach.exe` — Terminal CLI application

### Running the Automated Test Suite (131 Tests)
Includes Perft benchmarks (Startpos, Kiwipete, En Passant pin, Underpromotions), FIDE draw rules, SAN/PGN export, AI mate-in-1 & hanging-queen puzzles, Threat Radar, and Puzzle verification:

```bat
build_tests.bat
```

---

## 🌐 Hosting the Playable Web Version on GitHub Pages

1. Push this repository to GitHub.
2. Go to **Settings → Pages**.
3. Under **Build and deployment**, choose **Deploy from a branch** → Branch **`main`** → Folder **`/docs`** → **Save**.
4. Your playable web version will be live at `https://<your-username>.github.io/<repo-name>/`!
