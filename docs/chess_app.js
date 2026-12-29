// Chess Coach Pro 3D — Web Edition (GitHub Pages Ready, Zero Dependencies)
(() => {
  "use strict";

  const THEMES = [
    { id: "walnut",   name: "Classic Caramel", cls: "theme-walnut",   light: "#f3e0be", dark: "#a26e4b", from: "#e8ce86", to: "#f6de6c", sel: "#d2a64e" },
    { id: "emerald",  name: "Emerald Club",    cls: "theme-emerald",  light: "#eeeed2", dark: "#709252", from: "#d6e092", to: "#f6f669", sel: "#baca44" },
    { id: "midnight", name: "Midnight Blue",   cls: "theme-midnight", light: "#dee5ec", dark: "#5c7a9c", from: "#a4c6e2", to: "#74b6f0", sel: "#4c98e0" },
    { id: "obsidian", name: "Obsidian Gold",   cls: "theme-obsidian", light: "#eceae4", dark: "#686a76", from: "#ccc49c", to: "#e8d674", sel: "#ae9ad6" }
  ];

  const PUZZLES = [
    { title: "Back-Rank Knockout", theme: "Mate in 1", fen: "6k1/5ppp/8/8/8/8/5PPP/3R2K1 w - - 0 1", sol: "d1d8", hint: "The Black King is trapped behind its own pawns on rank 8!" },
    { title: "Scholar's Strike", theme: "Mate in 1", fen: "r1bqkb1r/pppp1ppp/2n2n2/4p2Q/2B1P3/8/PPPP1PPP/RNB1K1NR w KQkq - 4 4", sol: "h5f7", hint: "Both Queen and Bishop target f7!" },
    { title: "Royal Knight Fork", theme: "Knight Fork", fen: "q3k3/8/8/3N4/8/8/8/4K3 w - - 0 1", sol: "d5c7", hint: "Fork the King on e8 and Queen on a8!" },
    { title: "Queen & Bishop Battery", theme: "Mate in 1", fen: "5rk1/5ppp/8/8/6Q1/8/1B3PPP/6K1 w - - 0 1", sol: "g4g7", hint: "Your Bishop backs up the Queen on g7!" },
    { title: "Arabian Corner Mate", theme: "Mate in 1", fen: "7k/5N1p/8/8/8/8/8/6RK w - - 0 1", sol: "g1g8", hint: "Knight guards g8 and f7 — finish with the Rook!" },
    { title: "Smothered Mate", theme: "Mate in 1", fen: "6rk/6pp/8/4N3/8/8/8/6K1 w - - 0 1", sol: "e5f7", hint: "Deliver checkmate with the Knight!" },
    { title: "Double Rook Ladder", theme: "Mate in 1", fen: "4k3/R7/8/8/8/8/1R6/4K3 w - - 0 1", sol: "b2b8", hint: "Finish the ladder checkmate on rank 8!" },
    { title: "Queen Diagonal Fork", theme: "Winning Material", fen: "4k3/8/8/r7/8/8/8/3QK3 w - - 0 1", sol: "d1a4", hint: "Check on the a4-e8 diagonal while attacking the Rook on a5!" },
    { title: "Promotion Checkmate", theme: "Promotion Mate", fen: "5k2/3P1P2/5K2/8/8/8/8/8 w - - 0 1", sol: "d7d8q", hint: "Promote your d-pawn to a Queen!" },
    { title: "Free Queen Capture", theme: "Tactical Vision", fen: "4k3/8/8/3q4/8/2N5/8/4K3 w - - 0 1", sol: "c3d5", hint: "Capture the undefended Black Queen!" }
  ];

  const OPENINGS = [
    ["B90 Sicilian Najdorf", ["e2e4","c7c5","g1f3","d7d6","d2d4","c5d4","f3d4","g8f6","b1c3","a7a6"]],
    ["B20 Sicilian Defense", ["e2e4","c7c5"]],
    ["C70 Ruy Lopez (Morphy)", ["e2e4","e7e5","g1f3","b8c6","f1b5","a7a6"]],
    ["C60 Ruy Lopez", ["e2e4","e7e5","g1f3","b8c6","f1b5"]],
    ["C50 Italian Game", ["e2e4","e7e5","g1f3","b8c6","f1c4"]],
    ["C44 Scotch Game", ["e2e4","e7e5","g1f3","b8c6","d2d4"]],
    ["C20 King's Pawn Game", ["e2e4","e7e5"]],
    ["C00 French Defense", ["e2e4","e7e6"]],
    ["B10 Caro-Kann Defense", ["e2e4","c7c6"]],
    ["D30 Queen's Gambit Declined", ["d2d4","d7d5","c2c4","e7e6"]],
    ["D06 Queen's Gambit", ["d2d4","d7d5","c2c4"]],
    ["D02 London System", ["d2d4","d7d5","c1f4"]],
    ["E60 King's Indian Setup", ["d2d4","g8f6","c2c4","g7g6"]],
    ["A10 English Opening", ["c2c4"]],
    ["B00 King's Pawn Opening", ["e2e4"]],
    ["A40 Queen's Pawn Opening", ["d2d4"]]
  ];

  const PIECE_VAL = { p: 100, n: 320, b: 330, r: 500, q: 900, k: 20000 };
  const GLYPHS = { K: "♔", Q: "♕", R: "♖", B: "♗", N: "♘", P: "♙", k: "♚", q: "♛", r: "♜", b: "♝", n: "♞", p: "♟" };
  const PST_CENTER = [
    -20,-10,-10,-10,-10,-10,-10,-20,
    -10,  2,  4,  6,  6,  4,  2,-10,
    -10,  4, 14, 18, 18, 14,  4,-10,
    -10,  6, 18, 24, 24, 18,  6,-10,
    -10,  6, 18, 24, 24, 18,  6,-10,
    -10,  4, 14, 18, 18, 14,  4,-10,
    -10,  2,  4,  6,  6,  4,  2,-10,
    -20,-10,-10,-10,-10,-10,-10,-20
  ];

  // --- Web Audio Procedural Sound Engine ---
  class SoundFx {
    constructor() { this.muted = false; this.ctx = null; }
    ensure() {
      if (!this.ctx) {
        const AC = window.AudioContext || window.webkitAudioContext;
        if (AC) this.ctx = new AC();
      }
      if (this.ctx && this.ctx.state === "suspended") this.ctx.resume();
    }
    play(type) {
      if (this.muted) return;
      this.ensure();
      if (!this.ctx) return;
      const now = this.ctx.currentTime;
      const tone = (f1, f2, dur, vol, delay = 0, wave = "sine") => {
        const o = this.ctx.createOscillator();
        const g = this.ctx.createGain();
        o.type = wave;
        o.frequency.setValueAtTime(f1, now + delay);
        o.frequency.exponentialRampToValueAtTime(Math.max(30, f2), now + delay + dur);
        g.gain.setValueAtTime(0.001, now + delay);
        g.gain.linearRampToValueAtTime(vol, now + delay + 0.008);
        g.gain.exponentialRampToValueAtTime(0.001, now + delay + dur);
        o.connect(g); g.connect(this.ctx.destination);
        o.start(now + delay); o.stop(now + delay + dur + 0.02);
      };
      if (type === "move") { tone(210, 88, 0.085, 0.35, 0, "triangle"); }
      else if (type === "capture") { tone(165, 58, 0.12, 0.45, 0, "sawtooth"); tone(340, 120, 0.05, 0.2, 0, "square"); }
      else if (type === "castle") { tone(220, 95, 0.075, 0.32, 0, "triangle"); tone(250, 105, 0.075, 0.32, 0.08, "triangle"); }
      else if (type === "check") { tone(660, 660, 0.09, 0.25, 0); tone(987, 987, 0.14, 0.25, 0.09); }
      else if (type === "blunder") { tone(240, 155, 0.22, 0.28, 0, "sawtooth"); }
      else if (type === "notify") { tone(523, 784, 0.12, 0.20, 0); }
      else if (type === "gameover") { [523, 659, 784, 1046].forEach((f, i) => tone(f, f, 0.24, 0.22, i * 0.08)); }
    }
  }

  // --- Full FIDE Chess Rules Engine ---
  class ChessEngine {
    constructor() { this.reset(); }
    reset() { this.loadFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"); }
    clone() {
      const c = new ChessEngine();
      c.board = this.board.map(r => r.slice());
      c.turn = this.turn;
      c.castle = { ...this.castle };
      c.ep = this.ep ? [...this.ep] : null;
      c.halfmove = this.halfmove;
      c.fullmove = this.fullmove;
      c.history = this.history.slice();
      c.posKeys = this.posKeys.slice();
      return c;
    }
    loadFen(fen) {
      const parts = fen.trim().split(/\s+/);
      const rows = parts[0].split("/");
      this.board = Array.from({ length: 8 }, () => Array(8).fill(""));
      for (let r = 0; r < 8; r++) {
        let c = 0;
        for (const ch of rows[r]) {
          if (ch >= "1" && ch <= "8") c += parseInt(ch, 10);
          else this.board[r][c++] = ch;
        }
      }
      this.turn = parts[1] === "b" ? "b" : "w";
      const cs = parts[2] || "-";
      this.castle = { wk: cs.includes("K"), wq: cs.includes("Q"), bk: cs.includes("k"), bq: cs.includes("q") };
      this.ep = (parts[3] && parts[3] !== "-") ? [8 - parseInt(parts[3][1], 10), parts[3].charCodeAt(0) - 97] : null;
      this.halfmove = parseInt(parts[4] || "0", 10);
      this.fullmove = parseInt(parts[5] || "1", 10);
      this.history = [];
      this.posKeys = [this.posKey()];
    }
    toFen() {
      const rows = [];
      for (let r = 0; r < 8; r++) {
        let s = "", empty = 0;
        for (let c = 0; c < 8; c++) {
          if (!this.board[r][c]) empty++;
          else { if (empty) { s += empty; empty = 0; } s += this.board[r][c]; }
        }
        if (empty) s += empty;
        rows.push(s);
      }
      const cs = (this.castle.wk ? "K" : "") + (this.castle.wq ? "Q" : "") + (this.castle.bk ? "k" : "") + (this.castle.bq ? "q" : "") || "-";
      const ep = this.ep ? this.sqName(this.ep[0], this.ep[1]) : "-";
      return `${rows.join("/")} ${this.turn} ${cs} ${ep} ${this.halfmove} ${this.fullmove}`;
    }
    posKey() {
      return this.board.map(r => r.map(x => x || ".").join("")).join("/") + " " + this.turn + " " +
        (this.castle.wk ? "K" : "") + (this.castle.wq ? "Q" : "") + (this.castle.bk ? "k" : "") + (this.castle.bq ? "q" : "") +
        " " + (this.ep ? `${this.ep[0]},${this.ep[1]}` : "-");
    }
    colorOf(p) { return !p ? "" : (p === p.toUpperCase() ? "w" : "b"); }
    inBounds(r, c) { return r >= 0 && r < 8 && c >= 0 && c < 8; }
    sqName(r, c) { return String.fromCharCode(97 + c) + (8 - r); }
    parseSq(s) { return [8 - parseInt(s[1], 10), s.charCodeAt(0) - 97]; }
    findKing(col) {
      const k = col === "w" ? "K" : "k";
      for (let r = 0; r < 8; r++) for (let c = 0; c < 8; c++) if (this.board[r][c] === k) return [r, c];
      return [-1, -1];
    }
    isSquareAttacked(tr, tc, byCol) {
      const pr = byCol === "w" ? tr + 1 : tr - 1;
      const pawn = byCol === "w" ? "P" : "p";
      if (pr >= 0 && pr < 8) {
        if (tc > 0 && this.board[pr][tc - 1] === pawn) return true;
        if (tc < 7 && this.board[pr][tc + 1] === pawn) return true;
      }
      const kn = byCol === "w" ? "N" : "n";
      for (const [dr, dc] of [[-2,-1],[-2,1],[-1,-2],[-1,2],[1,-2],[1,2],[2,-1],[2,1]]) {
        const nr = tr + dr, nc = tc + dc;
        if (this.inBounds(nr, nc) && this.board[nr][nc] === kn) return true;
      }
      const rk = byCol === "w" ? "R" : "r", qn = byCol === "w" ? "Q" : "q", bs = byCol === "w" ? "B" : "b";
      for (const [dr, dc] of [[-1,0],[1,0],[0,-1],[0,1]]) {
        let nr = tr + dr, nc = tc + dc;
        while (this.inBounds(nr, nc)) {
          const p = this.board[nr][nc];
          if (p) { if (p === rk || p === qn) return true; break; }
          nr += dr; nc += dc;
        }
      }
      for (const [dr, dc] of [[-1,-1],[-1,1],[1,-1],[1,1]]) {
        let nr = tr + dr, nc = tc + dc;
        while (this.inBounds(nr, nc)) {
          const p = this.board[nr][nc];
          if (p) { if (p === bs || p === qn) return true; break; }
          nr += dr; nc += dc;
        }
      }
      const kg = byCol === "w" ? "K" : "k";
      for (let dr = -1; dr <= 1; dr++) for (let dc = -1; dc <= 1; dc++) {
        if (!dr && !dc) continue;
        const nr = tr + dr, nc = tc + dc;
        if (this.inBounds(nr, nc) && this.board[nr][nc] === kg) return true;
      }
      return false;
    }
    inCheck(col) {
      const [kr, kc] = this.findKing(col);
      return kr >= 0 && this.isSquareAttacked(kr, kc, col === "w" ? "b" : "w");
    }
    legalMovesFrom(r1, c1) {
      const src = this.board[r1][c1];
      if (!src || this.colorOf(src) !== this.turn) return [];
      const col = this.turn, opp = col === "w" ? "b" : "w";
      const lo = src.toLowerCase();
      const pseudo = [];
      const pushPromo = (r2, c2) => {
        if ((col === "w" && r2 === 0) || (col === "b" && r2 === 7)) {
          for (const pr of ["q","r","b","n"]) pseudo.push(this.sqName(r1,c1) + this.sqName(r2,c2) + pr);
        } else pseudo.push(this.sqName(r1,c1) + this.sqName(r2,c2));
      };
      if (lo === "p") {
        const dir = col === "w" ? -1 : 1, start = col === "w" ? 6 : 1;
        if (this.inBounds(r1 + dir, c1) && !this.board[r1 + dir][c1]) {
          pushPromo(r1 + dir, c1);
          if (r1 === start && !this.board[r1 + 2 * dir][c1]) pseudo.push(this.sqName(r1,c1) + this.sqName(r1 + 2 * dir, c1));
        }
        for (const dc of [-1, 1]) {
          const r2 = r1 + dir, c2 = c1 + dc;
          if (!this.inBounds(r2, c2)) continue;
          if (this.board[r2][c2] && this.colorOf(this.board[r2][c2]) === opp) pushPromo(r2, c2);
          else if (this.ep && this.ep[0] === r2 && this.ep[1] === c2) pseudo.push(this.sqName(r1,c1) + this.sqName(r2,c2));
        }
      } else if (lo === "n") {
        for (const [dr, dc] of [[-2,-1],[-2,1],[-1,-2],[-1,2],[1,-2],[1,2],[2,-1],[2,1]]) {
          const r2 = r1 + dr, c2 = c1 + dc;
          if (this.inBounds(r2, c2) && this.colorOf(this.board[r2][c2]) !== col) pseudo.push(this.sqName(r1,c1) + this.sqName(r2,c2));
        }
      } else if (lo === "b" || lo === "r" || lo === "q") {
        const dirs = lo === "b" ? [[-1,-1],[-1,1],[1,-1],[1,1]]
          : (lo === "r" ? [[-1,0],[1,0],[0,-1],[0,1]] : [[-1,-1],[-1,1],[1,-1],[1,1],[-1,0],[1,0],[0,-1],[0,1]]);
        for (const [dr, dc] of dirs) {
          let r2 = r1 + dr, c2 = c1 + dc;
          while (this.inBounds(r2, c2)) {
            if (!this.board[r2][c2]) pseudo.push(this.sqName(r1,c1) + this.sqName(r2,c2));
            else { if (this.colorOf(this.board[r2][c2]) === opp) pseudo.push(this.sqName(r1,c1) + this.sqName(r2,c2)); break; }
            r2 += dr; c2 += dc;
          }
        }
      } else if (lo === "k") {
        for (let dr = -1; dr <= 1; dr++) for (let dc = -1; dc <= 1; dc++) {
          if (!dr && !dc) continue;
          const r2 = r1 + dr, c2 = c1 + dc;
          if (this.inBounds(r2, c2) && this.colorOf(this.board[r2][c2]) !== col) pseudo.push(this.sqName(r1,c1) + this.sqName(r2,c2));
        }
        const row = col === "w" ? 7 : 0;
        if (r1 === row && c1 === 4 && !this.isSquareAttacked(row, 4, opp)) {
          const canK = col === "w" ? this.castle.wk : this.castle.bk;
          const canQ = col === "w" ? this.castle.wq : this.castle.bq;
          if (canK && !this.board[row][5] && !this.board[row][6] && !this.isSquareAttacked(row, 5, opp) && !this.isSquareAttacked(row, 6, opp))
            pseudo.push(this.sqName(row, 4) + this.sqName(row, 6));
          if (canQ && !this.board[row][1] && !this.board[row][2] && !this.board[row][3] && !this.isSquareAttacked(row, 3, opp) && !this.isSquareAttacked(row, 2, opp))
            pseudo.push(this.sqName(row, 4) + this.sqName(row, 2));
        }
      }
      return pseudo.filter(u => {
        const sim = this.clone();
        sim.applyRaw(u);
        return !sim.inCheck(col);
      });
    }
    allLegalMoves() {
      const out = [];
      for (let r = 0; r < 8; r++) for (let c = 0; c < 8; c++)
        if (this.board[r][c] && this.colorOf(this.board[r][c]) === this.turn)
          out.push(...this.legalMovesFrom(r, c));
      return out;
    }
    applyRaw(uci) {
      const [r1, c1] = this.parseSq(uci.slice(0, 2));
      const [r2, c2] = this.parseSq(uci.slice(2, 4));
      let piece = this.board[r1][c1];
      let captured = this.board[r2][c2];
      let isEp = false, isCastle = false;
      if (piece.toLowerCase() === "p" && c1 !== c2 && !captured) {
        isEp = true; captured = this.board[r1][c2]; this.board[r1][c2] = "";
      }
      if (uci.length === 5) piece = this.turn === "w" ? uci[4].toUpperCase() : uci[4].toLowerCase();
      if (piece.toLowerCase() === "k" && Math.abs(c2 - c1) === 2) {
        isCastle = true;
        if (c2 === 6) { this.board[r1][5] = this.board[r1][7]; this.board[r1][7] = ""; }
        else { this.board[r1][3] = this.board[r1][0]; this.board[r1][0] = ""; }
      }
      this.board[r2][c2] = piece; this.board[r1][c1] = "";
      if (r1 === 7 && c1 === 4) this.castle.wk = this.castle.wq = false;
      if (r1 === 0 && c1 === 4) this.castle.bk = this.castle.bq = false;
      if ((r1 === 7 && c1 === 7) || (r2 === 7 && c2 === 7)) this.castle.wk = false;
      if ((r1 === 7 && c1 === 0) || (r2 === 7 && c2 === 0)) this.castle.wq = false;
      if ((r1 === 0 && c1 === 7) || (r2 === 0 && c2 === 7)) this.castle.bk = false;
      if ((r1 === 0 && c1 === 0) || (r2 === 0 && c2 === 0)) this.castle.bq = false;
      this.ep = (piece.toLowerCase() === "p" && Math.abs(r2 - r1) === 2) ? [(r1 + r2) / 2, c1] : null;
      this.halfmove = (piece.toLowerCase() === "p" || captured) ? 0 : this.halfmove + 1;
      if (this.turn === "b") this.fullmove++;
      this.turn = this.turn === "w" ? "b" : "w";
      return { r1, c1, r2, c2, piece, captured, isEp, isCastle };
    }
    uciToSan(uci) {
      const [r1, c1] = this.parseSq(uci.slice(0, 2));
      const [r2, c2] = this.parseSq(uci.slice(2, 4));
      const p = this.board[r1][c1], lo = p.toLowerCase();
      const cap = !!this.board[r2][c2] || (lo === "p" && c1 !== c2);
      let san = "";
      if (lo === "k" && Math.abs(c2 - c1) === 2) san = c2 === 6 ? "O-O" : "O-O-O";
      else {
        if (lo === "p") { if (cap) san += String.fromCharCode(97 + c1) + "x"; }
        else {
          san += lo.toUpperCase();
          // Piece disambiguation (Nbd2, R1e2, etc.)
          let other = false, sameFile = false, sameRank = false;
          const targetSq = uci.slice(2, 4);
          for (let r = 0; r < 8; r++) for (let c = 0; c < 8; c++) {
            if (r === r1 && c === c1) continue;
            if (this.board[r][c] === p) {
              const ms = this.legalMovesFrom(r, c);
              if (ms.some(m => m.slice(2, 4) === targetSq)) {
                other = true;
                if (c === c1) sameFile = true;
                if (r === r1) sameRank = true;
              }
            }
          }
          if (other) {
            if (!sameFile) san += String.fromCharCode(97 + c1);
            else if (!sameRank) san += String(8 - r1);
            else san += String.fromCharCode(97 + c1) + String(8 - r1);
          }
          if (cap) san += "x";
        }
        san += uci.slice(2, 4);
        if (uci.length === 5) san += "=" + uci[4].toUpperCase();
      }
      const sim = this.clone(); sim.applyRaw(uci);
      if (sim.inCheck(sim.turn)) san += sim.allLegalMoves().length === 0 ? "#" : "+";
      return san;
    }
    makeMove(uci) {
      const legal = this.allLegalMoves();
      if (!legal.includes(uci)) return null;
      const san = this.uciToSan(uci);
      const snap = { board: this.board.map(r => r.slice()), turn: this.turn, castle: { ...this.castle }, ep: this.ep ? [...this.ep] : null, halfmove: this.halfmove, fullmove: this.fullmove };
      const info = this.applyRaw(uci);
      const rec = { uci, san, ...info, snap };
      this.history.push(rec);
      this.posKeys.push(this.posKey());
      return rec;
    }
    undo() {
      if (!this.history.length) return false;
      const m = this.history.pop();
      this.posKeys.pop();
      this.board = m.snap.board; this.turn = m.snap.turn; this.castle = m.snap.castle;
      this.ep = m.snap.ep; this.halfmove = m.snap.halfmove; this.fullmove = m.snap.fullmove;
      return true;
    }
    materialWhitePov() {
      let s = 0;
      for (let r = 0; r < 8; r++) for (let c = 0; c < 8; c++) {
        const p = this.board[r][c];
        if (!p || p.toLowerCase() === "k") continue;
        s += (this.colorOf(p) === "w" ? 1 : -1) * PIECE_VAL[p.toLowerCase()];
      }
      return s;
    }
    gameStatus() {
      if (this.allLegalMoves().length === 0) {
        if (this.inCheck(this.turn)) return this.turn === "w" ? "Checkmate - Black wins!" : "Checkmate - White wins!";
        return "Draw by stalemate.";
      }
      if (this.halfmove >= 100) return "Draw by 50-move rule.";
      const cur = this.posKeys[this.posKeys.length - 1];
      if (this.posKeys.filter(k => k === cur).length >= 3) return "Draw by threefold repetition.";
      const pieces = [];
      for (let r = 0; r < 8; r++) for (let c = 0; c < 8; c++) if (this.board[r][c] && this.board[r][c].toLowerCase() !== "k") pieces.push([this.board[r][c].toLowerCase(), (r + c) & 1]);
      if (pieces.length === 0 || (pieces.length === 1 && (pieces[0][0] === "b" || pieces[0][0] === "n")) ||
          (pieces.length === 2 && pieces[0][0] === "b" && pieces[1][0] === "b" && pieces[0][1] === pieces[1][1]))
        return "Draw by insufficient material.";
      return "";
    }
  }

  // --- Embedded Alpha-Beta AI + Threat Radar + 2-Step Predictions ---
  function evalBoardWhitePov(eng) {
    let score = 0;
    for (let r = 0; r < 8; r++) for (let c = 0; c < 8; c++) {
      const p = eng.board[r][c];
      if (!p) continue;
      const w = eng.colorOf(p) === "w", lo = p.toLowerCase();
      let v = PIECE_VAL[lo];
      if (lo === "p") v += (w ? (6 - r) : (r - 1)) * 12 + ((c === 3 || c === 4) ? 14 : 0);
      else if (lo !== "k") v += PST_CENTER[r * 8 + c];
      score += w ? v : -v;
    }
    return score;
  }

  function alphaBeta(eng, depth, alpha, beta, sideSign) {
    const moves = eng.allLegalMoves();
    if (moves.length === 0) return eng.inCheck(eng.turn) ? (-29000 - depth) : 0;
    if (depth === 0) return sideSign * evalBoardWhitePov(eng);
    moves.sort((a, b) => {
      const [ar2, ac2] = eng.parseSq(a.slice(2, 4)), [br2, bc2] = eng.parseSq(b.slice(2, 4));
      return (eng.board[br2][bc2] ? 1 : 0) - (eng.board[ar2][ac2] ? 1 : 0);
    });
    let best = -30000;
    for (const u of moves) {
      const child = eng.clone(); child.applyRaw(u);
      const val = -alphaBeta(child, depth - 1, -beta, -alpha, -sideSign);
      if (val > best) best = val;
      if (val > alpha) alpha = val;
      if (alpha >= beta) break;
    }
    return best;
  }

  function searchBest(eng, depth, noise = 0, withReply = false) {
    const moves = eng.allLegalMoves();
    if (!moves.length) return null;
    const sign = eng.turn === "w" ? 1 : -1;
    let bestMove = moves[0], bestScore = -30000, bestTrueScore = -30000;
    for (const u of moves) {
      const child = eng.clone(); child.applyRaw(u);
      const sc = -alphaBeta(child, Math.max(0, depth - 1), -30000, 30000, -sign);
      const noisy = sc + (noise > 0 ? (Math.random() * 2 - 1) * noise : 0);
      if (noisy > bestScore) { bestScore = noisy; bestMove = u; bestTrueScore = sc; }
    }
    let reply = "";
    if (withReply) {
      const after = eng.clone(); after.applyRaw(bestMove);
      if (!after.gameStatus()) {
        const rep = searchBest(after, Math.max(1, depth - 1), 0, false);
        if (rep) reply = rep.move;
      }
    }
    return { move: bestMove, reply, cpWhite: sign * bestTrueScore };
  }

  function detectThreats(eng, victimCol) {
    const opp = victimCol === "w" ? "b" : "w";
    const probe = eng.clone(); probe.turn = opp;
    const oppMoves = probe.allLegalMoves();
    const threats = [];
    const names = { p: "Pawn", n: "Knight", b: "Bishop", r: "Rook", q: "Queen" };
    for (let r = 0; r < 8; r++) for (let c = 0; c < 8; c++) {
      const v = eng.board[r][c];
      if (!v || eng.colorOf(v) !== victimCol || v.toLowerCase() === "k") continue;
      const vVal = PIECE_VAL[v.toLowerCase()];
      const defended = eng.isSquareAttacked(r, c, victimCol);
      let bestAtk = 10000, ar = -1, ac = -1, aLo = "";
      for (const m of oppMoves) {
        const [r1, c1] = eng.parseSq(m.slice(0, 2)), [r2, c2] = eng.parseSq(m.slice(2, 4));
        if (r2 === r && c2 === c) {
          const av = PIECE_VAL[eng.board[r1][c1].toLowerCase()];
          if (av < bestAtk) { bestAtk = av; ar = r1; ac = c1; aLo = eng.board[r1][c1].toLowerCase(); }
        }
      }
      if (ar >= 0) {
        const risk = defended ? (vVal - bestAtk) : vVal;
        if (risk >= 100) threats.push({
          ar, ac, vr: r, vc: c, risk,
          text: `${opp === "w" ? "White's" : "Black's"} ${names[aLo]} on ${eng.sqName(ar, ac)} can capture your ${names[v.toLowerCase()]} on ${eng.sqName(r, c)}!`
        });
      }
    }
    threats.sort((a, b) => b.risk - a.risk);
    return threats;
  }

  function isMoveUnsafe(eng, uci) {
    const [r2, c2] = eng.parseSq(uci.slice(2, 4));
    const mover = eng.turn;
    const capVal = eng.board[r2][c2] ? PIECE_VAL[eng.board[r2][c2].toLowerCase()] : 0;
    const next = eng.clone(); next.applyRaw(uci);
    if (next.gameStatus()) return false;
    const landedVal = PIECE_VAL[next.board[r2][c2].toLowerCase()];
    const defended = next.isSquareAttacked(r2, c2, mover);
    for (const om of next.allLegalMoves()) {
      const [or1, oc1] = next.parseSq(om.slice(0, 2)), [or2, oc2] = next.parseSq(om.slice(2, 4));
      if (or2 === r2 && oc2 === c2) {
        const av = PIECE_VAL[next.board[or1][oc1].toLowerCase()];
        if ((defended ? (landedVal - av - capVal) : (landedVal - capVal)) >= 100) return true;
      }
    }
    return false;
  }

  // --- App State ---
  const engine = new ChessEngine();
  const viewEngine = new ChessEngine();
  const sound = new SoundFx();
  const canvas = document.getElementById("chessCanvas");
  const ctx = canvas.getContext("2d");
  const graphCanvas = document.getElementById("evalGraphCanvas");
  const gCtx = graphCanvas.getContext("2d");

  let config = { expertise: "beginner", side: "white", time: "casual" };
  let themeIdx = 0, flipped = false, botEnabled = true, botColor = "b", botThinking = false;
  let puzzleMode = false, puzzleIdx = 0, puzzleStreak = 0, puzzleSolved = false;
  let gameOver = false, selected = null, legalTargets = new Map(), unsafeTargets = new Set();
  let premoveUci = "", hintArrow = "", replyArrow = "", bestArrow = "";
  let activeThreats = [], evalHistory = [0], notes = [], badgeAnim = null;
  let anim = null, particles = [], fireworks = [], promoPending = null;
  let clocks = { w: 0, b: 0, inc: 0, running: false, last: 0 };
  let reviewPly = -1; // -1 = live position
  let gameGen = 1;

  // --- Background Stockfish MultiPV-2 Worker ---
  let sfWorker = null, sfAvailable = false, sfJobId = 0;
  const sfPending = new Map();
  try {
    sfWorker = new Worker("engine-worker.js");
    sfWorker.onmessage = e => {
      const m = e.data || {};
      if (m.type === "ready") {
        sfAvailable = m.engine === "Stockfish";
        $("engineBadge").textContent = sfAvailable ? "Stockfish NNUE • MultiPV-2" : "Built-in Local AI";
      } else if (m.type === "result" && sfPending.has(m.id)) {
        const resolve = sfPending.get(m.id);
        sfPending.delete(m.id);
        resolve(m.result);
      }
    };
  } catch (err) {
    sfAvailable = false;
  }

  function analyzePositionAsync(fen, whiteToMove, depth = 11, multiPv = 2) {
    if (sfAvailable && sfWorker) {
      return new Promise(resolve => {
        const id = ++sfJobId;
        sfPending.set(id, resolve);
        sfWorker.postMessage({ type: "analyze", id, fen, whiteToMove, depth, multiPv });
      });
    }
    const tmp = new ChessEngine(); tmp.loadFen(fen);
    const local = searchBest(tmp, 2, 0, true);
    return Promise.resolve(local ? {
      engine: "Local", valid: true, bestMove: local.move, predictedReply: local.reply,
      cpWhite: local.cpWhite, isMate: false, mateIn: 0, depth: 2,
      hasSecondBest: false, secondBestCpWhite: 0, secondBestIsMate: false, secondBestMateIn: 0
    } : { valid: false });
  }

  function activeBoard() { return reviewPly >= 0 ? viewEngine : engine; }

  function setReviewPly(ply) {
    if (!notes.length || ply < 0 || ply >= notes.length - 1) {
      reviewPly = -1;
    } else {
      reviewPly = ply;
      viewEngine.loadFen(notes[ply].fenAfter);
      const n = notes[ply];
      if (n.grade) {
        $("gradeBadge").textContent = n.grade;
        $("gradeBadge").style.background = n.color || "#334155";
        $("coachNote").textContent = n.msg || `${n.san} (${n.grade})`;
      }
      bestArrow = (n.bestMove && n.bestMove !== n.uci) ? n.bestMove : "";
      badgeAnim = (n.sym && n.r2 != null) ? { r: n.r2, c: n.c2, sym: n.sym, color: n.color } : null;
    }
    selected = null; legalTargets.clear(); unsafeTargets.clear();
    updateUI();
  }

  const $ = id => document.getElementById(id);

  function showToast(text, color = "#38bdf8") {
    const el = $("toastBanner");
    el.textContent = text;
    el.style.borderColor = color;
    el.classList.remove("hidden");
    clearTimeout(el._t);
    el._t = setTimeout(() => el.classList.add("hidden"), 2500);
  }

  function detectOpening(hist) {
    const ucis = hist.map(h => h.uci);
    for (const [name, seq] of OPENINGS) {
      if (ucis.length >= seq.length && seq.every((m, i) => ucis[i] === m)) return name;
    }
    return "Starting Position";
  }

  // Chess.com Expected Points Model (0.00 .. 1.00) + 11 Authentic Move Grades
  function scoreToExpectedPoints(cpMover, isMate, mateInMover) {
    if (isMate) return mateInMover > 0 ? 1.0 : 0.0;
    const cl = Math.max(-1000, Math.min(1000, cpMover));
    return Math.max(0, Math.min(1, 0.5 + 0.5 * (2 / (1 + Math.exp(-0.00368208 * cl)) - 1)));
  }

  function classifyMove(opts) {
    const epBefore = scoreToExpectedPoints(opts.beforeCp, opts.beforeMate, opts.beforeMateIn);
    const epAfter  = scoreToExpectedPoints(opts.afterCp,  opts.afterMate,  opts.afterMateIn);
    const epLost   = Math.max(0, epBefore - epAfter);
    const wlPct    = epLost * 100;
    const acc      = opts.legalCount <= 1 ? 100 : Math.max(0, Math.min(100, 103.1668 * Math.exp(-0.04354 * wlPct) - 3.1669));
    const isBest   = !!opts.bestMove && opts.playedUci === opts.bestMove;
    const epGap2   = opts.hasSecond ? Math.max(0, epBefore - scoreToExpectedPoints(opts.secondCp, opts.secondMate, opts.secondMateIn)) : 0;

    if (opts.legalCount <= 1)
      return { label: "Forced", sym: "□", color: "#64748b", acc: 100, msg: "Forced move — only legal option." };
    if (!opts.afterMate && opts.isBook && epLost <= 0.03)
      return { label: "Book", sym: "B", color: "#a88862", acc: 100, msg: "Book move — known opening theory." };
    if (opts.isSacrifice && (isBest || epLost <= 0.02) && epBefore < 0.85 && epAfter >= 0.45)
      return { label: "Brilliant", sym: "!!", color: "#14b8a6", acc: 100, msg: "Brilliant sacrifice! Sound tactical vision." };
    if (opts.afterMate && opts.afterMateIn > 0 && (!opts.beforeMate || opts.beforeMateIn <= 0))
      return { label: "Great", sym: "!", color: "#3b82f6", acc: 100, msg: `Great move! Forced checkmate in ${opts.afterMateIn}.` };
    if ((isBest || epLost <= 0.015) && opts.hasSecond && epGap2 >= 0.18)
      return { label: "Great", sym: "!", color: "#3b82f6", acc: 100, msg: `Great move! Only winning move (+${Math.round(epGap2 * 100)}% over 2nd best).` };
    if (!opts.beforeMate && opts.afterMate && opts.afterMateIn < 0)
      return { label: "Blunder", sym: "??", color: "#dc2626", acc, msg: `Blunder! Allows forced checkmate in ${Math.abs(opts.afterMateIn)}.` };
    if (opts.beforeMate && opts.beforeMateIn > 0 && (!opts.afterMate || opts.afterMateIn <= 0)) {
      return epAfter >= 0.45
        ? { label: "Miss", sym: "✕", color: "#f43f5e", acc, msg: "Miss! You missed a forced checkmate." }
        : { label: "Blunder", sym: "??", color: "#dc2626", acc, msg: "Blunder! Missed forced checkmate and lost the advantage." };
    }
    if (epBefore >= 0.80 && epLost >= 0.15 && epAfter >= 0.45)
      return { label: "Miss", sym: "✕", color: "#f43f5e", acc, msg: "Miss! You missed a winning continuation." };
    if (isBest || epLost <= 0.005)
      return { label: "Best", sym: "★", color: "#22c55e", acc, msg: "Best move! Top Stockfish choice." };
    if (epLost <= 0.02)
      return { label: "Excellent", sym: "+", color: "#4ade80", acc, msg: "Excellent — nearly as strong as the best line." };
    if (epLost <= 0.05)
      return { label: "Good", sym: "✓", color: "#609664", acc, msg: "Good, solid playable move." };
    if (epLost <= 0.10)
      return { label: "Inaccuracy", sym: "?!", color: "#f59e0b", acc, msg: "Inaccuracy — slightly imprecise." };
    if (epLost <= 0.20)
      return { label: "Mistake", sym: "?", color: "#ea580c", acc, msg: "Mistake — drops noticeable winning chances." };
    return { label: "Blunder", sym: "??", color: "#dc2626", acc, msg: "Blunder — severe drop in winning chances!" };
  }

  function updateUI() {
    const th = THEMES[themeIdx];
    $("boardFrame").className = "board-frame " + th.cls;
    $("themeBadge").textContent = th.name;
    $("sidebarTitle").textContent = puzzleMode ? "Puzzle Trainer" : "Chess Coach Pro 3D";
    $("openingLabel").textContent = puzzleMode
      ? `Theme: ${PUZZLES[puzzleIdx].theme} • Streak: ${puzzleStreak} 🔥`
      : `Opening: ${detectOpening(engine.history)}`;

    const lastEval = evalHistory[evalHistory.length - 1] || 0;
    const pct = Math.max(4, Math.min(96, 50 + (lastEval / 800) * 50));
    $("evalWhiteFill").style.height = (flipped ? 100 - pct : pct) + "%";
    $("evalBarLabel").textContent = (lastEval >= 0 ? "+" : "") + (lastEval / 100).toFixed(1);
    $("evalSummary").textContent = `Eval: ${(lastEval >= 0 ? "+" : "") + (lastEval / 100).toFixed(2)}`;

    const wNotes = notes.filter((_, i) => i % 2 === 0 && notes[i].acc != null);
    const bNotes = notes.filter((_, i) => i % 2 === 1 && notes[i].acc != null);
    const wAcc = wNotes.length ? (wNotes.reduce((a, b) => a + b.acc, 0) / wNotes.length) : 100;
    const bAcc = bNotes.length ? (bNotes.reduce((a, b) => a + b.acc, 0) / bNotes.length) : 100;
    $("accSummary").textContent = `Accuracy — W: ${wAcc.toFixed(0)}% | B: ${bAcc.toFixed(0)}%`;

    // Profile bars
    const topCol = flipped ? "w" : "b", botCol = flipped ? "b" : "w";
    const expLabel = config.expertise[0].toUpperCase() + config.expertise.slice(1);
    const lvl = config.expertise === "beginner" ? 2 : (config.expertise === "intermediate" ? 5 : 8);
    $("topName").textContent = puzzleMode ? "🧩 Tactical Puzzle"
      : (botEnabled && topCol === botColor ? `🤖 AI Coach Bot (Lv ${lvl})` : `${topCol === "w" ? "♔" : "♚"} You (${expLabel})`);
    $("botName").textContent = puzzleMode ? `🔥 Streak: ${puzzleStreak}`
      : (botEnabled && botCol === botColor ? `🤖 AI Coach Bot (Lv ${lvl})` : `${botCol === "w" ? "♔" : "♚"} You (${expLabel})`);
    $("topThinking").classList.toggle("hidden", !(botThinking && topCol === botColor));
    $("topProfileBar").classList.toggle("active-turn", !gameOver && engine.turn === topCol);
    $("botProfileBar").classList.toggle("active-turn", !gameOver && engine.turn === botCol);

    const fmtClk = ms => {
      const s = Math.max(0, Math.ceil(ms / 1000));
      return `${String(Math.floor(s / 60)).padStart(2, "0")}:${String(s % 60).padStart(2, "0")}`;
    };
    const showClk = config.time !== "casual" && !puzzleMode;
    $("topClock").classList.toggle("hidden", !showClk);
    $("botClock").classList.toggle("hidden", !showClk);
    if (showClk) {
      $("topClock").textContent = fmtClk(clocks[topCol]);
      $("botClock").textContent = fmtClk(clocks[botCol]);
      $("topClock").classList.toggle("low-time", clocks[topCol] < 30000);
      $("botClock").classList.toggle("low-time", clocks[botCol] < 30000);
    }

    // Captured pieces & material advantage strip
    const matDiff = activeBoard().materialWhitePov();
    const capsBy = col => {
      const targetOpp = col === "w" ? "b" : "w";
      const s = engine.history.filter(m => m.captured && engine.colorOf(m.captured) === targetOpp)
        .map(m => GLYPHS[m.captured]).join("");
      const adv = col === "w" ? matDiff : -matDiff;
      return s + (adv >= 100 ? ` +${Math.floor(adv / 100)}` : "");
    };
    $("topCaptured").textContent = puzzleMode ? "" : capsBy(topCol);
    $("botCaptured").textContent = puzzleMode ? "" : capsBy(botCol);

    // Move list (clickable ply scrubbing + evaluation for BOTH White and Black!)
    const ml = $("moveList");
    ml.innerHTML = "";
    for (let i = 0; i < notes.length; i += 2) {
      const row = document.createElement("div");
      row.className = "move-row";
      const wM = notes[i], bM = notes[i + 1];
      const mkTok = (m, idx) => {
        if (!m) return "";
        const activeCls = reviewPly === idx ? " active-ply" : "";
        const badge = m.grade ? `<span style="color:${m.color};font-weight:700;font-size:11px">[${m.grade}]</span>` : "";
        return `<span class="move-tok${activeCls}" data-ply="${idx}"><b>${m.san}</b> ${badge}</span>`;
      };
      row.innerHTML = `<span>${i / 2 + 1}. ${mkTok(wM, i)} ${mkTok(bM, i + 1)}</span>`;
      ml.appendChild(row);
    }
    if (reviewPly < 0) ml.scrollTop = ml.scrollHeight;
    drawEvalGraph();
  }

  function drawEvalGraph() {
    const w = graphCanvas.width, h = graphCanvas.height;
    gCtx.clearRect(0, 0, w, h);
    gCtx.strokeStyle = "rgba(148,163,184,0.35)";
    gCtx.beginPath(); gCtx.moveTo(4, h / 2); gCtx.lineTo(w - 4, h / 2); gCtx.stroke();
    if (evalHistory.length < 2) return;
    gCtx.beginPath();
    evalHistory.forEach((v, i) => {
      const x = 4 + (w - 8) * (i / (evalHistory.length - 1));
      const y = h / 2 - Math.max(-1, Math.min(1, v / 600)) * (h * 0.42);
      if (i === 0) gCtx.moveTo(x, y); else gCtx.lineTo(x, y);
    });
    gCtx.strokeStyle = "#38bdf8"; gCtx.lineWidth = 2; gCtx.stroke();
  }

  function drawArrow(r1, c1, r2, c2, sq, color, dashed = false) {
    const vc1 = flipped ? 7 - c1 : c1, vr1 = flipped ? 7 - r1 : r1;
    const vc2 = flipped ? 7 - c2 : c2, vr2 = flipped ? 7 - r2 : r2;
    const x1 = (vc1 + 0.5) * sq, y1 = (vr1 + 0.5) * sq;
    const x2 = (vc2 + 0.5) * sq, y2 = (vr2 + 0.5) * sq;
    const ang = Math.atan2(y2 - y1, x2 - x1), head = sq * 0.28;
    ctx.save();
    ctx.strokeStyle = color; ctx.fillStyle = color;
    ctx.lineWidth = sq * (dashed ? 0.095 : 0.115);
    ctx.lineCap = "round";
    if (dashed) ctx.setLineDash([sq * 0.18, sq * 0.13]);
    ctx.beginPath(); ctx.moveTo(x1, y1);
    ctx.lineTo(x2 - Math.cos(ang) * head * 0.7, y2 - Math.sin(ang) * head * 0.7);
    ctx.stroke();
    ctx.setLineDash([]);
    ctx.beginPath();
    ctx.moveTo(x2, y2);
    ctx.lineTo(x2 - head * Math.cos(ang - 0.5), y2 - head * Math.sin(ang - 0.5));
    ctx.lineTo(x2 - head * Math.cos(ang + 0.5), y2 - head * Math.sin(ang + 0.5));
    ctx.closePath(); ctx.fill();
    ctx.restore();
  }

  // Bold, chunky, glossy vector piece renderer matching the reference artwork 1:1
  function drawPiece(p, x, y, sq, lift = 0) {
    const isW = p === p.toUpperCase();
    const kind = p.toLowerCase();
    ctx.save();
    const cx = x + sq * 0.5, cy = y + sq * 0.5;
    const s = sq / 100;

    // Grounded soft shadow
    ctx.fillStyle = `rgba(0,0,0,${Math.max(0.18, 0.34 - lift * 0.12)})`;
    ctx.beginPath();
    ctx.ellipse(cx + (3.5 + lift * 6) * s, cy + (37 + lift * 6) * s, 34 * s, (6 + lift * 2) * s, 0, 0, Math.PI * 2);
    ctx.fill();

    ctx.translate(cx, cy - lift * sq * 0.12);
    const sc = s * (1 + lift * 0.12);
    ctx.scale(sc, sc);

    const grad = ctx.createLinearGradient(-34, -42, 34, 38);
    if (isW) { grad.addColorStop(0, "#f8f6ee"); grad.addColorStop(0.55, "#ebe7da"); grad.addColorStop(1, "#cec8b8"); }
    else     { grad.addColorStop(0, "#444a56"); grad.addColorStop(0.55, "#2c3038"); grad.addColorStop(1, "#1a1d24"); }

    const strokeCol = isW ? "#262424" : "#101216";
    const hiCol = isW ? "rgba(255,255,255,0.88)" : "rgba(158,168,186,0.58)";

    ctx.fillStyle = grad;
    ctx.strokeStyle = strokeCol;
    ctx.lineWidth = 7.6;
    ctx.lineJoin = "round";
    ctx.lineCap = "round";

    const drawHighlightArc = (hx, hy, hr, a1, a2) => {
      ctx.save();
      ctx.strokeStyle = hiCol;
      ctx.lineWidth = 3.0;
      ctx.beginPath(); ctx.arc(hx, hy, hr, a1, a2); ctx.stroke();
      ctx.restore();
    };

    if (kind === "p") {
      ctx.beginPath();
      ctx.moveTo(-31, 34);
      ctx.bezierCurveTo(-31, 18, -22, 5, -14, -2);
      ctx.bezierCurveTo(-22, -9, -23, -28, 1, -36);
      ctx.bezierCurveTo(23, -28, 22, -9, 14, -2);
      ctx.bezierCurveTo(22, 5, 31, 18, 31, 34);
      ctx.bezierCurveTo(16, 39, -16, 39, -31, 34);
      ctx.closePath(); ctx.fill(); ctx.stroke();
      ctx.save();
      ctx.strokeStyle = isW ? "rgba(170,164,150,0.6)" : "rgba(140,150,168,0.6)";
      ctx.lineWidth = 2.4;
      ctx.beginPath(); ctx.moveTo(-12, -2); ctx.lineTo(12, -2); ctx.stroke();
      ctx.restore();
      drawHighlightArc(-4, -21, 9, Math.PI * 1.05, Math.PI * 1.48);
    } else if (kind === "r") {
      ctx.beginPath();
      ctx.moveTo(-31, 34); ctx.lineTo(-27, 23); ctx.lineTo(-23, -12); ctx.lineTo(-29, -16);
      ctx.lineTo(-29, -34); ctx.lineTo(-15, -34); ctx.lineTo(-15, -24); ctx.lineTo(-7, -24);
      ctx.lineTo(-7, -34); ctx.lineTo(7, -34); ctx.lineTo(7, -24); ctx.lineTo(15, -24);
      ctx.lineTo(15, -34); ctx.lineTo(29, -34); ctx.lineTo(29, -16); ctx.lineTo(23, -12);
      ctx.lineTo(27, 23); ctx.lineTo(31, 34);
      ctx.bezierCurveTo(16, 39, -16, 39, -31, 34);
      ctx.closePath(); ctx.fill(); ctx.stroke();
      ctx.save();
      ctx.strokeStyle = hiCol; ctx.lineWidth = 3.0;
      ctx.beginPath(); ctx.moveTo(-16, -6); ctx.lineTo(-18, 22); ctx.stroke();
      ctx.restore();
    } else if (kind === "n") {
      ctx.beginPath();
      ctx.moveTo(-29, 34);
      ctx.bezierCurveTo(-27, 18, -18, 6, -11, 0);
      ctx.bezierCurveTo(-18, 3, -26, 6, -35, -6);
      ctx.bezierCurveTo(-37, -15, -28, -26, -7, -33);
      ctx.lineTo(-7, -41); ctx.lineTo(5, -33);
      ctx.bezierCurveTo(22, -30, 33, -14, 30, 34);
      ctx.bezierCurveTo(15, 39, -15, 39, -29, 34);
      ctx.closePath(); ctx.fill(); ctx.stroke();
      ctx.fillStyle = isW ? strokeCol : "rgba(175,185,202,0.85)";
      ctx.beginPath(); ctx.arc(-16, -18, 3.2, 0, Math.PI * 2); ctx.fill();
      drawHighlightArc(-10, -13, 14, Math.PI * 1.12, Math.PI * 1.52);
    } else if (kind === "b") {
      ctx.beginPath();
      ctx.moveTo(-29, 34);
      ctx.bezierCurveTo(-33, 14, -29, -10, -12, -28);
      ctx.bezierCurveTo(-5, -34, 2, -37, 6, -24);
      ctx.bezierCurveTo(0, -13, -6, -3, 8, 7);
      ctx.bezierCurveTo(16, 7, 20, -3, 18, -19);
      ctx.bezierCurveTo(29, -4, 32, 16, 29, 34);
      ctx.bezierCurveTo(15, 39, -15, 39, -29, 34);
      ctx.closePath(); ctx.fill(); ctx.stroke();
      ctx.beginPath(); ctx.arc(0.5, -38.5, 6.5, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      drawHighlightArc(-8, -3, 16, Math.PI * 0.95, Math.PI * 1.38);
    } else if (kind === "q") {
      ctx.beginPath();
      ctx.moveTo(-28, 34);
      ctx.bezierCurveTo(-33, 14, -35, -2, -36, -16);
      ctx.lineTo(-16, 4); ctx.lineTo(0, -24); ctx.lineTo(16, 4); ctx.lineTo(36, -16);
      ctx.bezierCurveTo(35, -2, 33, 14, 28, 34);
      ctx.bezierCurveTo(15, 39, -15, 39, -28, 34);
      ctx.closePath(); ctx.fill(); ctx.stroke();
      for (const [bx, by] of [[-36, -20], [0, -30], [36, -20]]) {
        ctx.beginPath(); ctx.arc(bx, by, 7, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      }
      drawHighlightArc(-12, 16, 12, Math.PI * 0.95, Math.PI * 1.35);
    } else if (kind === "k") {
      ctx.beginPath();
      ctx.moveTo(-6, -20); ctx.lineTo(-6, -30); ctx.lineTo(-15, -30); ctx.lineTo(-15, -40);
      ctx.lineTo(-6, -40); ctx.lineTo(-6, -47); ctx.lineTo(6, -47); ctx.lineTo(6, -40);
      ctx.lineTo(15, -40); ctx.lineTo(15, -30); ctx.lineTo(6, -30); ctx.lineTo(6, -20);
      ctx.closePath(); ctx.fill(); ctx.stroke();

      ctx.beginPath();
      ctx.moveTo(-28, 34);
      ctx.bezierCurveTo(-36, 16, -42, 0, -37, -15);
      ctx.bezierCurveTo(-32, -25, -12, -25, 0, -11);
      ctx.bezierCurveTo(12, -25, 32, -25, 37, -15);
      ctx.bezierCurveTo(42, 0, 36, 16, 28, 34);
      ctx.bezierCurveTo(15, 39, -15, 39, -28, 34);
      ctx.closePath(); ctx.fill(); ctx.stroke();
      drawHighlightArc(-18, -2, 14, Math.PI * 0.95, Math.PI * 1.42);
    }
    ctx.restore();
  }

  function render(now) {
    const sq = canvas.width / 8;
    const th = THEMES[themeIdx];
    const brd = activeBoard();
    const last = reviewPly >= 0 ? engine.history[reviewPly] : engine.history[engine.history.length - 1];
    const inChk = brd.inCheck(brd.turn);
    const [kr, kc] = brd.findKing(brd.turn);
    const pm = premoveUci ? [...engine.parseSq(premoveUci.slice(0, 2)), ...engine.parseSq(premoveUci.slice(2, 4))] : null;

    for (let vr = 0; vr < 8; vr++) for (let vc = 0; vc < 8; vc++) {
      const br = flipped ? 7 - vr : vr, bc = flipped ? 7 - vc : vc;
      const x = vc * sq, y = vr * sq;
      let fill = (br + bc) % 2 === 0 ? th.light : th.dark;
      if (last && br === last.r2 && bc === last.c2) fill = th.to;
      else if (last && br === last.r1 && bc === last.c1) fill = th.from;
      if (selected && br === selected[0] && bc === selected[1]) fill = th.sel;
      if (pm && ((br === pm[0] && bc === pm[1]) || (br === pm[2] && bc === pm[3]))) fill = "#c34c56";
      if (inChk && br === kr && bc === kc) fill = "#dc3a3a";

      const g = ctx.createLinearGradient(x, y, x + sq, y + sq);
      g.addColorStop(0, fill); g.addColorStop(1, fill);
      ctx.fillStyle = g;
      ctx.fillRect(x, y, sq, sq);
      // Subtle 3D square bevel
      ctx.fillStyle = "rgba(255,255,255,0.06)"; ctx.fillRect(x, y, sq, 2);
      ctx.fillStyle = "rgba(0,0,0,0.07)"; ctx.fillRect(x, y + sq - 2, sq, 2);

      if (vc === 0) {
        ctx.fillStyle = (br + bc) % 2 === 0 ? th.dark : th.light;
        ctx.font = "bold 11px Segoe UI"; ctx.textAlign = "left"; ctx.textBaseline = "top";
        ctx.fillText(String(8 - br), x + 4, y + 3);
      }
      if (vr === 7) {
        ctx.fillStyle = (br + bc) % 2 === 0 ? th.dark : th.light;
        ctx.font = "bold 11px Segoe UI"; ctx.textAlign = "right"; ctx.textBaseline = "bottom";
        ctx.fillText(String.fromCharCode(97 + bc), x + sq - 4, y + sq - 3);
      }
    }

    // Threat Radar pulsing ring + dashed arrow
    if (activeThreats.length && !hintArrow) {
      const t = activeThreats[0];
      const vtc = flipped ? 7 - t.vc : t.vc, vtr = flipped ? 7 - t.vr : t.vr;
      const pulse = 0.5 + 0.5 * Math.sin(now * 0.008);
      ctx.strokeStyle = `rgba(245,158,11,${0.45 + pulse * 0.5})`;
      ctx.lineWidth = 4;
      ctx.beginPath(); ctx.arc((vtc + 0.5) * sq, (vtr + 0.5) * sq, sq * 0.44, 0, Math.PI * 2); ctx.stroke();
      drawArrow(t.ar, t.ac, t.vr, t.vc, sq, "rgba(239,68,68,0.75)", true);
    }

    // Static pieces & legal/danger dots
    for (let vr = 0; vr < 8; vr++) for (let vc = 0; vc < 8; vc++) {
      const br = flipped ? 7 - vr : vr, bc = flipped ? 7 - vc : vc;
      const p = brd.board[br][bc];
      const skip = reviewPly < 0 && anim && br === anim.r2 && bc === anim.c2;
      if (p && !skip) drawPiece(p, vc * sq, vr * sq, sq, 0);

      const key = `${br},${bc}`;
      if (legalTargets.has(key)) {
        const unsafe = unsafeTargets.has(key);
        const cx = (vc + 0.5) * sq, cy = (vr + 0.5) * sq;
        if (!p) {
          if (unsafe) {
            ctx.fillStyle = "rgba(220,38,38,0.85)";
            ctx.beginPath(); ctx.arc(cx, cy, sq * 0.19, 0, Math.PI * 2); ctx.fill();
            ctx.fillStyle = "#fff"; ctx.font = `bold ${Math.round(sq * 0.24)}px Segoe UI`;
            ctx.textAlign = "center"; ctx.textBaseline = "middle"; ctx.fillText("!", cx, cy + 1);
          } else {
            ctx.fillStyle = "rgba(18,28,42,0.42)";
            ctx.beginPath(); ctx.arc(cx, cy, sq * 0.15, 0, Math.PI * 2); ctx.fill();
          }
        } else {
          ctx.strokeStyle = unsafe ? "rgba(245,158,11,0.9)" : "rgba(220,38,38,0.85)";
          ctx.lineWidth = 4;
          ctx.beginPath(); ctx.arc(cx, cy, sq * 0.44, 0, Math.PI * 2); ctx.stroke();
        }
      }
    }

    // Arrows
    if (bestArrow && !hintArrow) {
      const [r1, c1] = engine.parseSq(bestArrow.slice(0, 2)), [r2, c2] = engine.parseSq(bestArrow.slice(2, 4));
      drawArrow(r1, c1, r2, c2, sq, "rgba(74,222,128,0.75)", false);
    }
    if (hintArrow) {
      const [r1, c1] = engine.parseSq(hintArrow.slice(0, 2)), [r2, c2] = engine.parseSq(hintArrow.slice(2, 4));
      drawArrow(r1, c1, r2, c2, sq, "rgba(34,211,238,0.88)", false);
    }
    if (replyArrow) {
      const [r1, c1] = engine.parseSq(replyArrow.slice(0, 2)), [r2, c2] = engine.parseSq(replyArrow.slice(2, 4));
      drawArrow(r1, c1, r2, c2, sq, "rgba(248,113,113,0.85)", true);
    }

    // Piece glide animation
    if (anim) {
      const raw = Math.min(1, (now - anim.start) / anim.dur);
      const t = 1 - Math.pow(1 - raw, 5);
      const lift = Math.sin(raw * Math.PI);
      const vc1 = flipped ? 7 - anim.c1 : anim.c1, vr1 = flipped ? 7 - anim.r1 : anim.r1;
      const vc2 = flipped ? 7 - anim.c2 : anim.c2, vr2 = flipped ? 7 - anim.r2 : anim.r2;
      drawPiece(anim.piece, (vc1 + (vc2 - vc1) * t) * sq, (vr1 + (vr2 - vr1) * t) * sq, sq, lift);
      if (raw >= 1) anim = null;
    }

    // On-board grade badge
    if (badgeAnim && !anim) {
      const vc = flipped ? 7 - badgeAnim.c : badgeAnim.c, vr = flipped ? 7 - badgeAnim.r : badgeAnim.r;
      const cx = (vc + 0.85) * sq, cy = (vr + 0.17) * sq, rad = sq * 0.17;
      ctx.fillStyle = badgeAnim.color;
      ctx.beginPath(); ctx.arc(cx, cy, rad, 0, Math.PI * 2); ctx.fill();
      ctx.strokeStyle = "#fff"; ctx.lineWidth = 2; ctx.stroke();
      ctx.fillStyle = "#fff"; ctx.font = `bold ${Math.round(rad * 1.1)}px Segoe UI`;
      ctx.textAlign = "center"; ctx.textBaseline = "middle";
      ctx.fillText(badgeAnim.sym, cx, cy + 1);
    }

    // Capture particles & Fireworks
    particles = particles.filter(pt => now - pt.start < 320);
    for (const pt of particles) {
      const t = (now - pt.start) / 320;
      ctx.fillStyle = `rgba(255,196,72,${1 - t})`;
      ctx.beginPath(); ctx.arc(pt.x + pt.vx * t, pt.y + pt.vy * t, pt.r * (1 - t * 0.5), 0, Math.PI * 2); ctx.fill();
    }
    fireworks = fireworks.filter(f => now - f.start < 1600);
    for (const f of fireworks) {
      const el = (now - f.start) / 1000;
      ctx.fillStyle = f.col; ctx.globalAlpha = Math.max(0, 1 - el / 1.6);
      ctx.beginPath(); ctx.arc(f.x + f.vx * el, f.y + f.vy * el + 160 * el * el, f.r, 0, Math.PI * 2); ctx.fill();
      ctx.globalAlpha = 1;
    }

    // Clock tick
    if (clocks.running && !gameOver && !puzzleMode && notes.length > 0) {
      const dt = now - clocks.last; clocks.last = now;
      clocks[engine.turn] = Math.max(0, clocks[engine.turn] - dt);
      if (clocks[engine.turn] === 0) finishGame(engine.turn === "w" ? "Time Out - Black wins!" : "Time Out - White wins!", false);
      updateUI();
    } else clocks.last = now;

    requestAnimationFrame(render);
  }

  function spawnFireworks() {
    const cols = ["#facc15","#38bdf8","#4ade80","#f472b6","#a78bfa","#fb923c"];
    const now = performance.now();
    for (let i = 0; i < 42; i++) {
      const a = (i / 42) * Math.PI * 2, spd = 90 + Math.random() * 190;
      fireworks.push({ x: canvas.width / 2, y: canvas.height * 0.45, vx: Math.cos(a) * spd, vy: Math.sin(a) * spd - 90, r: 4 + Math.random() * 3, col: cols[i % 6], start: now });
    }
  }

  function finishGame(text, celebrate) {
    gameOver = true; clocks.running = false; botThinking = false; premoveUci = "";
    sound.play("gameover");
    if (celebrate) spawnFireworks();
    $("summaryTitle").textContent = "🏆 " + text;
    $("summaryStats").textContent = $("accSummary").textContent;
    $("summaryModal").classList.remove("hidden");
    showToast("🏆 " + text, "#22c55e");
    updateUI();
  }

  function executeMove(uci, isBot) {
    if (gameOver) return false;
    if (puzzleMode && !isBot) {
      const pz = PUZZLES[puzzleIdx];
      const sim = engine.clone(); sim.applyRaw(uci);
      if (uci !== pz.sol && !sim.gameStatus().startsWith("Checkmate")) {
        puzzleStreak = 0; sound.play("blunder");
        showToast("❌ Not quite! Try again or press Predict (H)", "#ea580c");
        return false;
      }
    }
    const mover = engine.turn;
    const prevFen = engine.toFen();
    const legalCount = engine.allLegalMoves().length;
    const rec = engine.makeMove(uci);
    if (!rec) return false;
    const nextFen = engine.toFen();
    reviewPly = -1;

    if (clocks.running && clocks.inc) clocks[mover] += clocks.inc;
    selected = null; legalTargets.clear(); unsafeTargets.clear();
    hintArrow = ""; replyArrow = ""; bestArrow = ""; activeThreats = [];

    anim = { piece: rec.piece, r1: rec.r1, c1: rec.c1, r2: rec.r2, c2: rec.c2, start: performance.now(), dur: isBot ? 185 : 145 };
    if (rec.captured) {
      const sq = canvas.width / 8, vc = flipped ? 7 - rec.c2 : rec.c2, vr = flipped ? 7 - rec.r2 : rec.r2;
      for (let i = 0; i < 12; i++) {
        const a = (i / 12) * Math.PI * 2;
        particles.push({ x: (vc + 0.5) * sq, y: (vr + 0.5) * sq, vx: Math.cos(a) * sq * 0.55, vy: Math.sin(a) * sq * 0.55, r: 4.5, start: performance.now() });
      }
    }

    const afterCp = evalBoardWhitePov(engine);
    evalHistory.push(afterCp);

    if (puzzleMode) {
      puzzleSolved = true; puzzleStreak++;
      notes.push({ uci, san: rec.san, fenBefore: prevFen, fenAfter: nextFen, r2: rec.r2, c2: rec.c2, grade: "Solved!", sym: "!!", color: "#22c55e", acc: 100 });
      $("gradeBadge").textContent = "SOLVED!"; $("gradeBadge").style.background = "#14b8a6";
      $("coachNote").textContent = `Awesome find (${rec.san})! Click "Puzzles" for the next one!`;
      spawnFireworks(); sound.play("gameover");
      showToast(`🎉 Puzzle Solved! Streak: ${puzzleStreak} 🔥`, "#22c55e");
      updateUI(); return true;
    }

    const moveIdx = notes.length;
    const isBook = engine.history.length <= 10 && detectOpening(engine.history) !== "Starting Position";
    const isSac = !rec.captured && rec.piece.toLowerCase() !== "p" && rec.piece.toLowerCase() !== "k" &&
                  engine.isSquareAttacked(rec.r2, rec.c2, engine.turn);
    const noteObj = {
      uci, san: rec.san, fenBefore: prevFen, fenAfter: nextFen, mover, legalCount, isBook, isSac,
      r2: rec.r2, c2: rec.c2, grade: "...", sym: "", color: "#94a3b8", acc: null, bestMove: "", msg: "Analyzing with Stockfish..."
    };
    notes.push(noteObj);

    // Async Stockfish MultiPV-2 evaluation (non-blocking!)
    const curGen = gameGen;
    (async () => {
      const pre = await analyzePositionAsync(prevFen, mover === "w", 10, 2);
      if (curGen !== gameGen || moveIdx >= notes.length) return;
      const post = await analyzePositionAsync(nextFen, mover !== "w", 10, 1);
      if (curGen !== gameGen || moveIdx >= notes.length) return;
      if (!pre.valid && !post.valid) return;

      const sign = mover === "w" ? 1 : -1;
      const g = classifyMove({
        playedUci: uci, bestMove: pre.bestMove || "",
        beforeCp: sign * (pre.cpWhite || 0), beforeMate: !!pre.isMate, beforeMateIn: sign * (pre.mateIn || 0),
        afterCp: sign * (post.cpWhite || afterCp), afterMate: !!post.isMate, afterMateIn: sign * (post.mateIn || 0),
        hasSecond: !!pre.hasSecondBest, secondCp: sign * (pre.secondBestCpWhite || 0),
        secondMate: !!pre.secondBestIsMate, secondMateIn: sign * (pre.secondBestMateIn || 0),
        isSacrifice: isSac, legalCount, isBook
      });

      const n = notes[moveIdx];
      n.grade = g.label; n.sym = g.sym; n.color = g.color; n.acc = g.acc;
      n.bestMove = pre.bestMove || "";
      n.msg = (g.label === "Blunder" || g.label === "Mistake" || g.label === "Miss" || g.label === "Inaccuracy") && pre.bestMove && pre.bestMove !== uci
        ? `${g.msg} Best was ${pre.bestMove} (green arrow).`
        : `${g.msg} (${rec.san}) — Acc ${g.acc.toFixed(0)}%.`;

      if (moveIdx + 1 < evalHistory.length && post.valid) evalHistory[moveIdx + 1] = post.cpWhite;

      if (!isBot && reviewPly < 0 && moveIdx >= notes.length - 2) {
        $("gradeBadge").textContent = g.label; $("gradeBadge").style.background = g.color;
        $("coachNote").textContent = n.msg;
        bestArrow = (pre.bestMove && pre.bestMove !== uci) ? pre.bestMove : "";
        badgeAnim = { r: rec.r2, c: rec.c2, sym: g.sym, color: g.color };
        if (g.label === "Blunder") { sound.play("blunder"); showToast("😱 Blunder! Check the green arrow.", "#dc2626"); }
        else if (g.label === "Miss") { showToast("✕ Miss! You missed a winning chance.", "#f43f5e"); }
        else if (g.label === "Brilliant") { showToast("🔥 Brilliant Sacrifice!!", "#14b8a6"); }
        else if (g.label === "Great") { showToast("🎯 Great Move! Only winning move!", "#3b82f6"); }
      }
      updateUI();
    })();

    const st = engine.gameStatus();
    if (st) {
      finishGame(st, st.includes(config.side === "black" ? "Black wins" : "White wins"));
      return true;
    }
    if (engine.inCheck(engine.turn)) { sound.play("check"); showToast("⚡ Check! Protect your King!", "#ef4444"); }
    else if (rec.isCastle) { sound.play("castle"); showToast("🏰 Castled! King is safe!", "#14b8a6"); }
    else if (rec.captured) sound.play("capture");
    else sound.play("move");

    updateUI();

    if (!isBot && botEnabled && engine.turn === botColor) scheduleBotMove();
    else if (isBot) {
      if (premoveUci && engine.allLegalMoves().includes(premoveUci)) {
        const pm = premoveUci; premoveUci = ""; executeMove(pm, false); return true;
      }
      premoveUci = "";
      if (config.expertise === "beginner") {
        activeThreats = detectThreats(engine, engine.turn);
        if (activeThreats.length) {
          showToast("⚠️ " + activeThreats[0].text, "#f59e0b");
          $("coachNote").textContent = "Threat Radar: " + activeThreats[0].text;
        }
      }
    }
    return true;
  }

  function scheduleBotMove() {
    botThinking = true; updateUI();
    const delay = 680 + Math.random() * 900;
    setTimeout(() => {
      if (gameOver || !botEnabled || engine.turn !== botColor) { botThinking = false; updateUI(); return; }
      const depth = config.expertise === "beginner" ? 1 : (config.expertise === "intermediate" ? 2 : 3);
      const noise = config.expertise === "beginner" ? 110 : (config.expertise === "intermediate" ? 25 : 0);
      const res = searchBest(engine, depth, noise, false);
      botThinking = false;
      if (res) executeMove(res.move, true);
    }, delay);
  }

  function startMatch() {
    gameGen++; reviewPly = -1;
    if (sfWorker) sfWorker.postMessage({ type: "cancel" });
    $("reviewStatus").textContent = "";
    $("setupBackdrop").classList.add("hidden");
    $("summaryModal").classList.add("hidden");
    puzzleMode = false; gameOver = false; botThinking = false; premoveUci = "";
    hintArrow = ""; replyArrow = ""; bestArrow = ""; badgeAnim = null; activeThreats = [];
    botEnabled = config.side !== "two";
    botColor = config.side === "black" ? "w" : "b";
    flipped = config.side === "black";
    const baseMs = config.time === "blitz" ? 300000 : (config.time === "rapid" ? 600000 : 0);
    clocks = { w: baseMs, b: baseMs, inc: config.time === "blitz" ? 3000 : (config.time === "rapid" ? 5000 : 0), running: baseMs > 0, last: performance.now() };
    engine.reset(); notes = []; evalHistory = [0]; selected = null; legalTargets.clear(); unsafeTargets.clear();
    $("gradeBadge").textContent = "Ready"; $("gradeBadge").style.background = "#334155";
    $("coachNote").textContent = config.expertise === "beginner"
      ? "Guided Mode ON! Red '!' dots warn of unsafe squares. Press H for 2-step Predictions."
      : "Match started! Press Predict (H) anytime for 2-step AI arrows.";
    showToast("♞ Match Ready! Good luck!", "#14b8a6");
    sound.play("notify");
    updateUI();
    if (botEnabled && engine.turn === botColor) scheduleBotMove();
  }

  function startPuzzle(idx) {
    puzzleIdx = idx % PUZZLES.length;
    const pz = PUZZLES[puzzleIdx];
    $("setupBackdrop").classList.add("hidden");
    $("summaryModal").classList.add("hidden");
    puzzleMode = true; puzzleSolved = false; gameOver = false; botEnabled = false; clocks.running = false;
    hintArrow = ""; replyArrow = ""; bestArrow = ""; badgeAnim = null; activeThreats = [];
    engine.loadFen(pz.fen); flipped = engine.turn === "b"; notes = []; evalHistory = [0];
    $("gradeBadge").textContent = "Puzzle"; $("gradeBadge").style.background = "#7c3aed";
    $("coachNote").textContent = `${pz.title} (${pz.theme})\n${pz.hint}`;
    showToast(`🧩 Puzzle ${puzzleIdx + 1}: ${pz.title}`, "#8b5cf6");
    sound.play("notify");
    updateUI();
  }

  // --- Interactions ---
  canvas.addEventListener("pointerdown", e => {
    if (gameOver || promoPending) return;
    const rect = canvas.getBoundingClientRect();
    const vc = Math.floor(((e.clientX - rect.left) / rect.width) * 8);
    const vr = Math.floor(((e.clientY - rect.top) / rect.height) * 8);
    const br = flipped ? 7 - vr : vr, bc = flipped ? 7 - vc : vc;
    const p = engine.board[br][bc];

    // Premove while bot thinks
    if (botEnabled && engine.turn === botColor) {
      const human = botColor === "w" ? "b" : "w";
      if (p && engine.colorOf(p) === human) selected = [br, bc];
      else if (selected) { premoveUci = engine.sqName(selected[0], selected[1]) + engine.sqName(br, bc); selected = null; showToast("⚡ Premove queued: " + premoveUci, "#ef4444"); }
      else premoveUci = "";
      return;
    }

    const key = `${br},${bc}`;
    if (selected && legalTargets.has(key)) {
      const ucis = legalTargets.get(key);
      if (ucis.length > 1) {
        promoPending = ucis;
        const row = $("promoChoices"); row.innerHTML = "";
        for (const u of ucis) {
          const btn = document.createElement("button");
          btn.className = "promo-btn";
          const ch = engine.turn === "w" ? u[4].toUpperCase() : u[4];
          btn.textContent = GLYPHS[ch];
          btn.onclick = () => { $("promoModal").classList.add("hidden"); promoPending = null; executeMove(u, false); };
          row.appendChild(btn);
        }
        $("promoModal").classList.remove("hidden");
      } else executeMove(ucis[0], false);
    } else if (p && engine.colorOf(p) === engine.turn) {
      selected = [br, bc];
      legalTargets.clear(); unsafeTargets.clear();
      const checkSafe = config.expertise === "beginner" && !puzzleMode;
      for (const u of engine.legalMovesFrom(br, bc)) {
        const [tr, tc] = engine.parseSq(u.slice(2, 4));
        const k = `${tr},${tc}`;
        if (!legalTargets.has(k)) legalTargets.set(k, []);
        legalTargets.get(k).push(u);
        if (checkSafe && !unsafeTargets.has(k) && isMoveUnsafe(engine, u)) unsafeTargets.add(k);
      }
    } else { selected = null; legalTargets.clear(); unsafeTargets.clear(); }
  });

  document.querySelectorAll(".choice-grid").forEach(grid => {
    grid.addEventListener("click", e => {
      const btn = e.target.closest(".choice-card");
      if (!btn) return;
      grid.querySelectorAll(".choice-card").forEach(b => b.classList.remove("active"));
      btn.classList.add("active");
      config[grid.dataset.group] = btn.dataset.val;
    });
  });

  $("btnStartMatch").onclick = startMatch;
  $("btnStartPuzzles").onclick = () => startPuzzle(puzzleIdx);
  $("btnSetup").onclick = () => $("setupBackdrop").classList.remove("hidden");
  $("btnRematch").onclick = startMatch;
  $("btnReview").onclick = () => $("btnGameReview").click();
  $("btnPuzzles").onclick = () => startPuzzle(puzzleMode ? puzzleIdx + 1 : puzzleIdx);
  $("btnFlip").onclick = () => { flipped = !flipped; updateUI(); };
  $("btnTheme").onclick = () => { themeIdx = (themeIdx + 1) % THEMES.length; updateUI(); showToast("🎨 Theme: " + THEMES[themeIdx].name); };
  $("btnSound").onclick = () => { sound.muted = !sound.muted; $("btnSound").textContent = sound.muted ? "Sound: OFF" : "Sound: ON"; };
  $("btnResign").onclick = () => { if (!gameOver && !puzzleMode) finishGame(engine.turn === "w" ? "Black wins by resignation." : "White wins by resignation.", false); };
  $("btnDraw").onclick = () => { if (!gameOver && !puzzleMode) finishGame("Game drawn by agreement.", false); };
  $("btnUndo").onclick = () => {
    if (puzzleMode) { startPuzzle(puzzleIdx); return; }
    if (engine.undo()) { notes.pop(); evalHistory.pop(); }
    if (botEnabled && engine.turn === botColor && engine.undo()) { notes.pop(); evalHistory.pop(); }
    gameOver = false; $("summaryModal").classList.add("hidden"); updateUI();
  };
  $("btnPredict").onclick = async () => {
    if (gameOver || reviewPly >= 0) return;
    if (puzzleMode) { hintArrow = PUZZLES[puzzleIdx].sol; replyArrow = ""; showToast("💡 Try " + engine.uciToSan(hintArrow), "#38bdf8"); return; }
    showToast("🔮 Stockfish analyzing best move & reply...", "#38bdf8");
    const res = await analyzePositionAsync(engine.toFen(), engine.turn === "w", 12, 2);
    if (res && res.valid && res.bestMove) {
      hintArrow = res.bestMove; replyArrow = res.predictedReply || "";
      const mySan = engine.uciToSan(res.bestMove);
      let msg = `Best Move (${res.engine} D${res.depth}): ${mySan} (${res.bestMove})`;
      if (replyArrow) {
        const tmp = engine.clone();
        if (tmp.makeMove(res.bestMove)) msg += `\nPredicted Reply: ${tmp.uciToSan(replyArrow)} (${replyArrow}) [dashed red]`;
      }
      $("gradeBadge").textContent = "Predict"; $("gradeBadge").style.background = "#3b82f6";
      $("coachNote").textContent = msg;
      showToast(`🔮 Try ${mySan}! Watch the dashed red reply.`, "#38bdf8");
      sound.play("notify");
    }
  };

  // Full Stockfish MultiPV-2 Game Review across every move!
  $("btnGameReview").onclick = async () => {
    if (!notes.length) { showToast("Play some moves first to run Game Review!", "#f59e0b"); return; }
    const curGen = gameGen;
    $("summaryModal").classList.add("hidden");
    showToast("🔍 Running Stockfish MultiPV-2 Game Review...", "#38bdf8");
    for (let i = 0; i < notes.length; i++) {
      if (curGen !== gameGen) return;
      $("reviewStatus").textContent = `Reviewing ${i + 1}/${notes.length}...`;
      const n = notes[i];
      const pre = await analyzePositionAsync(n.fenBefore, n.mover === "w", 12, 2);
      if (curGen !== gameGen) return;
      const post = await analyzePositionAsync(n.fenAfter, n.mover !== "w", 12, 1);
      if (curGen !== gameGen) return;
      const sign = n.mover === "w" ? 1 : -1;
      const g = classifyMove({
        playedUci: n.uci, bestMove: pre.bestMove || "",
        beforeCp: sign * (pre.cpWhite || 0), beforeMate: !!pre.isMate, beforeMateIn: sign * (pre.mateIn || 0),
        afterCp: sign * (post.cpWhite || 0), afterMate: !!post.isMate, afterMateIn: sign * (post.mateIn || 0),
        hasSecond: !!pre.hasSecondBest, secondCp: sign * (pre.secondBestCpWhite || 0),
        secondMate: !!pre.secondBestIsMate, secondMateIn: sign * (pre.secondBestMateIn || 0),
        isSacrifice: n.isSac, legalCount: n.legalCount, isBook: n.isBook
      });
      n.grade = g.label; n.sym = g.sym; n.color = g.color; n.acc = g.acc;
      n.bestMove = pre.bestMove || "";
      n.msg = (pre.bestMove && pre.bestMove !== n.uci) ? `${g.msg} Best: ${pre.bestMove}` : `${g.msg} (${n.san})`;
      if (i + 1 < evalHistory.length && post.valid) evalHistory[i + 1] = post.cpWhite;
      updateUI();
    }
    $("reviewStatus").textContent = "Review Complete ✓";
    setReviewPly(0);
    showToast("✅ Game Review Complete! Step through with ◀ ▶", "#22c55e");
    sound.play("notify");
  };

  $("moveList").addEventListener("click", e => {
    const tok = e.target.closest(".move-tok");
    if (tok) setReviewPly(parseInt(tok.dataset.ply, 10));
  });
  $("btnNavStart").onclick = () => { if (notes.length) setReviewPly(0); };
  $("btnNavPrev").onclick  = () => { if (notes.length) setReviewPly(reviewPly < 0 ? Math.max(0, notes.length - 2) : Math.max(0, reviewPly - 1)); };
  $("btnNavNext").onclick  = () => { if (reviewPly >= 0) setReviewPly(reviewPly + 1); };
  $("btnNavEnd").onclick   = () => setReviewPly(-1);

  window.addEventListener("keydown", e => {
    if (e.key === "h" || e.key === "H") $("btnPredict").click();
    else if (e.key === "t" || e.key === "T") $("btnTheme").click();
    else if (e.key === "f" || e.key === "F") $("btnFlip").click();
    else if (e.key === "m" || e.key === "M") $("btnSound").click();
    else if (e.key === "ArrowLeft") $("btnNavPrev").click();
    else if (e.key === "ArrowRight") $("btnNavNext").click();
    else if (e.key === "Home") $("btnNavStart").click();
    else if (e.key === "End") $("btnNavEnd").click();
  });

  updateUI();
  requestAnimationFrame(render);
})();
