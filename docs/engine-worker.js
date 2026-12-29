// Chess Coach Pro 3D — Background Stockfish MultiPV-2 Web Worker
// Loads single-threaded Stockfish (GPL-3.0) via jsDelivr for GitHub Pages compatibility (no COOP/COEP headers needed).
// Falls back gracefully to main-app engine if offline.
"use strict";

let sf = null;
let sfReady = false;
let activeJob = null;
const queue = [];

function initStockfish() {
  try {
    importScripts("https://cdn.jsdelivr.net/npm/stockfish.js@10.0.2/stockfish.js");
    if (typeof STOCKFISH === "function") {
      sf = STOCKFISH();
      sf.onmessage = handleSfLine;
      sf.postMessage("uci");
      return;
    }
  } catch (err) {
    // Offline or CDN blocked — notify main thread to use built-in engine
  }
  self.postMessage({ type: "ready", engine: "fallback" });
}

function handleSfLine(event) {
  const line = typeof event === "string" ? event : (event && event.data ? String(event.data) : "");
  if (!line) return;

  if (line === "uciok") {
    sf.postMessage("setoption name MultiPV value 2");
    sf.postMessage("isready");
    return;
  }
  if (line === "readyok") {
    if (!sfReady) {
      sfReady = true;
      self.postMessage({ type: "ready", engine: "Stockfish" });
      pumpQueue();
    }
    return;
  }

  if (!activeJob) return;

  if (line.startsWith("info ")) {
    const mpvMatch = line.match(/\bmultipv\s+(\d+)/);
    const pvIdx = mpvMatch ? parseInt(mpvMatch[1], 10) : 1;
    const depthMatch = line.match(/\bdepth\s+(\d+)/);
    const depth = depthMatch ? parseInt(depthMatch[1], 10) : 0;

    let cpWhite = null, isMate = false, mateIn = 0;
    const mateMatch = line.match(/\bscore\s+mate\s+(-?\d+)/);
    const cpMatch = line.match(/\bscore\s+cp\s+(-?\d+)/);
    const sign = activeJob.whiteToMove ? 1 : -1;

    if (mateMatch) {
      const m = parseInt(mateMatch[1], 10);
      isMate = true;
      mateIn = sign * m;
      cpWhite = mateIn >= 0 ? 10000 : -10000;
    } else if (cpMatch) {
      cpWhite = sign * parseInt(cpMatch[1], 10);
    }

    const pvMatch = line.match(/\bpv\s+(.+)$/);
    const pvLine = pvMatch ? pvMatch[1].trim() : "";

    if (cpWhite !== null) {
      if (pvIdx === 1) {
        activeJob.result.cpWhite = cpWhite;
        activeJob.result.isMate = isMate;
        activeJob.result.mateIn = mateIn;
        if (depth > 0) activeJob.result.depth = depth;
        if (pvLine) {
          activeJob.result.pvLine = pvLine;
          activeJob.result.bestMove = pvLine.split(/\s+/)[0];
          const parts = pvLine.split(/\s+/);
          if (parts.length >= 2) activeJob.result.predictedReply = parts[1];
        }
      } else if (pvIdx === 2) {
        activeJob.result.hasSecondBest = true;
        activeJob.result.secondBestCpWhite = cpWhite;
        activeJob.result.secondBestIsMate = isMate;
        activeJob.result.secondBestMateIn = mateIn;
        if (pvLine) activeJob.result.secondBestMove = pvLine.split(/\s+/)[0];
      }
    }
  } else if (line.startsWith("bestmove ")) {
    const bm = line.split(/\s+/)[1] || "";
    if (bm && bm !== "(none)") activeJob.result.bestMove = bm;
    activeJob.result.valid = !!activeJob.result.bestMove;
    self.postMessage({ type: "result", id: activeJob.id, result: activeJob.result });
    activeJob = null;
    pumpQueue();
  }
}

function pumpQueue() {
  if (!sfReady || activeJob || queue.length === 0) return;
  activeJob = queue.shift();
  const mpv = activeJob.multiPv || 2;
  sf.postMessage("setoption name MultiPV value " + mpv);
  sf.postMessage("position fen " + activeJob.fen);
  sf.postMessage("go depth " + (activeJob.depth || 12));
}

self.onmessage = function (e) {
  const msg = e.data || {};
  if (msg.type === "cancel") {
    queue.length = 0;
    if (sf && activeJob) {
      sf.postMessage("stop");
      activeJob = null;
    }
    return;
  }
  if (msg.type === "analyze") {
    if (!sfReady) {
      self.postMessage({ type: "result", id: msg.id, result: { valid: false } });
      return;
    }
    queue.push({
      id: msg.id,
      fen: msg.fen,
      whiteToMove: msg.whiteToMove,
      depth: msg.depth || 12,
      multiPv: msg.multiPv || 2,
      result: {
        engine: "Stockfish",
        bestMove: "",
        predictedReply: "",
        pvLine: "",
        cpWhite: 0,
        isMate: false,
        mateIn: 0,
        depth: 0,
        hasSecondBest: false,
        secondBestMove: "",
        secondBestCpWhite: 0,
        secondBestIsMate: false,
        secondBestMateIn: 0,
        valid: false
      }
    });
    pumpQueue();
  }
};

initStockfish();
