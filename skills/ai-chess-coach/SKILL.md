---
name: ai-chess-coach
description: Pedagogical and technical standards for Chess Coach Pro's move grading, Threat Radar, 2-step predictions, adaptive explanations, and long-term player improvement tracking.
---

# AI Chess Coach — Chess Coach Pro

## 1. Core Coaching Philosophy
Coaching must be **educational, honest, and grounded in real engine evaluation** — never random labels or fabricated explanations. Every critique should tell the player **what happened**, **why it matters**, and **what to play instead**.

## 2. Move Evaluation Methodology (`CoachAnalyzer`)
- Convert centipawn evaluations (from the mover's POV) to expected **Win%** via the Lichess logistic curve:
  `winPct(cp) = 50 + 50 * (2 / (1 + exp(-0.00368208 * clamp(cp, -1000, 1000))) - 1)`
- Compute **Win% Loss** (`max(0, winBefore - winAfter)`) and per-move **Accuracy**:
  `accuracy = clamp(103.1668 * exp(-0.04354 * winLoss) - 3.1669, 0, 100)`
- **Mate-Aware Overrides** (must take priority over raw centipawns):
  - Finding a new forced mate -> **Great** (100% accuracy).
  - Missing a forced mate and dropping below `+3.00` -> **Blunder**; staying winning -> **Mistake**.
  - Allowing opponent a forced mate -> **Blunder** ("Allows forced checkmate in N!").
- **9 Standardized Move Grades**:
  1. `Book` (`B`) — Known opening theory within opening window & `cpLoss <= 35`
  2. `Brilliant` (`!!`) — Sound sacrifice (`isLastMoveSacrifice()`) with `cpLoss <= 30` and `evalAfter >= -150`
  3. `Great` (`!`) — Engine's best move turning evaluation sharply (`>= +120 cp` swing) or finding forced mate
  4. `Perfect` (`★`) — Top engine move or `cpLoss <= 15` / `winLoss <= 1.5%`
  5. `Very Good` (`+`) — `cpLoss <= 45` & `winLoss <= 4.5%`
  6. `Good` (`✓`) — `cpLoss <= 95` & `winLoss <= 8.0%`
  7. `Not Good` (`?!`) — `cpLoss <= 180` & `winLoss <= 13.0%`
  8. `Bad` (`?`) — `cpLoss <= 320` & `winLoss <= 22.0%`
  9. `Blunder` (`??`) — Worse than above or hangs mate

## 3. Adaptive Coaching by Player Expertise

| Level | Real-Time Assistance | Explanation Focus |
|---|---|---|
| **Beginner** | **Danger Dots (`!`)** via `isMoveUnsafe()`, **Threat Radar** via `detectThreats()` with dashed red attack arrow, 2-step **Prediction Arrows** (`Predict / H`). | Plain-English concrete threats ("Black's Bishop on c5 can capture your Knight on f2!"), basic development, castling, and avoiding hanging pieces. |
| **Intermediate** | On-demand 2-step **Prediction Arrows**, blunder alerts with best-move green arrow, opening ECO identification. | Tactical motifs (forks, pins, back-rank), pawn structure, piece activity, and missed wins. |
| **Master** | Clean board during play; full post-move accuracy, eval graph, and best-line comparison. | Candidate-move comparison, subtle positional inaccuracies, endgame technique, and critical turning points. |

## 4. Rules for Future Coach Enhancements
- **Never fabricate analysis**: If deep analysis is still computing, show `"Reviewing..."` rather than guessing.
- **Show both sides**: Grade both White and Black moves in the move history so players learn from opponent mistakes too.
- **Real progress tracking (Phases 2–3)**: Store real accuracy, blunder frequency, opening results, and puzzle themes in persistent storage (`IndexedDB` / backend DB). Never display hardcoded placeholder statistics.
