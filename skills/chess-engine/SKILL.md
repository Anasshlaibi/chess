---
name: chess-engine
description: Rules, invariants, search architecture, and testing standards for both the C++17 engine (ChessEngine + SearchEngine) and JavaScript browser engine (docs/chess_app.js). Read before touching move generation, rules, evaluation, or search.
---

# Chess Engine Development — Chess Coach Pro

## 1. Non-Negotiable Principle
**Never sacrifice chess rule correctness for search speed.** Any optimization that alters Perft node counts or violates FIDE rules is a bug and must be reverted.

## 2. FIDE Rules Checklist (Must Hold in Both C++ and JS)
1. **Legal vs. Pseudo-Legal Moves**:
   - Pseudo-legal moves obey piece movement geometry and friendly-piece blocking.
   - Legal moves additionally guarantee the mover's own King is **not in check** after the move (including en-passant horizontal pin edge cases where removing *both* pawns exposes a rook/queen attack on the king!).
2. **Castling**:
   - King and corresponding Rook must never have moved; Rook must still exist on its starting corner (capturing a Rook revokes that castling right!).
   - All squares between King and Rook must be empty.
   - King cannot start in check, pass through an attacked square, or land in check.
3. **En Passant**:
   - Only valid on the single ply immediately following a 2-square pawn advance.
   - Capturing removes the opponent pawn on `(fromRow, toCol)`, not `(toRow, toCol)`.
4. **Promotion**:
   - Must generate all 4 underpromotions (`q`, `r`, `b`, `n`) in `allLegalMoves()` so Perft counts and underpromotion tactics (e.g., Knight fork promotions) work.
   - Reject a 5th promotion character on non-promotion moves.
5. **Draw Rules**:
   - **Stalemate**: 0 legal moves and not in check.
   - **50-Move Rule**: `halfmoveClock >= 100` (resets on pawn move or capture).
   - **Threefold Repetition**: Same board + turn + castling rights + en-passant state occurs 3 times (tracked via 64-bit Zobrist hash in C++ and `posKey()` in JS).
   - **Insufficient Material**: `K vs K`, `K+B vs K`, `K+N vs K`, and `K+B vs K+B` when both bishops sit on the **same square color** `(r + c) & 1`.
6. **Notation**:
   - **FEN**: 6-field standard (`placement turn castling ep halfmove fullmove`).
   - **SAN**: Must handle castling (`O-O`, `O-O-O`), captures (`x`), pawn capture file (`exd5`), piece disambiguation (`Nbd2`, `R1e2`, `Qh4e1`), promotions (`=Q`), check (`+`), and checkmate (`#`).

## 3. Search & Evaluation Architecture

### C++ `SearchEngine` (`include/SearchEngine.h`, `src/SearchEngine.cpp`)
- Operates on a fast 64-byte `FastBoard` synced from `ChessEngine`.
- Uses **Iterative Deepening** + **Negamax with Alpha-Beta Pruning** + **Check Extensions** + **Quiescence Search** (captures & promotions) + **65,536-entry Zobrist Transposition Table** (Exact/Lower/Upper bounds) + **MVV-LVA & Killer Move Ordering**.
- **Evaluation**: Tapered middlegame/endgame Piece-Square Tables (phase 0..24), bishop pair bonus, doubled pawn penalty, rook on open/semi-open file bonus.
- **Difficulty Levels (1..10)**: Controlled via depth (1..6), time budget (40..520ms), and root candidate noise (levels 1..6 only).
- **Mate Scores**: `MATE_SCORE (29000) - ply`, adjusted on TT store/probe so shorter mates are always preferred.

### Browser JS Engine (`docs/chess_app.js`)
- Currently uses depth 1–3 synchronous `alphaBeta()` without Quiescence Search or TT.
- **Required upgrades (Phase 2)**:
  - Move search into a dedicated **Web Worker** with cancellation token.
  - Add Quiescence Search, MVV-LVA ordering, and full PSTs so it never falls for horizon blunders.
  - Evaluate optional **Stockfish WASM** strictly for deep post-game/coach analysis while keeping the lightweight engine for fast gameplay.

## 4. Mandatory Verification After Any Engine Change
1. Run `cmd /c build_tests.bat` — all **Perft benchmarks** must match exact FIDE node counts:
   - Startpos: `D1=20, D2=400, D3=8902`
   - Kiwipete: `D1=48, D2=2039`
   - EP Pin (`8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1`): `D1=14, D2=191, D3=2812`
   - Promotions/Castling (`r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1`): `D1=6, D2=264`
2. Run mate-in-1, hanging-queen, and 10-level validity tests.
3. Never claim an ELO rating without benchmarked gauntlet evidence; label any estimate clearly as an estimate.
