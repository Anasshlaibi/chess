---
name: multiplayer-backend
description: Architecture, security, synchronization, and fair-play guidelines for online multiplayer, user accounts, ratings, and persistence (Phase 4). Read before designing or implementing any backend or online chess feature.
---

# Multiplayer & Backend — Chess Coach Pro

## 1. Current Status
Online multiplayer, user authentication, and server-side ratings are **not yet implemented** (scheduled for **Phase 4**). Never simulate multiplayer with fake local bots disguised as human opponents.

## 2. Architecture Evaluation (Supabase vs. Dedicated WebSocket Server)
Before implementing Phase 4, evaluate these two architectures against project goals:

| Option | Strengths | Trade-offs |
|---|---|---|
| **Supabase (Auth + Postgres + Realtime + Edge Functions)** | Fast setup, built-in OAuth/email auth, Row-Level Security (RLS), Realtime channels, Postgres persistence for games/ratings/profiles, free tier for portfolio/academic projects. | Edge Functions add ~50–150ms cold/round-trip latency for move validation; fine for Rapid/Classical/Blitz, less ideal for ultra-bullet (1+0) without persistent state. |
| **Node.js / TypeScript WebSocket Server + Postgres** | Sub-30ms move & clock broadcast, in-memory authoritative clock timers, clean reconnection state machine. | Requires hosting a persistent server (e.g., Fly.io, Render, Cloud Run) + managing auth & DB connections. |

**Recommended Strategy:** Use **Supabase** for Auth, Profiles, Game History, Ratings, and Private Room Discovery, with **server-validated move submission** (Edge Function or lightweight authoritative WebSocket/Cloud Run room service for strict real-time clocks).

## 3. Non-Negotiable Security & Server Authority Rules
1. **Never trust client game state**: Every submitted move (`gameId`, `moveUci`, `ply`) must be validated on the server against the authoritative FEN/move history using a shared FIDE validator.
2. **Enforce turn & identity**: Verify `auth.uid()` matches `white_player_id` or `black_player_id` AND matches the side to move.
3. **Prevent duplicate / out-of-order moves**: Use monotonic `ply` sequence numbers with a unique DB constraint `(game_id, ply)` or optimistic concurrency lock.
4. **Authoritative Clocks**: Store `last_move_at` (server timestamp), `white_time_ms`, and `black_time_ms` on the server. Compute elapsed time server-side on every move and timeout claim.
5. **Reconnection Safety**: Clients fetch full game snapshot (`fen`, `moves`, `clocks`, `status`) on reconnect and subscribe to realtime updates from the last acknowledged ply.
6. **Row-Level Security (RLS)**: Public rooms readable by participants/spectators; private rooms gated by invite token; users may never directly `UPDATE` their own rating or opponent's clock.

## 4. Ratings & Fair Play (Anti-Cheat)
- **Rating System**: Glicko-2 (preferred for accurate uncertainty/RD tracking) or Elo with provisional K-factor (`K=40` for first 30 games, `K=20` standard), tracked separately per time control (`Bullet`, `Blitz`, `Rapid`, `Classical`).
- **Fair Play Policy**: Never auto-ban a player based on a single high-accuracy game. Record transparent risk indicators (engine correlation over multiple games, consistent move-time anomalies, tab-switch heuristics) for manual review only.
