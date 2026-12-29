#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cctype>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cwchar>
#include <fstream>
#include <mutex>
#include <queue>
#include <random>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "../include/ChessEngine.h"
#include "../include/CoachAnalyzer.h"
#include "../include/Puzzles.h"
#include "../include/SearchEngine.h"
#include "../include/UciClient.h"
#include "chess_motion_gfx.h"

#ifdef _MSC_VER
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "winmm.lib")
#endif

namespace {

enum ControlId {
    ID_BTN_UNDO = 1001,
    ID_BTN_SETUP,
    ID_BTN_PREDICT,
    ID_BTN_PUZZLES,
    ID_BTN_RESIGN,
    ID_BTN_DRAW,
    ID_BTN_THEME,
    ID_BTN_STYLE,
    ID_BTN_MUTE,
    ID_BTN_FLIP,
    ID_BTN_SAVE,
    ID_BTN_EXPORT,
    ID_TIMER_BOT = 2001,
    ID_TIMER_ANIM = 2002,
    ID_TIMER_CLOCK = 2003,
    WM_APP_ENGINE_DONE = WM_APP + 101
};

constexpr int kButtonCount = 12;

enum class ExpertiseLevel { Beginner = 0, Intermediate = 1, Master = 2 };
enum class PlaySide { White = 0, Black = 1, TwoPlayer = 2 };
enum class TimeControl { Casual = 0, Blitz5_3 = 1, Rapid10_5 = 2 };

namespace Theme {
    constexpr COLORREF BgWin      = RGB(11, 15, 23);
    constexpr COLORREF BgPanel    = RGB(19, 25, 37);
    constexpr COLORREF BgCard     = RGB(28, 36, 52);
    constexpr COLORREF BgHover    = RGB(44, 58, 82);
    constexpr COLORREF TextMain   = RGB(241, 245, 249);
    constexpr COLORREF TextMuted  = RGB(148, 163, 184);
    constexpr COLORREF AccentBlue = RGB(59, 130, 246);
    constexpr COLORREF AccentTeal = RGB(20, 184, 166);
    constexpr COLORREF AccentGrn  = RGB(34, 197, 94);
    constexpr COLORREF AccentAmb  = RGB(245, 158, 11);
    constexpr COLORREF AccentOrg  = RGB(234, 88, 12);
    constexpr COLORREF AccentRed  = RGB(220, 38, 38);
    constexpr COLORREF AccentPurp = RGB(139, 92, 246);
    constexpr COLORREF AccentBook = RGB(168, 136, 98);
}

enum class JobKind { EvalMove, BotMove, Predict };

struct EngineJob {
    JobKind kind = JobKind::EvalMove;
    uint64_t gen = 0;
    size_t moveIndex = 0;
    bool isBotMove = false;
    bool moverWhite = true;
    bool isSacrifice = false;
    int legalCount = 20;
    int botLevel = 3;
    std::string playedUci;
    std::string prevFen;
    std::string nextFen;
    std::vector<std::string> prevHist;
    std::vector<std::string> nextHist;
};

struct EngineJobResult {
    JobKind kind = JobKind::EvalMove;
    uint64_t gen = 0;
    size_t moveIndex = 0;
    bool isBotMove = false;
    bool moverWhite = true;
    bool isSacrifice = false;
    int legalCount = 20;
    std::string playedUci;

    bool engineOk = false;
    int beforeCp = 0;
    bool beforeIsMate = false;
    int beforeMateIn = 0;
    bool hasSecondBest = false;
    int secondBestCp = 0;
    bool secondBestIsMate = false;
    int secondBestMateIn = 0;
    int afterCp = 0;
    bool afterIsMate = false;
    int afterMateIn = 0;
    std::string bestMove;
    std::string predictedReply;
    std::string botReplyMove;
};

struct MoveAnnotation {
    std::string uci;
    std::string san;
    std::string fenAfter;
    std::string gradeLabel = "Reviewing";
    MoveGrade grade = MoveGrade::Good;
    double winLossPct = 0.0;
    double accuracy = 100.0;
    int evalAfterCp = 0;
    bool isMate = false;
    int mateIn = 0;
    std::string bestMove;
    std::string note = "Analyzing move...";
    bool isBotMove = false;
    bool analyzed = false;
};

// --- Core state ---
ChessEngine g_engine;
ChessEngine g_viewEngine;
CoachAnalyzer g_coach;
ChessMotionGfx::CachedGdi g_gdi;
ChessMotionGfx::MoveAnim g_anim;
ChessMotionGfx::DragState g_drag;
ChessMotionGfx::CaptureBurst g_burst;
ChessMotionGfx::FireworksBurst g_fireworks;
ChessMotionGfx::ToastBanner g_toast;
ChessMotionGfx::GradeBadgeAnim g_badge;
ChessMotionGfx::SoundFx g_sound;
std::vector<MoveAnnotation> g_notes;
std::vector<int> g_evalHistory{0};

// --- Match configuration & overlays ---
bool g_showSetup = true;
bool g_showSummary = false;
ExpertiseLevel g_expertise = ExpertiseLevel::Beginner;
PlaySide g_playSide = PlaySide::White;
TimeControl g_timeControl = TimeControl::Casual;

// --- Clocks (milliseconds) ---
int64_t g_whiteClockMs = 0;
int64_t g_blackClockMs = 0;
int64_t g_incrementMs = 0;
DWORD g_lastClockTick = 0;
bool g_clockRunning = false;
bool g_lowTimeWarnedW = false;
bool g_lowTimeWarnedB = false;

// --- Puzzle trainer state ---
bool g_puzzleMode = false;
size_t g_puzzleIndex = 0;
int g_puzzleStreak = 0;
bool g_puzzleSolved = false;

// --- UI state ---
int g_themeIndex = 0;
bool g_flipped = false;
bool g_useNeoPieces = true;
bool g_hasSelection = false;
int g_selRow = -1, g_selCol = -1;
bool g_legalTargets[8][8] = {};
bool g_unsafeTargets[8][8] = {};
int g_moveScroll = 0;
int g_hoverBtn = -1;
int g_reviewPly = -1;

// --- Beginner Threat Radar & Premoves ---
std::vector<ThreatInfo> g_activeThreats;
std::string g_premoveUci;

// --- Right-click tactical annotations ---
bool g_userHighlights[8][8] = {};
std::vector<ChessMotionGfx::UserArrow> g_userArrows;
bool g_rDragActive = false;
int g_rDragRow = -1, g_rDragCol = -1;

// --- Promotion picker state ---
bool g_promoPending = false;
int g_promoFromR = -1, g_promoFromC = -1, g_promoToR = -1, g_promoToC = -1;

// --- Animated eval bar ---
double g_evalDisplayFrac = 0.5;
double g_evalTargetFrac = 0.5;

// --- Bot & engine status ---
bool g_botEnabled = true;
Color g_botColor = Color::Black;
int g_botLevel = 2;
bool g_botThinking = false;
std::string g_pendingBotMove;
DWORD g_botExecuteAtTick = 0;

std::atomic<uint64_t> g_gameGen{1};
std::atomic<bool> g_workerStop{false};
std::atomic<bool> g_engineConnected{false};
std::string g_engineStatus = "Initializing AI...";

// --- Displayed coach metrics ---
int g_evalCp = 0;
bool g_isMate = false;
int g_mateIn = 0;
bool g_showPlayerEval = false;
std::string g_playerRating = "Ready";
MoveGrade g_playerGrade = MoveGrade::Good;
std::string g_playerNote = "Choose your level to start!";
std::string g_bestArrowUci;
std::string g_hintArrowUci;
std::string g_predictReplyArrowUci;
std::string g_gameResultText;
bool g_gameOver = false;

// --- Async worker queue ---
std::mutex g_jobMutex;
std::condition_variable g_jobCv;
std::queue<EngineJob> g_jobQueue;
std::mutex g_resultMutex;
std::queue<EngineJobResult> g_resultQueue;
std::thread g_workerThread;

// --- Win32 handles & persistent backbuffer (zero flicker) ---
HWND g_hwnd = nullptr;
HWND g_buttons[kButtonCount] = {};
ULONG_PTR g_gdiplusToken = 0;
HDC g_backDc = nullptr;
HBITMAP g_backBmp = nullptr;
HGDIOBJ g_backOldBmp = nullptr;
int g_backW = 0;
int g_backH = 0;

void destroyBackbuffer() {
    if (g_backDc) {
        if (g_backOldBmp) SelectObject(g_backDc, g_backOldBmp);
        if (g_backBmp) DeleteObject(g_backBmp);
        DeleteDC(g_backDc);
    }
    g_backDc = nullptr;
    g_backBmp = nullptr;
    g_backOldBmp = nullptr;
    g_backW = g_backH = 0;
}

HDC ensureBackbuffer(HDC refDc, int w, int h) {
    if (g_backDc && g_backW == w && g_backH == h) return g_backDc;
    destroyBackbuffer();
    g_backDc = CreateCompatibleDC(refDc);
    g_backBmp = CreateCompatibleBitmap(refDc, w, h);
    g_backOldBmp = SelectObject(g_backDc, g_backBmp);
    g_backW = w;
    g_backH = h;
    return g_backDc;
}

std::wstring toWide(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

std::wstring formatClock(int64_t ms) {
    if (ms <= 0) return L"00:00";
    int totalSec = static_cast<int>((ms + 999) / 1000);
    int mins = totalSec / 60;
    int secs = totalSec % 60;
    wchar_t buf[16];
    std::swprintf(buf, 16, L"%02d:%02d", mins, secs);
    return buf;
}

COLORREF gradeColor(MoveGrade g, const std::string& label) {
    if (label == "Reviewing" || label == "Ready" || label == "Start") return Theme::BgHover;
    switch (g) {
        case MoveGrade::Book:       return Theme::AccentBook;
        case MoveGrade::Forced:     return RGB(100, 116, 139);
        case MoveGrade::Brilliant:  return Theme::AccentTeal;
        case MoveGrade::Great:      return Theme::AccentBlue;
        case MoveGrade::Best:       return Theme::AccentGrn;
        case MoveGrade::Excellent:  return Theme::AccentGrn;
        case MoveGrade::Good:       return RGB(96, 150, 100);
        case MoveGrade::Inaccuracy: return Theme::AccentAmb;
        case MoveGrade::Mistake:    return Theme::AccentOrg;
        case MoveGrade::Miss:       return RGB(244, 63, 94);
        case MoveGrade::Blunder:    return Theme::AccentRed;
    }
    return Theme::BgCard;
}

bool isHumanTurn() {
    if (g_puzzleMode) return !g_puzzleSolved;
    if (!g_botEnabled) return true;
    return g_engine.turn() != g_botColor;
}

void updateEvalTarget() {
    double evPawns = g_isMate ? (g_mateIn >= 0 ? 8.0 : -8.0)
                              : std::clamp(g_evalCp / 100.0, -8.0, 8.0);
    g_evalTargetFrac = std::clamp(0.5 + evPawns / 16.0, 0.03, 0.97);
}

void ensureAnimTimer(HWND hwnd) {
    if (hwnd) SetTimer(hwnd, ID_TIMER_ANIM, 16, nullptr);
}

void clearAnnotations() {
    std::fill(&g_userHighlights[0][0], &g_userHighlights[0][0] + 64, false);
    g_userArrows.clear();
}

const ChessEngine& activeBoard() {
    return (g_reviewPly >= 0) ? g_viewEngine : g_engine;
}

void setReviewPly(int ply) {
    if (g_notes.empty() || ply < 0 || ply >= static_cast<int>(g_notes.size()) - 1) {
        g_reviewPly = -1;
        return;
    }
    g_reviewPly = ply;
    g_viewEngine.loadFen(g_notes[static_cast<size_t>(ply)].fenAfter);
    g_hasSelection = false;
    std::fill(&g_legalTargets[0][0], &g_legalTargets[0][0] + 64, false);
    std::fill(&g_unsafeTargets[0][0], &g_unsafeTargets[0][0] + 64, false);
}

void computeBoardMetrics(int w, int h, int& pad, int& barW, int& boardX, int& boardY, int& sq, int& boardSize) {
    (void)w;
    pad = 16;
    barW = 24;
    int topBarH = 48;
    int botBarH = 48;
    int availH = std::max(260, h - pad * 2 - topBarH - botBarH - 28);
    sq = std::max(32, availH / 8);
    boardSize = sq * 8;
    boardX = pad + barW + 24;
    boardY = pad + topBarH + 14;
}

void layoutControls(int w, int h) {
    int pad, barW, boardX, boardY, sq, boardSize;
    computeBoardMetrics(w, h, pad, barW, boardX, boardY, sq, boardSize);
    int sideX = boardX + boardSize + 24;
    int sideW = std::max(320, w - sideX - pad);
    int innerPad = 14;
    int gap = 6;
    int bw3 = (sideW - innerPad * 2 - gap * 2) / 3;
    int bh = 30;
    int rows = 4;
    int by = h - pad - 12 - (bh * rows + gap * (rows - 1));

    for (int i = 0; i < kButtonCount; ++i) {
        int row = i / 3;
        int col = i % 3;
        int x = sideX + innerPad + col * (bw3 + gap);
        int y = by + row * (bh + gap);
        if (g_buttons[i]) {
            MoveWindow(g_buttons[i], x, y, bw3, bh, TRUE);
            ShowWindow(g_buttons[i], g_showSetup ? SW_HIDE : SW_SHOW);
        }
    }
}

void rebuildSelectionTargets() {
    std::fill(&g_legalTargets[0][0], &g_legalTargets[0][0] + 64, false);
    std::fill(&g_unsafeTargets[0][0], &g_unsafeTargets[0][0] + 64, false);
    if (!g_hasSelection || g_reviewPly >= 0) return;
    auto moves = g_engine.legalMovesFrom(g_selRow, g_selCol);
    bool checkSafety = (g_expertise == ExpertiseLevel::Beginner && !g_puzzleMode);
    for (const auto& u : moves) {
        int tr = 0, tc = 0;
        if (u.size() >= 4 && ChessEngine::parseSquare(u.substr(2, 2), tr, tc)) {
            g_legalTargets[tr][tc] = true;
            if (checkSafety && !g_unsafeTargets[tr][tc]) {
                if (SearchEngine::isMoveUnsafe(g_engine, u)) {
                    g_unsafeTargets[tr][tc] = true;
                }
            }
        }
    }
}

void refreshThreatRadar() {
    g_activeThreats.clear();
    if (g_puzzleMode || g_gameOver) return;
    if (g_expertise != ExpertiseLevel::Beginner) return;
    if (!isHumanTurn()) return;
    g_activeThreats = SearchEngine::detectThreats(g_engine, g_engine.turn());
    if (!g_activeThreats.empty()) {
        g_toast.show(L"\u26A0\uFE0F Watch out! " + toWide(g_activeThreats.front().description),
                     Theme::AccentAmb, 3000);
        g_playerNote = "Threat Radar: " + g_activeThreats.front().description;
        g_showPlayerEval = true;
        if (g_hwnd) ensureAnimTimer(g_hwnd);
    }
}

void recomputeAccuracy(double& whiteAcc, double& blackAcc) {
    double wSum = 0.0, bSum = 0.0;
    int wCnt = 0, bCnt = 0;
    for (size_t i = 0; i < g_notes.size(); ++i) {
        if (!g_notes[i].analyzed) continue;
        if (i % 2 == 0) { wSum += g_notes[i].accuracy; ++wCnt; }
        else { bSum += g_notes[i].accuracy; ++bCnt; }
    }
    whiteAcc = wCnt ? (wSum / wCnt) : 100.0;
    blackAcc = bCnt ? (bSum / bCnt) : 100.0;
}

void triggerGameOver(HWND hwnd, const std::string& text, bool celebrateWin) {
    g_gameOver = true;
    g_clockRunning = false;
    g_botThinking = false;
    g_pendingBotMove.clear();
    g_premoveUci.clear();
    g_gameResultText = text;
    g_showSummary = true;
    g_sound.play(ChessMotionGfx::SoundFx::Cue::GameOver);

    if (celebrateWin && hwnd) {
        RECT rc;
        GetClientRect(hwnd, &rc);
        int pad, barW, boardX, boardY, sq, boardSize;
        computeBoardMetrics(rc.right - rc.left, rc.bottom - rc.top, pad, barW, boardX, boardY, sq, boardSize);
        g_fireworks.trigger(boardX + boardSize * 0.5f, boardY + boardSize * 0.45f);
        g_toast.show(L"\U0001F3C6 " + toWide(text), Theme::AccentGrn, 3200);
    } else {
        g_toast.show(L"\U0001F3C1 " + toWide(text), Theme::AccentBlue, 3000);
    }
    ensureAnimTimer(hwnd);
}

void enqueueJob(EngineJob job) {
    {
        std::lock_guard<std::mutex> lk(g_jobMutex);
        g_jobQueue.push(std::move(job));
    }
    g_jobCv.notify_one();
}

void clearPendingJobs() {
    std::lock_guard<std::mutex> lk(g_jobMutex);
    std::queue<EngineJob> empty;
    std::swap(g_jobQueue, empty);
}

void workerLoop() {
    UciClient sf;
    SearchEngine builtinAi;
    g_engineConnected.store(sf.isConnected());
    if (g_hwnd) PostMessageW(g_hwnd, WM_APP_ENGINE_DONE, 1, 0);

    while (!g_workerStop.load()) {
        EngineJob job;
        {
            std::unique_lock<std::mutex> lk(g_jobMutex);
            g_jobCv.wait(lk, [&]() { return g_workerStop.load() || !g_jobQueue.empty(); });
            if (g_workerStop.load()) break;
            job = std::move(g_jobQueue.front());
            g_jobQueue.pop();
        }
        if (job.gen != g_gameGen.load()) continue;

        EngineJobResult res;
        res.kind = job.kind;
        res.gen = job.gen;
        res.moveIndex = job.moveIndex;
        res.isBotMove = job.isBotMove;
        res.moverWhite = job.moverWhite;
        res.isSacrifice = job.isSacrifice;
        res.legalCount = job.legalCount;
        res.playedUci = job.playedUci;

        if (job.kind == JobKind::EvalMove) {
            if (sf.isConnected()) {
                sf.setSkillLevel(20);
                EngineReply pre = sf.analyze(job.prevHist, job.moverWhite, 110, 2);
                if (job.gen != g_gameGen.load()) continue;
                EngineReply post = sf.analyze(job.nextHist, !job.moverWhite, 90, 1);
                res.engineOk = pre.valid || post.valid;
                res.beforeCp = pre.scoreCpWhitePov;
                res.beforeIsMate = pre.isMate;
                res.beforeMateIn = pre.mateIn;
                res.hasSecondBest = pre.hasSecondBest;
                res.secondBestCp = pre.secondBestCpWhitePov;
                res.secondBestIsMate = pre.secondBestIsMate;
                res.secondBestMateIn = pre.secondBestMateIn;
                res.afterCp = post.scoreCpWhitePov;
                res.afterIsMate = post.isMate;
                res.afterMateIn = post.mateIn;
                res.bestMove = pre.valid ? pre.bestMoveUci : post.bestMoveUci;
            } else {
                ChessEngine prevBoard, nextBoard;
                prevBoard.loadFen(job.prevFen);
                nextBoard.loadFen(job.nextFen);
                SearchResult pre = builtinAi.analyze(prevBoard, 4, 120, false, true);
                if (job.gen != g_gameGen.load()) continue;
                SearchResult post = builtinAi.analyze(nextBoard, 4, 110, false, false);
                res.engineOk = pre.valid || post.valid;
                res.beforeCp = pre.valid ? pre.scoreCpWhitePov : prevBoard.materialBalanceCp();
                res.beforeIsMate = pre.isMate;
                res.beforeMateIn = pre.mateIn;
                res.hasSecondBest = pre.hasSecondBest;
                res.secondBestCp = pre.secondBestCpWhitePov;
                res.secondBestIsMate = pre.secondBestIsMate;
                res.secondBestMateIn = pre.secondBestMateIn;
                res.afterCp = post.valid ? post.scoreCpWhitePov : nextBoard.materialBalanceCp();
                res.afterIsMate = post.isMate;
                res.afterMateIn = post.mateIn;
                res.bestMove = pre.valid ? pre.bestMoveUci : post.bestMoveUci;
            }
        } else if (job.kind == JobKind::BotMove) {
            if (sf.isConnected()) {
                int skill = std::clamp((job.botLevel - 1) * 2 + 1, 0, 20);
                sf.setSkillLevel(skill);
                int moveMs = std::clamp(80 + job.botLevel * 30, 100, 400);
                EngineReply r = sf.analyze(job.nextHist, job.moverWhite, moveMs);
                if (r.valid) {
                    res.engineOk = true;
                    res.botReplyMove = r.bestMoveUci;
                    res.afterCp = r.scoreCpWhitePov;
                    res.afterIsMate = r.isMate;
                    res.afterMateIn = r.mateIn;
                }
            } else {
                ChessEngine cur;
                cur.loadFen(job.nextFen);
                SearchResult r = builtinAi.findBotMove(cur, job.botLevel);
                if (r.valid) {
                    res.engineOk = true;
                    res.botReplyMove = r.bestMoveUci;
                    res.afterCp = r.scoreCpWhitePov;
                    res.afterIsMate = r.isMate;
                    res.afterMateIn = r.mateIn;
                }
            }
        } else if (job.kind == JobKind::Predict) {
            ChessEngine cur;
            cur.loadFen(job.nextFen);
            SearchResult r = builtinAi.analyze(cur, 5, 220, true);
            res.engineOk = r.valid;
            res.bestMove = r.bestMoveUci;
            res.predictedReply = r.predictedReplyUci;
            res.afterCp = r.scoreCpWhitePov;
            res.afterIsMate = r.isMate;
            res.afterMateIn = r.mateIn;
        }

        if (job.gen != g_gameGen.load()) continue;
        {
            std::lock_guard<std::mutex> lk(g_resultMutex);
            g_resultQueue.push(std::move(res));
        }
        if (g_hwnd) PostMessageW(g_hwnd, WM_APP_ENGINE_DONE, 0, 0);
    }
}

void requestBotMove(HWND hwnd) {
    if (g_puzzleMode || g_gameOver || !g_botEnabled || g_engine.turn() != g_botColor) return;
    if (g_engine.gameStatus() != GameStatus::Ongoing) return;
    g_botThinking = true;
    g_pendingBotMove.clear();
    ensureAnimTimer(hwnd);

    EngineJob job;
    job.kind = JobKind::BotMove;
    job.gen = g_gameGen.load();
    job.moverWhite = (g_botColor == Color::White);
    job.botLevel = g_botLevel;
    job.nextFen = g_engine.toFen();
    job.nextHist = g_engine.historyUci();
    enqueueJob(std::move(job));
}

void startMatchFromConfig(HWND hwnd) {
    g_gameGen.fetch_add(1);
    clearPendingJobs();
    g_showSetup = false;
    g_showSummary = false;
    g_puzzleMode = false;
    g_gameOver = false;
    g_botThinking = false;
    g_pendingBotMove.clear();
    g_premoveUci.clear();
    g_activeThreats.clear();
    g_anim = ChessMotionGfx::MoveAnim{};
    g_drag = ChessMotionGfx::DragState{};
    g_burst.active = false;
    g_fireworks.active = false;
    g_badge.active = false;
    g_promoPending = false;
    g_reviewPly = -1;
    clearAnnotations();

    if (hwnd) {
        KillTimer(hwnd, ID_TIMER_BOT);
        SetTimer(hwnd, ID_TIMER_CLOCK, 100, nullptr);
    }

    // Apply Expertise Level
    if (g_expertise == ExpertiseLevel::Beginner) g_botLevel = 2;
    else if (g_expertise == ExpertiseLevel::Intermediate) g_botLevel = 5;
    else g_botLevel = 8;

    // Apply Play Side
    if (g_playSide == PlaySide::White) {
        g_botEnabled = true; g_botColor = Color::Black; g_flipped = false;
    } else if (g_playSide == PlaySide::Black) {
        g_botEnabled = true; g_botColor = Color::White; g_flipped = true;
    } else {
        g_botEnabled = false; g_flipped = false;
    }

    // Apply Time Control
    if (g_timeControl == TimeControl::Blitz5_3) {
        g_whiteClockMs = 5LL * 60 * 1000; g_blackClockMs = 5LL * 60 * 1000; g_incrementMs = 3000;
        g_clockRunning = true;
    } else if (g_timeControl == TimeControl::Rapid10_5) {
        g_whiteClockMs = 10LL * 60 * 1000; g_blackClockMs = 10LL * 60 * 1000; g_incrementMs = 5000;
        g_clockRunning = true;
    } else {
        g_whiteClockMs = 0; g_blackClockMs = 0; g_incrementMs = 0;
        g_clockRunning = false;
    }
    g_lastClockTick = GetTickCount();
    g_lowTimeWarnedW = g_lowTimeWarnedB = false;

    g_engine.reset();
    g_notes.clear();
    g_evalHistory = {0};
    g_hasSelection = false;
    g_selRow = g_selCol = -1;
    rebuildSelectionTargets();
    g_moveScroll = 0;
    g_evalCp = 0;
    g_isMate = false;
    g_mateIn = 0;
    g_evalDisplayFrac = 0.5;
    g_evalTargetFrac = 0.5;
    g_showPlayerEval = false;
    g_playerRating = "Ready";
    g_playerGrade = MoveGrade::Good;
    g_playerNote = (g_expertise == ExpertiseLevel::Beginner)
        ? "Guided Mode ON! Red '!' dots warn of unsafe squares. Press H for 2-step Predictions."
        : "Game started! Press H anytime for AI Move Predictions.";
    g_bestArrowUci.clear();
    g_hintArrowUci.clear();
    g_predictReplyArrowUci.clear();
    g_gameResultText.clear();
    g_engineStatus = g_engineConnected.load() ? "Stockfish UCI" : "Built-in Tactical AI";

    g_toast.show(L"\u265E Match Ready! Good luck!", Theme::AccentTeal, 2000);
    g_sound.play(ChessMotionGfx::SoundFx::Cue::Notify);

    if (hwnd) {
        RECT rc; GetClientRect(hwnd, &rc);
        layoutControls(rc.right - rc.left, rc.bottom - rc.top);
        ensureAnimTimer(hwnd);
        if (g_botEnabled && g_engine.turn() == g_botColor) {
            SetTimer(hwnd, ID_TIMER_BOT, 450, nullptr);
        }
    }
}

void startPuzzle(HWND hwnd, size_t idx) {
    const auto& list = builtInPuzzles();
    g_puzzleIndex = idx % list.size();
    const auto& pz = list[g_puzzleIndex];

    g_gameGen.fetch_add(1);
    clearPendingJobs();
    g_showSetup = false;
    g_showSummary = false;
    g_puzzleMode = true;
    g_puzzleSolved = false;
    g_gameOver = false;
    g_botEnabled = false;
    g_botThinking = false;
    g_clockRunning = false;
    g_premoveUci.clear();
    g_activeThreats.clear();
    g_anim = ChessMotionGfx::MoveAnim{};
    g_drag = ChessMotionGfx::DragState{};
    g_burst.active = false;
    g_fireworks.active = false;
    g_badge.active = false;
    g_promoPending = false;
    g_reviewPly = -1;
    clearAnnotations();

    g_engine.loadFen(pz.fen);
    g_flipped = (g_engine.turn() == Color::Black);
    g_notes.clear();
    g_evalHistory = {0};
    g_hasSelection = false;
    rebuildSelectionTargets();
    g_bestArrowUci.clear();
    g_hintArrowUci.clear();
    g_predictReplyArrowUci.clear();
    g_gameResultText.clear();
    g_showPlayerEval = true;
    g_playerRating = "Puzzle";
    g_playerGrade = MoveGrade::Great;
    g_playerNote = pz.title + " (" + pz.theme + ")\n" + pz.hintText;

    g_toast.show(L"\U0001F9E9 Puzzle " + std::to_wstring(g_puzzleIndex + 1) + L": " + toWide(pz.title),
                 Theme::AccentPurp, 2600);
    g_sound.play(ChessMotionGfx::SoundFx::Cue::Notify);

    if (hwnd) {
        RECT rc; GetClientRect(hwnd, &rc);
        layoutControls(rc.right - rc.left, rc.bottom - rc.top);
        ensureAnimTimer(hwnd);
    }
}

void requestPrediction(HWND hwnd) {
    if (g_gameOver || g_reviewPly >= 0) return;
    if (g_puzzleMode) {
        const auto& pz = builtInPuzzles()[g_puzzleIndex];
        g_hintArrowUci = pz.solutionUci;
        g_predictReplyArrowUci.clear();
        g_toast.show(L"\U0001F4A1 Hint: Try " + toWide(g_engine.uciToSan(pz.solutionUci)) + L"!",
                     Theme::AccentBlue, 2400);
        g_sound.play(ChessMotionGfx::SoundFx::Cue::Notify);
        ensureAnimTimer(hwnd);
        return;
    }
    g_toast.show(L"\U0001F52E Predicting best move & reply...", Theme::AccentBlue, 1400);
    ensureAnimTimer(hwnd);

    EngineJob job;
    job.kind = JobKind::Predict;
    job.gen = g_gameGen.load();
    job.moverWhite = (g_engine.turn() == Color::White);
    job.nextFen = g_engine.toFen();
    job.nextHist = g_engine.historyUci();
    enqueueJob(std::move(job));
}

bool executeMove(HWND hwnd, const std::string& uci, bool isBotMove, bool silentReplay = false) {
    if (!silentReplay && (g_gameOver || g_engine.gameStatus() != GameStatus::Ongoing)) return false;
    if (!g_engine.isValidUci(uci)) return false;

    // Puzzle mode validation
    if (g_puzzleMode && !silentReplay) {
        const auto& pz = builtInPuzzles()[g_puzzleIndex];
        ChessEngine test = g_engine;
        test.makeMove(uci);
        bool isMateSolved = (test.gameStatus() == GameStatus::CheckmateWhiteWins ||
                             test.gameStatus() == GameStatus::CheckmateBlackWins);
        if (uci != pz.solutionUci && !isMateSolved) {
            g_puzzleStreak = 0;
            g_sound.play(ChessMotionGfx::SoundFx::Cue::Blunder);
            g_toast.show(L"\u274C Not quite! Try another move or press H for a Hint.", Theme::AccentOrg, 2400);
            ensureAnimTimer(hwnd);
            return false;
        }
    }

    g_reviewPly = -1;
    clearAnnotations();
    g_hintArrowUci.clear();
    g_predictReplyArrowUci.clear();
    g_activeThreats.clear();

    int r1 = 0, c1 = 0, r2 = 0, c2 = 0;
    ChessEngine::parseSquare(uci.substr(0, 2), r1, c1);
    ChessEngine::parseSquare(uci.substr(2, 2), r2, c2);

    bool moverWhite = (g_engine.turn() == Color::White);
    int legalCount = static_cast<int>(g_engine.allLegalMoves().size());
    std::string prevFen = g_engine.toFen();
    auto prevHist = g_engine.historyUci();

    if (!g_engine.makeMove(uci, g_evalCp, g_bestArrowUci, g_isMate, g_mateIn)) return false;

    // Apply clock increment to the side that just moved
    if (g_clockRunning && g_incrementMs > 0) {
        if (moverWhite) g_whiteClockMs += g_incrementMs;
        else g_blackClockMs += g_incrementMs;
    }

    const Move& played = g_engine.history().back();
    int afterCp = g_engine.materialBalanceCp();
    bool isSacrifice = g_engine.isLastMoveSacrifice();
    std::string nextFen = g_engine.toFen();
    auto nextHist = g_engine.historyUci();
    char finalPieceCh = ChessEngine::pieceChar(g_engine.pieceAt(r2, c2));

    MoveAnnotation note;
    note.uci = played.uci;
    note.san = played.san;
    note.fenAfter = nextFen;
    note.isBotMove = isBotMove;
    note.evalAfterCp = afterCp;
    if (silentReplay) {
        note.gradeLabel = "Loaded";
        note.note = "Loaded from save file.";
    } else if (isBotMove) {
        note.gradeLabel = "Bot";
        note.note = "Bot Lv " + std::to_string(g_botLevel) + " played " + note.san + ".";
    } else if (g_puzzleMode) {
        note.gradeLabel = "Solved!";
        note.grade = MoveGrade::Brilliant;
        note.note = "Puzzle solved with " + note.san + "!";
        note.analyzed = true;
    } else {
        note.gradeLabel = "Reviewing";
        note.note = "Analyzing " + note.san + "...";
        g_showPlayerEval = true;
        g_playerRating = "Reviewing";
        g_playerNote = note.note;
        g_bestArrowUci.clear();
    }
    g_notes.push_back(std::move(note));
    g_evalHistory.push_back(afterCp);
    g_evalCp = afterCp;
    g_isMate = false;
    g_mateIn = 0;
    updateEvalTarget();

    g_hasSelection = false;
    rebuildSelectionTargets();
    g_moveScroll = std::max(0, static_cast<int>((g_notes.size() + 1) / 2) - 6);

    if (!silentReplay) {
        DWORD now = GetTickCount();
        DWORD dur = isBotMove ? 185UL : 145UL;
        g_anim.primary = { true, finalPieceCh, r1, c1, r2, c2, now, dur };
        if (played.isCastle) {
            int rookFromC = (c2 == 6) ? 7 : 0;
            int rookToC   = (c2 == 6) ? 5 : 3;
            char rookCh = ChessEngine::pieceChar(g_engine.pieceAt(r1, rookToC));
            g_anim.secondary = { true, rookCh, r1, rookFromC, r1, rookToC, now, dur };
            g_toast.show(L"\U0001F3F0 Castled! King is safe!", Theme::AccentTeal, 1800);
        } else {
            g_anim.secondary.active = false;
        }

        bool isCapture = !played.captured.empty();
        if (isCapture) g_burst.trigger(r2, c2, RGB(255, 196, 72));

        // Puzzle solved celebration
        if (g_puzzleMode) {
            g_puzzleSolved = true;
            ++g_puzzleStreak;
            g_playerRating = "SOLVED!";
            g_playerGrade = MoveGrade::Brilliant;
            g_playerNote = "Awesome find (" + played.san + ")! Streak: " + std::to_string(g_puzzleStreak) +
                           "\nClick 'Puzzles' or press Space for the next puzzle!";
            RECT rc; GetClientRect(hwnd, &rc);
            int pad, barW, boardX, boardY, sq, boardSize;
            computeBoardMetrics(rc.right - rc.left, rc.bottom - rc.top, pad, barW, boardX, boardY, sq, boardSize);
            g_fireworks.trigger(boardX + boardSize * 0.5f, boardY + boardSize * 0.45f);
            g_toast.show(L"\U0001F389 Puzzle Solved! Streak: " + std::to_wstring(g_puzzleStreak) + L" \U0001F525",
                         Theme::AccentGrn, 3200);
            g_sound.play(ChessMotionGfx::SoundFx::Cue::GameOver);
            ensureAnimTimer(hwnd);
            return true;
        }

        GameStatus st = g_engine.gameStatus();
        if (st != GameStatus::Ongoing) {
            bool humanWon = (st == GameStatus::CheckmateWhiteWins && g_playSide != PlaySide::Black) ||
                            (st == GameStatus::CheckmateBlackWins && g_playSide == PlaySide::Black);
            triggerGameOver(hwnd, ChessEngine::statusToText(st), humanWon);
            return true;
        }

        if (g_engine.isKingInCheck(g_engine.turn())) {
            g_sound.play(ChessMotionGfx::SoundFx::Cue::Check);
            g_toast.show(L"\u26A1 Check! Protect your King!", Theme::AccentRed, 2000);
        } else if (played.isCastle) {
            g_sound.play(ChessMotionGfx::SoundFx::Cue::Castle);
        } else if (isCapture) {
            g_sound.play(ChessMotionGfx::SoundFx::Cue::Capture);
        } else {
            g_sound.play(ChessMotionGfx::SoundFx::Cue::Move);
        }

        ensureAnimTimer(hwnd);

        // Queue async move evaluation
        EngineJob job;
        job.kind = JobKind::EvalMove;
        job.gen = g_gameGen.load();
        job.moveIndex = g_notes.size() - 1;
        job.isBotMove = isBotMove;
        job.moverWhite = moverWhite;
        job.isSacrifice = isSacrifice;
        job.legalCount = legalCount;
        job.playedUci = played.uci;
        job.prevFen = std::move(prevFen);
        job.nextFen = std::move(nextFen);
        job.prevHist = std::move(prevHist);
        job.nextHist = std::move(nextHist);
        enqueueJob(std::move(job));

        if (!isBotMove && g_botEnabled && g_engine.turn() == g_botColor) {
            requestBotMove(hwnd);
        } else if (isBotMove) {
            // Check if user queued a premove!
            if (!g_premoveUci.empty()) {
                std::string pm = g_premoveUci;
                g_premoveUci.clear();
                if (g_engine.isValidUci(pm)) {
                    executeMove(hwnd, pm, false, false);
                    return true;
                }
            }
            refreshThreatRadar();
        }
    }
    return true;
}

void undoLastTurn(HWND hwnd) {
    if (g_puzzleMode) {
        startPuzzle(hwnd, g_puzzleIndex);
        return;
    }
    if (g_engine.history().empty()) return;
    g_gameGen.fetch_add(1);
    clearPendingJobs();
    g_gameOver = false;
    g_showSummary = false;
    g_botThinking = false;
    g_pendingBotMove.clear();
    g_premoveUci.clear();
    g_anim = ChessMotionGfx::MoveAnim{};
    g_drag = ChessMotionGfx::DragState{};
    g_burst.active = false;
    g_badge.active = false;
    g_promoPending = false;
    g_reviewPly = -1;
    g_hintArrowUci.clear();
    g_predictReplyArrowUci.clear();
    clearAnnotations();
    KillTimer(hwnd, ID_TIMER_BOT);

    Move undone;
    if (g_engine.undoMove(&undone) && !g_notes.empty()) {
        g_notes.pop_back();
        if (g_evalHistory.size() > 1) g_evalHistory.pop_back();
    }
    if (g_botEnabled && g_engine.turn() == g_botColor && !g_engine.history().empty()) {
        if (g_engine.undoMove(&undone) && !g_notes.empty()) {
            g_notes.pop_back();
            if (g_evalHistory.size() > 1) g_evalHistory.pop_back();
        }
    }

    if (g_notes.empty()) {
        g_evalCp = 0; g_isMate = false; g_mateIn = 0;
        updateEvalTarget();
        g_showPlayerEval = false;
        g_bestArrowUci.clear();
    } else {
        const MoveAnnotation& last = g_notes.back();
        g_evalCp = last.evalAfterCp;
        g_isMate = last.isMate;
        g_mateIn = last.mateIn;
        updateEvalTarget();
        g_showPlayerEval = !last.isBotMove && last.analyzed;
        g_playerRating = last.gradeLabel;
        g_playerGrade = last.grade;
        g_playerNote = last.note;
        g_bestArrowUci = (!last.bestMove.empty() && last.bestMove != last.uci) ? last.bestMove : "";
    }
    g_hasSelection = false;
    g_gameResultText.clear();
    rebuildSelectionTargets();
    refreshThreatRadar();
    ensureAnimTimer(hwnd);
}

void tryPlayerMove(HWND hwnd, int fr, int fc, int tr, int tc) {
    if (g_engine.isPromotionMove(fr, fc, tr, tc)) {
        std::string test = ChessEngine::toUci(fr, fc, tr, tc, PieceType::Queen);
        if (g_engine.isValidUci(test)) {
            g_promoPending = true;
            g_promoFromR = fr; g_promoFromC = fc;
            g_promoToR = tr;   g_promoToC = tc;
            InvalidateRect(hwnd, nullptr, FALSE);
            return;
        }
    }
    std::string uci = ChessEngine::toUci(fr, fc, tr, tc);
    executeMove(hwnd, uci, false, false);
}

// --- Hit-test rectangles for Setup & Summary overlays ---
struct SetupLayout {
    RECT expRects[3]{};
    RECT sideRects[3]{};
    RECT timeRects[3]{};
    RECT startRect{};
    RECT puzzleRect{};
};

SetupLayout computeSetupLayout(int w, int h) {
    SetupLayout lo;
    int cw = 560, ch = 430;
    int cx = (w - cw) / 2;
    int cy = (h - ch) / 2;
    int pad = 28;
    int gap = 12;
    int itemW = (cw - pad * 2 - gap * 2) / 3;

    int y1 = cy + 96;
    int y2 = cy + 190;
    int y3 = cy + 276;
    for (int i = 0; i < 3; ++i) {
        int x = cx + pad + i * (itemW + gap);
        lo.expRects[i]  = { x, y1, x + itemW, y1 + 64 };
        lo.sideRects[i] = { x, y2, x + itemW, y2 + 54 };
        lo.timeRects[i] = { x, y3, x + itemW, y3 + 52 };
    }
    int btnW = (cw - pad * 2 - 14) / 2;
    int yb = cy + ch - 68;
    lo.startRect  = { cx + pad, yb, cx + pad + btnW, yb + 46 };
    lo.puzzleRect = { cx + pad + btnW + 14, yb, cx + cw - pad, yb + 46 };
    return lo;
}

struct SummaryLayout {
    RECT rematchRect{};
    RECT reviewRect{};
};

SummaryLayout computeSummaryLayout(int boardX, int boardY, int boardSize) {
    SummaryLayout lo;
    int cw = std::min(boardSize - 40, 380);
    int ch = 210;
    int cx = boardX + (boardSize - cw) / 2;
    int cy = boardY + (boardSize - ch) / 2;
    int bw = (cw - 48) / 2;
    int by = cy + ch - 54;
    lo.rematchRect = { cx + 18, by, cx + 18 + bw, by + 38 };
    lo.reviewRect  = { cx + 30 + bw, by, cx + cw - 18, by + 38 };
    return lo;
}

bool ptInRect(int x, int y, const RECT& r) noexcept {
    return x >= r.left && x <= r.right && y >= r.top && y <= r.bottom;
}

void drawPromoOverlay(Gdiplus::Graphics& g, int boardX, int boardY, int boardSize, int sq) {
    bool white = (g_engine.turn() == Color::White);
    int boxW = sq * 4 + 28;
    int boxH = sq + 42;
    int bx = boardX + (boardSize - boxW) / 2;
    int by = boardY + (boardSize - boxH) / 2;

    Gdiplus::SolidBrush dim(Gdiplus::Color(165, 0, 0, 0));
    g.FillRectangle(&dim, boardX, boardY, boardSize, boardSize);

    ChessMotionGfx::fillRoundedRect(
        g, static_cast<float>(bx), static_cast<float>(by),
        static_cast<float>(boxW), static_cast<float>(boxH), 12.0f,
        Gdiplus::Color(248, 22, 28, 39), Gdiplus::Color(255, 212, 175, 96), 2.5f);

    const auto& th = ChessMotionGfx::kThemes[static_cast<size_t>(g_themeIndex)];
    const char pieces[4] = { 'Q', 'R', 'B', 'N' };
    for (int i = 0; i < 4; ++i) {
        char p = white ? pieces[i] : static_cast<char>(std::tolower(static_cast<unsigned char>(pieces[i])));
        Gdiplus::RectF slot(static_cast<Gdiplus::REAL>(bx + 14 + i * sq),
                            static_cast<Gdiplus::REAL>(by + 26),
                            static_cast<Gdiplus::REAL>(sq),
                            static_cast<Gdiplus::REAL>(sq));
        COLORREF sc = (i % 2 == 0) ? th.lightSq : th.darkSq;
        Gdiplus::SolidBrush sbg(Gdiplus::Color(255, GetRValue(sc), GetGValue(sc), GetBValue(sc)));
        g.FillRectangle(&sbg, slot);
        if (g_useNeoPieces) ChessMotionGfx::drawNeoPiece(g, slot, p);
        else ChessMotionGfx::drawSymbolPiece(g, slot, p);
    }
}

void drawSetupOverlay(Gdiplus::Graphics& g, int w, int h) {
    Gdiplus::SolidBrush dim(Gdiplus::Color(185, 7, 10, 18));
    g.FillRectangle(&dim, 0, 0, w, h);

    int cw = 560, ch = 430;
    int cx = (w - cw) / 2;
    int cy = (h - ch) / 2;

    ChessMotionGfx::fillRoundedRect(
        g, static_cast<float>(cx), static_cast<float>(cy),
        static_cast<float>(cw), static_cast<float>(ch), 16.0f,
        Gdiplus::Color(252, 19, 25, 38), Gdiplus::Color(255, 212, 175, 96), 2.0f);

    Gdiplus::FontFamily ffEmoji(L"Segoe UI Emoji");
    Gdiplus::Font titleF(&ffEmoji, 24.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font subF(&ffEmoji, 13.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::Font secF(&ffEmoji, 12.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font btnF(&ffEmoji, 15.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::StringFormat sfC;
    sfC.SetAlignment(Gdiplus::StringAlignmentCenter);
    sfC.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::StringFormat sfL;
    sfL.SetAlignment(Gdiplus::StringAlignmentNear);
    sfL.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    Gdiplus::SolidBrush whiteBr(Gdiplus::Color(255, 248, 250, 252));
    Gdiplus::SolidBrush mutedBr(Gdiplus::Color(255, 148, 163, 184));
    Gdiplus::SolidBrush goldBr(Gdiplus::Color(255, 234, 198, 114));

    Gdiplus::RectF tR(static_cast<float>(cx), static_cast<float>(cy + 16), static_cast<float>(cw), 34.0f);
    g.DrawString(L"\u265A Chess Coach Pro 3D", -1, &titleF, tR, &sfC, &whiteBr);
    Gdiplus::RectF sR(static_cast<float>(cx), static_cast<float>(cy + 48), static_cast<float>(cw), 22.0f);
    g.DrawString(L"Choose your expertise, side, and clock to begin", -1, &subF, sR, &sfC, &mutedBr);

    SetupLayout lo = computeSetupLayout(w, h);

    auto drawSection = [&](const wchar_t* label, int y) {
        Gdiplus::RectF lr(static_cast<float>(cx + 28), static_cast<float>(y), 250.0f, 18.0f);
        g.DrawString(label, -1, &secF, lr, &sfL, &goldBr);
    };
    drawSection(L"1. YOUR EXPERTISE LEVEL", cy + 74);
    drawSection(L"2. CHOOSE YOUR SIDE", cy + 168);
    drawSection(L"3. TIME CONTROL", cy + 254);

    auto drawChoice = [&](const RECT& r, const wchar_t* title, const wchar_t* sub, bool selected) {
        Gdiplus::Color bg = selected ? Gdiplus::Color(255, 34, 58, 94) : Gdiplus::Color(255, 28, 36, 52);
        Gdiplus::Color bd = selected ? Gdiplus::Color(255, 56, 189, 248) : Gdiplus::Color(255, 56, 68, 92);
        ChessMotionGfx::fillRoundedRect(
            g, static_cast<float>(r.left), static_cast<float>(r.top),
            static_cast<float>(r.right - r.left), static_cast<float>(r.bottom - r.top),
            10.0f, bg, bd, selected ? 2.2f : 1.0f);
        if (sub && sub[0]) {
            Gdiplus::RectF tr(static_cast<float>(r.left), static_cast<float>(r.top + 8),
                              static_cast<float>(r.right - r.left), 24.0f);
            Gdiplus::RectF sr(static_cast<float>(r.left), static_cast<float>(r.top + 32),
                              static_cast<float>(r.right - r.left), 22.0f);
            g.DrawString(title, -1, &btnF, tr, &sfC, &whiteBr);
            g.DrawString(sub, -1, &subF, sr, &sfC, &mutedBr);
        } else {
            Gdiplus::RectF tr(static_cast<float>(r.left), static_cast<float>(r.top),
                              static_cast<float>(r.right - r.left), static_cast<float>(r.bottom - r.top));
            g.DrawString(title, -1, &btnF, tr, &sfC, &whiteBr);
        }
    };

    drawChoice(lo.expRects[0], L"\U0001F331 Beginner",     L"Threats + Danger Dots", g_expertise == ExpertiseLevel::Beginner);
    drawChoice(lo.expRects[1], L"\u2694\uFE0F Intermediate", L"Smart Coach + Hints", g_expertise == ExpertiseLevel::Intermediate);
    drawChoice(lo.expRects[2], L"\U0001F451 Master",       L"Pure Challenge (Lv 8)", g_expertise == ExpertiseLevel::Master);

    drawChoice(lo.sideRects[0], L"\u2654 Play White", L"", g_playSide == PlaySide::White);
    drawChoice(lo.sideRects[1], L"\u265A Play Black", L"", g_playSide == PlaySide::Black);
    drawChoice(lo.sideRects[2], L"\U0001F465 2-Player", L"", g_playSide == PlaySide::TwoPlayer);

    drawChoice(lo.timeRects[0], L"\u221E Casual",     L"", g_timeControl == TimeControl::Casual);
    drawChoice(lo.timeRects[1], L"\u26A1 5+3 Blitz",  L"", g_timeControl == TimeControl::Blitz5_3);
    drawChoice(lo.timeRects[2], L"\u23F1 10+5 Rapid", L"", g_timeControl == TimeControl::Rapid10_5);

    // Start & Puzzles CTA buttons
    ChessMotionGfx::fillRoundedRect(
        g, static_cast<float>(lo.startRect.left), static_cast<float>(lo.startRect.top),
        static_cast<float>(lo.startRect.right - lo.startRect.left),
        static_cast<float>(lo.startRect.bottom - lo.startRect.top),
        12.0f, Gdiplus::Color(255, 22, 163, 74), Gdiplus::Color(255, 134, 239, 172), 1.8f);
    Gdiplus::RectF sr1(static_cast<float>(lo.startRect.left), static_cast<float>(lo.startRect.top),
                       static_cast<float>(lo.startRect.right - lo.startRect.left),
                       static_cast<float>(lo.startRect.bottom - lo.startRect.top));
    g.DrawString(L"\u25B6 Start Match", -1, &btnF, sr1, &sfC, &whiteBr);

    ChessMotionGfx::fillRoundedRect(
        g, static_cast<float>(lo.puzzleRect.left), static_cast<float>(lo.puzzleRect.top),
        static_cast<float>(lo.puzzleRect.right - lo.puzzleRect.left),
        static_cast<float>(lo.puzzleRect.bottom - lo.puzzleRect.top),
        12.0f, Gdiplus::Color(255, 109, 40, 217), Gdiplus::Color(255, 196, 181, 253), 1.8f);
    Gdiplus::RectF sr2(static_cast<float>(lo.puzzleRect.left), static_cast<float>(lo.puzzleRect.top),
                       static_cast<float>(lo.puzzleRect.right - lo.puzzleRect.left),
                       static_cast<float>(lo.puzzleRect.bottom - lo.puzzleRect.top));
    g.DrawString(L"\U0001F9E9 Puzzle Trainer", -1, &btnF, sr2, &sfC, &whiteBr);
}

void drawSummaryOverlay(Gdiplus::Graphics& g, int boardX, int boardY, int boardSize) {
    int cw = std::min(boardSize - 40, 380);
    int ch = 210;
    int cx = boardX + (boardSize - cw) / 2;
    int cy = boardY + (boardSize - ch) / 2;

    ChessMotionGfx::fillRoundedRect(
        g, static_cast<float>(cx), static_cast<float>(cy),
        static_cast<float>(cw), static_cast<float>(ch), 14.0f,
        Gdiplus::Color(246, 18, 24, 38), Gdiplus::Color(255, 212, 175, 96), 2.2f);

    Gdiplus::FontFamily ff(L"Segoe UI Emoji");
    Gdiplus::Font titleF(&ff, 19.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font bodyF(&ff, 14.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::Font btnF(&ff, 14.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::StringFormat sfC;
    sfC.SetAlignment(Gdiplus::StringAlignmentCenter);
    sfC.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    Gdiplus::SolidBrush whiteBr(Gdiplus::Color(255, 248, 250, 252));
    Gdiplus::SolidBrush mutedBr(Gdiplus::Color(255, 190, 204, 224));

    Gdiplus::RectF tR(static_cast<float>(cx + 12), static_cast<float>(cy + 16), static_cast<float>(cw - 24), 32.0f);
    std::wstring titleW = L"\U0001F3C6 " + toWide(g_gameResultText);
    g.DrawString(titleW.c_str(), -1, &titleF, tR, &sfC, &whiteBr);

    double wAcc = 100.0, bAcc = 100.0;
    recomputeAccuracy(wAcc, bAcc);
    int bril = 0, great = 0, blun = 0;
    for (const auto& n : g_notes) {
        if (!n.analyzed || n.isBotMove) continue;
        if (n.grade == MoveGrade::Brilliant) ++bril;
        else if (n.grade == MoveGrade::Great) ++great;
        else if (n.grade == MoveGrade::Blunder) ++blun;
    }

    wchar_t statsBuf[160];
    std::swprintf(statsBuf, 160,
                  L"Accuracy: White %.1f%%  |  Black %.1f%%\nBrilliant: %d   Great: %d   Blunders: %d",
                  wAcc, bAcc, bril, great, blun);
    Gdiplus::RectF sR(static_cast<float>(cx + 16), static_cast<float>(cy + 58), static_cast<float>(cw - 32), 78.0f);
    g.DrawString(statsBuf, -1, &bodyF, sR, &sfC, &mutedBr);

    SummaryLayout lo = computeSummaryLayout(boardX, boardY, boardSize);
    ChessMotionGfx::fillRoundedRect(
        g, static_cast<float>(lo.rematchRect.left), static_cast<float>(lo.rematchRect.top),
        static_cast<float>(lo.rematchRect.right - lo.rematchRect.left),
        static_cast<float>(lo.rematchRect.bottom - lo.rematchRect.top),
        10.0f, Gdiplus::Color(255, 22, 163, 74), Gdiplus::Color(255, 134, 239, 172), 1.5f);
    Gdiplus::RectF b1(static_cast<float>(lo.rematchRect.left), static_cast<float>(lo.rematchRect.top),
                      static_cast<float>(lo.rematchRect.right - lo.rematchRect.left),
                      static_cast<float>(lo.rematchRect.bottom - lo.rematchRect.top));
    g.DrawString(L"\U0001F504 Rematch", -1, &btnF, b1, &sfC, &whiteBr);

    ChessMotionGfx::fillRoundedRect(
        g, static_cast<float>(lo.reviewRect.left), static_cast<float>(lo.reviewRect.top),
        static_cast<float>(lo.reviewRect.right - lo.reviewRect.left),
        static_cast<float>(lo.reviewRect.bottom - lo.reviewRect.top),
        10.0f, Gdiplus::Color(255, 37, 99, 235), Gdiplus::Color(255, 147, 197, 253), 1.5f);
    Gdiplus::RectF b2(static_cast<float>(lo.reviewRect.left), static_cast<float>(lo.reviewRect.top),
                      static_cast<float>(lo.reviewRect.right - lo.reviewRect.left),
                      static_cast<float>(lo.reviewRect.bottom - lo.reviewRect.top));
    g.DrawString(L"\U0001F50D Review Game", -1, &btnF, b2, &sfC, &whiteBr);
}

void paintScene(HWND hwnd, HDC hdc) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    int w = std::max<int>(1, rc.right - rc.left);
    int h = std::max<int>(1, rc.bottom - rc.top);

    HDC mem = ensureBackbuffer(hdc, w, h);

    FillRect(mem, &rc, g_gdi.bgBrush);
    SetBkMode(mem, TRANSPARENT);

    int pad, barW, boardX, boardY, sq, boardSize;
    computeBoardMetrics(w, h, pad, barW, boardX, boardY, sq, boardSize);
    const auto& th = ChessMotionGfx::kThemes[static_cast<size_t>(g_themeIndex)];
    const ChessEngine& board = activeBoard();
    DWORD nowTick = GetTickCount();

    // Smoothly animated evaluation bar
    RECT bar = { pad, boardY, pad + barW, boardY + boardSize };
    FillRect(mem, &bar, g_gdi.blackBarBrush);
    double whiteFrac = g_flipped ? (1.0 - g_evalDisplayFrac) : g_evalDisplayFrac;
    int whiteH = static_cast<int>(std::clamp(whiteFrac, 0.0, 1.0) * boardSize);
    RECT wBar = { pad, boardY + boardSize - whiteH, pad + barW, boardY + boardSize };
    FillRect(mem, &wBar, g_gdi.whiteBarBrush);

    // Last move coordinates
    int lr1 = -1, lc1 = -1, lr2 = -1, lc2 = -1;
    if (g_reviewPly >= 0 && g_reviewPly < static_cast<int>(g_engine.history().size())) {
        const Move& lm = g_engine.history()[static_cast<size_t>(g_reviewPly)];
        lr1 = lm.fromRow; lc1 = lm.fromCol; lr2 = lm.toRow; lc2 = lm.toCol;
    } else if (!g_engine.history().empty()) {
        const Move& lm = g_engine.history().back();
        lr1 = lm.fromRow; lc1 = lm.fromCol; lr2 = lm.toRow; lc2 = lm.toCol;
    }

    bool inCheck = board.isKingInCheck(board.turn());
    char turnKing = (board.turn() == Color::White) ? 'K' : 'k';
    int checkVisR = -1, checkVisC = -1;

    // Premove squares
    int pmR1 = -1, pmC1 = -1, pmR2 = -1, pmC2 = -1;
    if (g_premoveUci.size() >= 4) {
        ChessEngine::parseSquare(g_premoveUci.substr(0, 2), pmR1, pmC1);
        ChessEngine::parseSquare(g_premoveUci.substr(2, 2), pmR2, pmC2);
    }

    HGDIOBJ oldFont = SelectObject(mem, g_gdi.coordFont);

    // Main GDI+ 3D Tabletop, Squares, Profile Bars, Pieces, Arrows, VFX
    {
        Gdiplus::Graphics g(mem);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);

        // --- Top & Bottom Player Profile Bars ---
        auto drawProfileBar = [&](bool isTop) {
            Color barColor = (isTop != g_flipped) ? Color::Black : Color::White;
            bool isBotBar = g_botEnabled && (barColor == g_botColor);
            bool isActiveTurn = !g_gameOver && (board.turn() == barColor);
            float by = isTop ? static_cast<float>(pad) : static_cast<float>(boardY + boardSize + 18);
            float bh = 42.0f;

            Gdiplus::Color bdCol = isActiveTurn
                ? Gdiplus::Color(255, 56, 189, 248)
                : Gdiplus::Color(255, 44, 54, 74);
            ChessMotionGfx::fillRoundedRect(
                g, static_cast<float>(boardX - 10), by, static_cast<float>(boardSize + 20), bh, 10.0f,
                Gdiplus::Color(255, 22, 29, 43), bdCol, isActiveTurn ? 1.8f : 1.0f);

            Gdiplus::FontFamily ff(L"Segoe UI Emoji");
            Gdiplus::Font nameF(&ff, 14.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
            Gdiplus::Font capF(&ff, 12.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
            Gdiplus::StringFormat sfL; sfL.SetAlignment(Gdiplus::StringAlignmentNear); sfL.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            Gdiplus::StringFormat sfC; sfC.SetAlignment(Gdiplus::StringAlignmentCenter); sfC.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            Gdiplus::SolidBrush txtMain(Gdiplus::Color(255, 241, 245, 249));
            Gdiplus::SolidBrush txtMuted(Gdiplus::Color(255, 148, 163, 184));
            Gdiplus::SolidBrush txtTeal(Gdiplus::Color(255, 45, 212, 191));

            std::wstring name;
            if (g_puzzleMode) {
                name = isTop ? L"\U0001F9E9 Tactical Puzzle" : (L"\U0001F525 Streak: " + std::to_wstring(g_puzzleStreak));
            } else if (isBotBar) {
                name = L"\U0001F916 AI Coach Bot (Lv " + std::to_wstring(g_botLevel) + L")";
                if (g_botThinking) {
                    int dots = static_cast<int>((nowTick / 320) % 4);
                    name += L"  Thinking";
                    for (int d = 0; d < dots; ++d) name += L".";
                }
            } else {
                const wchar_t* expName = (g_expertise == ExpertiseLevel::Beginner) ? L"Beginner"
                    : (g_expertise == ExpertiseLevel::Intermediate ? L"Intermediate" : L"Master");
                name = (barColor == Color::White ? L"\u2654 You (" : L"\u265A You (");
                name += expName; name += L")";
            }

            Gdiplus::RectF nR(static_cast<float>(boardX + 4), by, 280.0f, bh);
            g.DrawString(name.c_str(), -1, &nameF, nR, &sfL,
                         (isBotBar && g_botThinking) ? &txtTeal : &txtMain);

            // Captured pieces & +material badge
            int matDiff = board.materialBalanceCp();
            int sideAdv = (barColor == Color::White) ? matDiff : -matDiff;
            std::string caps = (barColor == Color::White) ? g_engine.capturedByWhite() : g_engine.capturedByBlack();
            std::wstring capStr = toWide(caps);
            if (sideAdv >= 100) {
                wchar_t mb[16];
                std::swprintf(mb, 16, L" +%d", sideAdv / 100);
                capStr += mb;
            }
            Gdiplus::RectF cR(static_cast<float>(boardX + 275), by, static_cast<float>(boardSize - 385), bh);
            g.DrawString(capStr.c_str(), -1, &capF, cR, &sfL, &txtMuted);

            // Live Chess Clock
            if (g_timeControl != TimeControl::Casual && !g_puzzleMode) {
                int64_t ms = (barColor == Color::White) ? g_whiteClockMs : g_blackClockMs;
                bool low = (ms < 30000);
                Gdiplus::Color clkBg = low ? Gdiplus::Color(255, 153, 27, 27)
                    : (isActiveTurn ? Gdiplus::Color(255, 30, 58, 98) : Gdiplus::Color(255, 15, 20, 30));
                float clkW = 92.0f;
                float clkX = static_cast<float>(boardX + boardSize - clkW + 2);
                ChessMotionGfx::fillRoundedRect(g, clkX, by + 5.0f, clkW, bh - 10.0f, 7.0f,
                                                clkBg, Gdiplus::Color(255, 71, 85, 105), 1.0f);
                Gdiplus::FontFamily ffMono(L"Consolas");
                Gdiplus::Font clkF(&ffMono, 17.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
                Gdiplus::RectF clkR(clkX, by + 5.0f, clkW, bh - 10.0f);
                g.DrawString(formatClock(ms).c_str(), -1, &clkF, clkR, &sfC, &txtMain);
            }
        };

        drawProfileBar(true);
        drawProfileBar(false);

        // --- 3D Beveled Board Frame ---
        ChessMotionGfx::draw3DBoardFrame(
            g, static_cast<float>(boardX), static_cast<float>(boardY),
            static_cast<float>(boardSize), th);

        // --- 3D-Shaded Squares ---
        Gdiplus::FontFamily ffCoord(L"Segoe UI");
        Gdiplus::Font coordF(&ffCoord, 11.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        for (int vr = 0; vr < 8; ++vr) {
            for (int vc = 0; vc < 8; ++vc) {
                int br = g_flipped ? (7 - vr) : vr;
                int bc = g_flipped ? (7 - vc) : vc;
                float sx = static_cast<float>(boardX + vc * sq);
                float sy = static_cast<float>(boardY + vr * sq);
                float sf = static_cast<float>(sq);

                COLORREF baseCol = ((br + bc) % 2 == 0) ? th.lightSq : th.darkSq;
                if (br == lr2 && bc == lc2) baseCol = th.lastTo;
                else if (br == lr1 && bc == lc1) baseCol = th.lastFrom;
                if (g_hasSelection && br == g_selRow && bc == g_selCol) baseCol = th.selected;
                if ((br == pmR1 && bc == pmC1) || (br == pmR2 && bc == pmC2)) baseCol = RGB(195, 76, 86);
                if (inCheck && ChessEngine::pieceChar(board.pieceAt(br, bc)) == turnKing) {
                    baseCol = RGB(220, 58, 58);
                    checkVisR = vr; checkVisC = vc;
                }

                // Subtle 3D square bevel shading (top-left brighter, bottom-right deeper)
                int r0 = std::min(255, static_cast<int>(GetRValue(baseCol)) + 10);
                int g0 = std::min(255, static_cast<int>(GetGValue(baseCol)) + 10);
                int b0 = std::min(255, static_cast<int>(GetBValue(baseCol)) + 10);
                int r1 = std::max(0, static_cast<int>(GetRValue(baseCol)) - 12);
                int g1 = std::max(0, static_cast<int>(GetGValue(baseCol)) - 12);
                int b1 = std::max(0, static_cast<int>(GetBValue(baseCol)) - 12);
                Gdiplus::LinearGradientBrush sqGrad(
                    Gdiplus::PointF(sx, sy), Gdiplus::PointF(sx + sf, sy + sf),
                    Gdiplus::Color(255, static_cast<BYTE>(r0), static_cast<BYTE>(g0), static_cast<BYTE>(b0)),
                    Gdiplus::Color(255, static_cast<BYTE>(r1), static_cast<BYTE>(g1), static_cast<BYTE>(b1)));
                g.FillRectangle(&sqGrad, sx, sy, sf, sf);

                // Right-click amber highlight
                if (g_userHighlights[br][bc]) {
                    Gdiplus::SolidBrush uhi(Gdiplus::Color(125, 245, 158, 11));
                    g.FillRectangle(&uhi, sx, sy, sf, sf);
                }

                // Coordinates
                if (vc == 0 || vr == 7) {
                    COLORREF cc = ((br + bc) % 2 == 0) ? th.darkSq : th.lightSq;
                    Gdiplus::SolidBrush cBr(Gdiplus::Color(225, GetRValue(cc), GetGValue(cc), GetBValue(cc)));
                    if (vc == 0) {
                        wchar_t rk[2] = { static_cast<wchar_t>(L'8' - br), 0 };
                        g.DrawString(rk, 1, &coordF, Gdiplus::PointF(sx + 3.0f, sy + 2.0f), &cBr);
                    }
                    if (vr == 7) {
                        wchar_t fl[2] = { static_cast<wchar_t>(L'a' + bc), 0 };
                        g.DrawString(fl, 1, &coordF, Gdiplus::PointF(sx + sf - 13.0f, sy + sf - 17.0f), &cBr);
                    }
                }
            }
        }

        // --- Beginner Threat Radar pulsing warning halos ---
        if (g_reviewPly < 0 && !g_activeThreats.empty()) {
            const auto& thr = g_activeThreats.front();
            int tvc = g_flipped ? (7 - thr.victimCol) : thr.victimCol;
            int tvr = g_flipped ? (7 - thr.victimRow) : thr.victimRow;
            ChessMotionGfx::drawCheckPulse(
                g, static_cast<float>(boardX + tvc * sq), static_cast<float>(boardY + tvr * sq),
                static_cast<float>(sq), nowTick, Gdiplus::Color(255, 245, 158, 11));
        }

        // --- Check pulsing halo ---
        if (checkVisR >= 0 && checkVisC >= 0) {
            ChessMotionGfx::drawCheckPulse(
                g, static_cast<float>(boardX + checkVisC * sq),
                static_cast<float>(boardY + checkVisR * sq),
                static_cast<float>(sq), nowTick);
        }

        // --- Static Pieces & Legal / Danger Target Dots ---
        for (int vr = 0; vr < 8; ++vr) {
            for (int vc = 0; vc < 8; ++vc) {
                int br = g_flipped ? (7 - vr) : vr;
                int bc = g_flipped ? (7 - vc) : vc;
                char p = ChessEngine::pieceChar(board.pieceAt(br, bc));
                bool skip = (g_reviewPly < 0) && (
                    (g_anim.primary.active && br == g_anim.primary.toRow && bc == g_anim.primary.toCol) ||
                    (g_anim.secondary.active && br == g_anim.secondary.toRow && bc == g_anim.secondary.toCol) ||
                    (g_drag.active && br == g_drag.fromRow && bc == g_drag.fromCol));

                if (p != '.' && !skip) {
                    Gdiplus::RectF pr(boardX + vc * sq + sq * 0.04f,
                                      boardY + vr * sq + sq * 0.04f,
                                      sq * 0.92f, sq * 0.92f);
                    if (g_useNeoPieces) ChessMotionGfx::drawNeoPiece(g, pr, p, 0.0f);
                    else ChessMotionGfx::drawSymbolPiece(g, pr, p, 0.0f);
                }

                if (g_hasSelection && g_legalTargets[br][bc]) {
                    bool unsafe = g_unsafeTargets[br][bc];
                    if (p == '.') {
                        if (unsafe) {
                            // Beginner Danger Dot (!)
                            Gdiplus::SolidBrush dbr(Gdiplus::Color(200, 220, 38, 38));
                            float diam = sq * 0.36f;
                            float dx = boardX + vc * sq + (sq - diam) * 0.5f;
                            float dy = boardY + vr * sq + (sq - diam) * 0.5f;
                            g.FillEllipse(&dbr, dx, dy, diam, diam);
                            Gdiplus::FontFamily ffB(L"Segoe UI");
                            Gdiplus::Font df(&ffB, diam * 0.7f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
                            Gdiplus::StringFormat sfC;
                            sfC.SetAlignment(Gdiplus::StringAlignmentCenter);
                            sfC.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                            Gdiplus::SolidBrush wbr(Gdiplus::Color(255, 255, 255, 255));
                            g.DrawString(L"!", 1, &df, Gdiplus::RectF(dx, dy, diam, diam), &sfC, &wbr);
                        } else {
                            Gdiplus::SolidBrush dot(Gdiplus::Color(115, 18, 28, 42));
                            g.FillEllipse(&dot,
                                          boardX + vc * sq + sq * 0.35f,
                                          boardY + vr * sq + sq * 0.35f,
                                          sq * 0.30f, sq * 0.30f);
                        }
                    } else {
                        Gdiplus::Pen ring(unsafe ? Gdiplus::Color(235, 245, 158, 11) : Gdiplus::Color(225, 220, 38, 38),
                                          std::max(3.2f, static_cast<float>(sq) * 0.075f));
                        g.DrawEllipse(&ring,
                                      boardX + vc * sq + 4.0f, boardY + vr * sq + 4.0f,
                                      static_cast<float>(sq) - 8.0f, static_cast<float>(sq) - 8.0f);
                    }
                }
            }
        }

        // --- Capture Particle Burst ---
        if (g_burst.active && g_reviewPly < 0) {
            int bvc = g_flipped ? (7 - g_burst.col) : g_burst.col;
            int bvr = g_flipped ? (7 - g_burst.row) : g_burst.row;
            ChessMotionGfx::drawCaptureBurst(
                g, g_burst,
                boardX + (bvc + 0.5f) * sq, boardY + (bvr + 0.5f) * sq,
                static_cast<float>(sq), nowTick);
        }

        // --- Arrows: Best Move (Green), Prediction Step 1 (Cyan), Step 2 Reply (Dashed Red), Threat, User ---
        auto drawUciArrow = [&](const std::string& uci, Gdiplus::Color col, bool dashed = false) {
            if (uci.size() < 4) return;
            int ar1 = 0, ac1 = 0, ar2 = 0, ac2 = 0;
            if (ChessEngine::parseSquare(uci.substr(0, 2), ar1, ac1) &&
                ChessEngine::parseSquare(uci.substr(2, 2), ar2, ac2)) {
                int vfc = g_flipped ? (7 - ac1) : ac1;
                int vfr = g_flipped ? (7 - ar1) : ar1;
                int vtc = g_flipped ? (7 - ac2) : ac2;
                int vtr = g_flipped ? (7 - ar2) : ar2;
                ChessMotionGfx::drawMoveArrow(
                    g,
                    boardX + (vfc + 0.5f) * sq, boardY + (vfr + 0.5f) * sq,
                    boardX + (vtc + 0.5f) * sq, boardY + (vtr + 0.5f) * sq,
                    static_cast<float>(sq), col, dashed);
            }
        };

        if (g_reviewPly < 0 && !g_promoPending && !g_showSetup) {
            if (!g_activeThreats.empty() && g_hintArrowUci.empty()) {
                const auto& thr = g_activeThreats.front();
                int vfc = g_flipped ? (7 - thr.attackerCol) : thr.attackerCol;
                int vfr = g_flipped ? (7 - thr.attackerRow) : thr.attackerRow;
                int vtc = g_flipped ? (7 - thr.victimCol)   : thr.victimCol;
                int vtr = g_flipped ? (7 - thr.victimRow)   : thr.victimRow;
                ChessMotionGfx::drawMoveArrow(
                    g, boardX + (vfc + 0.5f) * sq, boardY + (vfr + 0.5f) * sq,
                    boardX + (vtc + 0.5f) * sq, boardY + (vtr + 0.5f) * sq,
                    static_cast<float>(sq), Gdiplus::Color(185, 239, 68, 68), true);
            }
            if (g_showPlayerEval && !g_bestArrowUci.empty() && g_hintArrowUci.empty()) {
                drawUciArrow(g_bestArrowUci, Gdiplus::Color(185, 74, 222, 128), false);
            }
            if (!g_hintArrowUci.empty()) {
                drawUciArrow(g_hintArrowUci, Gdiplus::Color(220, 34, 211, 238), false);
            }
            if (!g_predictReplyArrowUci.empty()) {
                drawUciArrow(g_predictReplyArrowUci, Gdiplus::Color(215, 248, 113, 113), true);
            }
        }

        for (const auto& ua : g_userArrows) {
            int vfc = g_flipped ? (7 - ua.c1) : ua.c1;
            int vfr = g_flipped ? (7 - ua.r1) : ua.r1;
            int vtc = g_flipped ? (7 - ua.c2) : ua.c2;
            int vtr = g_flipped ? (7 - ua.r2) : ua.r2;
            ChessMotionGfx::drawMoveArrow(
                g, boardX + (vfc + 0.5f) * sq, boardY + (vfr + 0.5f) * sq,
                boardX + (vtc + 0.5f) * sq, boardY + (vtr + 0.5f) * sq,
                static_cast<float>(sq), Gdiplus::Color(195, 251, 146, 60), false);
        }

        // --- Active Glide Animations (King + Castling Rook) ---
        auto drawGlide = [&](const ChessMotionGfx::PieceGlide& gl) {
            if (!gl.active) return;
            float raw = static_cast<float>(nowTick - gl.startTick) /
                        static_cast<float>(std::max<DWORD>(1, gl.durationMs));
            float t = ChessMotionGfx::easeOutQuint(raw);
            float lift = std::sin(std::clamp(raw, 0.0f, 1.0f) * 3.14159265f);
            float fvc = static_cast<float>(g_flipped ? (7 - gl.fromCol) : gl.fromCol);
            float fvr = static_cast<float>(g_flipped ? (7 - gl.fromRow) : gl.fromRow);
            float tvc = static_cast<float>(g_flipped ? (7 - gl.toCol)   : gl.toCol);
            float tvr = static_cast<float>(g_flipped ? (7 - gl.toRow)   : gl.toRow);
            Gdiplus::RectF pr(boardX + (fvc + (tvc - fvc) * t) * sq + sq * 0.04f,
                              boardY + (fvr + (tvr - fvr) * t) * sq + sq * 0.04f,
                              sq * 0.92f, sq * 0.92f);
            if (g_useNeoPieces) ChessMotionGfx::drawNeoPiece(g, pr, gl.piece, lift);
            else ChessMotionGfx::drawSymbolPiece(g, pr, gl.piece, lift);
        };
        if (g_reviewPly < 0) {
            drawGlide(g_anim.secondary);
            drawGlide(g_anim.primary);
        }

        // --- Active Dragged Piece ---
        if (g_drag.active && g_drag.piece != '.' && g_reviewPly < 0) {
            Gdiplus::RectF pr(g_drag.x - sq * 0.46f, g_drag.y - sq * 0.46f, sq * 0.92f, sq * 0.92f);
            if (g_useNeoPieces) ChessMotionGfx::drawNeoPiece(g, pr, g_drag.piece, 1.0f);
            else ChessMotionGfx::drawSymbolPiece(g, pr, g_drag.piece, 1.0f);
        }

        // --- On-board Grade Badge ---
        if (g_badge.active && g_reviewPly < 0 && !g_anim.anyActive() && !g_promoPending && !g_showSetup) {
            int bvc = g_flipped ? (7 - g_badge.col) : g_badge.col;
            int bvr = g_flipped ? (7 - g_badge.row) : g_badge.row;
            ChessMotionGfx::drawGradeBadgeOnSquare(
                g, g_badge,
                static_cast<float>(boardX + bvc * sq), static_cast<float>(boardY + bvr * sq),
                static_cast<float>(sq), nowTick);
        }

        // --- Fireworks Confetti ---
        if (g_fireworks.active) {
            ChessMotionGfx::drawFireworks(g, g_fireworks, nowTick);
        }

        // --- Floating Emoji Toast Banner ---
        if (g_toast.active && !g_showSetup) {
            ChessMotionGfx::drawToastBanner(
                g, g_toast, static_cast<float>(boardX), static_cast<float>(boardY),
                static_cast<float>(boardSize), nowTick);
        }

        // --- Promotion & Summary Overlays ---
        if (g_promoPending) drawPromoOverlay(g, boardX, boardY, boardSize, sq);
        if (g_showSummary && !g_showSetup) drawSummaryOverlay(g, boardX, boardY, boardSize);

        // --- Right-Hand Glassmorphic Dashboard Panel ---
        int sideX = boardX + boardSize + 24;
        int sideW = std::max(320, w - sideX - pad);
        ChessMotionGfx::fillRoundedRect(
            g, static_cast<float>(sideX), static_cast<float>(pad),
            static_cast<float>(sideW), static_cast<float>(h - pad * 2), 14.0f,
            Gdiplus::Color(255, 19, 25, 37), Gdiplus::Color(255, 42, 54, 76), 1.2f);

        // Eval Sparkline Graph card
        int graphY = pad + 216;
        int graphH = 62;
        ChessMotionGfx::drawEvalGraph(
            g, static_cast<float>(sideX + 14), static_cast<float>(graphY),
            static_cast<float>(sideW - 28), static_cast<float>(graphH),
            g_evalHistory, g_reviewPly);

        // Coach Card rounded background
        ChessMotionGfx::fillRoundedRect(
            g, static_cast<float>(sideX + 14), static_cast<float>(pad + 108),
            static_cast<float>(sideW - 28), 98.0f, 10.0f,
            Gdiplus::Color(255, 28, 36, 52), Gdiplus::Color(255, 50, 64, 90), 1.0f);

        // Move History Card rounded background
        int gap = 6, bh = 30, rows = 4;
        int btnAreaTop = h - pad - 12 - (bh * rows + gap * (rows - 1));
        int histTop = graphY + graphH + 10;
        int histH = std::max(60, btnAreaTop - 10 - histTop);
        ChessMotionGfx::fillRoundedRect(
            g, static_cast<float>(sideX + 14), static_cast<float>(histTop),
            static_cast<float>(sideW - 28), static_cast<float>(histH), 10.0f,
            Gdiplus::Color(255, 24, 31, 46), Gdiplus::Color(255, 44, 56, 78), 1.0f);
    }

    // --- Sidebar Crisp Text Overlay ---
    int sideX = boardX + boardSize + 24;
    int sideW = std::max(320, w - sideX - pad);

    SelectObject(mem, g_gdi.titleFont);
    SetTextColor(mem, Theme::TextMain);
    RECT titleR = { sideX + 16, pad + 10, sideX + sideW - 16, pad + 38 };
    DrawTextW(mem, g_puzzleMode ? L"Puzzle Trainer" : L"Chess Coach Pro 3D", -1, &titleR, DT_LEFT | DT_SINGLELINE);

    std::string opening = g_puzzleMode
        ? ("Theme: " + builtInPuzzles()[g_puzzleIndex].theme)
        : g_coach.detectOpening(g_engine.historyUci());
    SelectObject(mem, g_gdi.smallFont);
    SetTextColor(mem, Theme::AccentTeal);
    RECT opR = { sideX + 16, pad + 38, sideX + sideW - 16, pad + 56 };
    std::wstring opW = (opening == "Starting / Unclassified")
        ? L"Opening: Starting Position" : toWide(opening);
    DrawTextW(mem, opW.c_str(), -1, &opR, DT_LEFT | DT_SINGLELINE);

    SelectObject(mem, g_gdi.bodyFont);
    wchar_t evTxt[32];
    if (g_isMate) std::swprintf(evTxt, 32, L"M%d", g_mateIn);
    else std::swprintf(evTxt, 32, L"%+.2f", g_evalCp / 100.0);

    double wAcc = 100.0, bAcc = 100.0;
    recomputeAccuracy(wAcc, bAcc);
    wchar_t l1[128], l2[128];
    if (g_reviewPly >= 0) {
        std::swprintf(l1, 128, L"Reviewing Move %d (Press End for Live)", g_reviewPly / 2 + 1);
    } else {
        std::swprintf(l1, 128, L"Eval: %ls   |   %ls   |   %ls",
                      evTxt, th.name, toWide(g_engineStatus).c_str());
    }
    std::swprintf(l2, 128, L"Accuracy - W: %.1f%%   |   B: %.1f%%", wAcc, bAcc);

    RECT r1 = { sideX + 16, pad + 60, sideX + sideW - 16, pad + 80 };
    RECT r2 = { sideX + 16, pad + 80, sideX + sideW - 16, pad + 100 };
    SetTextColor(mem, g_reviewPly >= 0 ? Theme::AccentAmb : Theme::TextMain);
    DrawTextW(mem, l1, -1, &r1, DT_LEFT | DT_SINGLELINE);
    SetTextColor(mem, Theme::TextMuted);
    DrawTextW(mem, l2, -1, &r2, DT_LEFT | DT_SINGLELINE);

    // Coach card text
    RECT cBox = { sideX + 14, pad + 108, sideX + sideW - 14, pad + 206 };
    if (g_showPlayerEval) {
        RECT badge = { cBox.left + 12, cBox.top + 10, cBox.left + 132, cBox.top + 34 };
        HBRUSH bBr = CreateSolidBrush(gradeColor(g_playerGrade, g_playerRating));
        FillRect(mem, &badge, bBr);
        DeleteObject(bBr);

        SelectObject(mem, g_gdi.badgeFont);
        SetTextColor(mem, RGB(255, 255, 255));
        DrawTextW(mem, toWide(g_playerRating).c_str(), -1, &badge, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        SelectObject(mem, g_gdi.bodyFont);
        SetTextColor(mem, Theme::TextMain);
        RECT nr = { cBox.left + 12, cBox.top + 40, cBox.right - 12, cBox.bottom - 8 };
        DrawTextW(mem, toWide(g_playerNote).c_str(), -1, &nr, DT_LEFT | DT_WORDBREAK);
    } else {
        SelectObject(mem, g_gdi.bodyFont);
        SetTextColor(mem, Theme::TextMuted);
        RECT nr = { cBox.left + 12, cBox.top + 12, cBox.right - 12, cBox.bottom - 8 };
        DrawTextW(mem, toWide(g_playerNote).c_str(), -1, &nr, DT_LEFT | DT_WORDBREAK);
    }

    // Move history SAN list
    int gap = 6, bh = 30, rows = 4;
    int btnAreaTop = h - pad - 12 - (bh * rows + gap * (rows - 1));
    int histTop = pad + 216 + 62 + 10;
    RECT mBox = { sideX + 14, histTop, sideX + sideW - 14, btnAreaTop - 10 };
    SelectObject(mem, g_gdi.bodyFont);
    int y = mBox.top + 8;
    for (size_t i = static_cast<size_t>(g_moveScroll) * 2;
         i < g_notes.size() && y + 20 < mBox.bottom - 6;
         i += 2, y += 21) {
        const std::string& wTok = g_notes[i].san.empty() ? g_notes[i].uci : g_notes[i].san;
        std::string line = std::to_string(i / 2 + 1) + ". " + wTok;
        if (i + 1 < g_notes.size()) {
            const std::string& bTok = g_notes[i + 1].san.empty() ? g_notes[i + 1].uci : g_notes[i + 1].san;
            line += "   " + bTok;
        }
        RECT lr = { mBox.left + 12, y, mBox.right - 108, y + 20 };
        bool isRev = (g_reviewPly >= 0 && (static_cast<size_t>(g_reviewPly) == i || static_cast<size_t>(g_reviewPly) == i + 1));
        SetTextColor(mem, isRev ? Theme::AccentAmb : Theme::TextMain);
        DrawTextW(mem, toWide(line).c_str(), -1, &lr, DT_LEFT | DT_SINGLELINE);

        if (g_notes[i].analyzed) {
            SetTextColor(mem, gradeColor(g_notes[i].grade, g_notes[i].gradeLabel));
            RECT gr = { mBox.right - 134, y, mBox.right - 70, y + 20 };
            DrawTextW(mem, toWide(g_notes[i].gradeLabel).c_str(), -1, &gr, DT_RIGHT | DT_SINGLELINE);
        }
        if (i + 1 < g_notes.size() && g_notes[i + 1].analyzed) {
            SetTextColor(mem, gradeColor(g_notes[i + 1].grade, g_notes[i + 1].gradeLabel));
            RECT gr2 = { mBox.right - 68, y, mBox.right - 8, y + 20 };
            DrawTextW(mem, toWide(g_notes[i + 1].gradeLabel).c_str(), -1, &gr2, DT_RIGHT | DT_SINGLELINE);
        }
    }

    // Draw Setup overlay last (above everything!)
    if (g_showSetup) {
        Gdiplus::Graphics gTop(mem);
        gTop.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        gTop.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
        drawSetupOverlay(gTop, w, h);
    }

    SelectObject(mem, oldFont);
    BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
}

void saveGameCmd() {
    bool ok = g_engine.saveGame("moves_save.txt");
    g_toast.show(ok ? L"\U0001F4BE Saved to moves_save.txt" : L"\u274C Save failed", Theme::AccentTeal, 1800);
}

void exportPgnCmd() {
    std::string blackName = g_botEnabled ? ("AI Lv " + std::to_string(g_botLevel)) : "Black";
    bool ok = g_engine.exportPgn("game_export.pgn", "White", blackName);
    g_toast.show(ok ? L"\U0001F4C4 Exported SAN PGN!" : L"\u274C PGN export failed", Theme::AccentTeal, 1800);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            g_hwnd = hwnd;
            g_gdi.init(Theme::BgWin, Theme::BgPanel, Theme::BgCard);

            const wchar_t* labels[kButtonCount] = {
                L"Undo", L"New / Mode", L"Predict (H)",
                L"Puzzles", L"Resign", L"Offer Draw",
                L"Theme (T)", L"3D Pieces", L"Sound: ON",
                L"Flip (F)", L"Save", L"Export PGN"
            };
            const int ids[kButtonCount] = {
                ID_BTN_UNDO, ID_BTN_SETUP, ID_BTN_PREDICT,
                ID_BTN_PUZZLES, ID_BTN_RESIGN, ID_BTN_DRAW,
                ID_BTN_THEME, ID_BTN_STYLE, ID_BTN_MUTE,
                ID_BTN_FLIP, ID_BTN_SAVE, ID_BTN_EXPORT
            };
            for (int i = 0; i < kButtonCount; ++i) {
                g_buttons[i] = CreateWindowW(
                    L"BUTTON", labels[i], WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
                    0, 0, 100, 32, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ids[i])),
                    GetModuleHandleW(nullptr), nullptr);
            }

            g_workerStop.store(false);
            g_workerThread = std::thread(workerLoop);

            RECT rc; GetClientRect(hwnd, &rc);
            layoutControls(rc.right - rc.left, rc.bottom - rc.top);
            return 0;
        }
        case WM_SIZE:
            layoutControls(LOWORD(lParam), HIWORD(lParam));
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        case WM_DRAWITEM: {
            auto* dis = reinterpret_cast<DRAWITEMSTRUCT*>(lParam);
            if (!dis || dis->CtlType != ODT_BUTTON) break;
            int idx = -1;
            for (int i = 0; i < kButtonCount; ++i) if (g_buttons[i] == dis->hwndItem) idx = i;

            int bw = std::max<int>(1, dis->rcItem.right - dis->rcItem.left);
            int bh = std::max<int>(1, dis->rcItem.bottom - dis->rcItem.top);
            HDC bdc = CreateCompatibleDC(dis->hDC);
            HBITMAP bbmp = CreateCompatibleBitmap(dis->hDC, bw, bh);
            HGDIOBJ oldB = SelectObject(bdc, bbmp);

            RECT localR = { 0, 0, bw, bh };
            FillRect(bdc, &localR, g_gdi.panelBrush);

            bool pressed = (dis->itemState & ODS_SELECTED) != 0;
            bool hover = (idx == g_hoverBtn);
            Gdiplus::Color fill = pressed ? Gdiplus::Color(255, 37, 99, 235)
                : (idx == 2 ? Gdiplus::Color(255, 14, 116, 144)
                   : (idx == 3 ? Gdiplus::Color(255, 91, 33, 182)
                      : (hover ? Gdiplus::Color(255, 48, 64, 92) : Gdiplus::Color(255, 30, 40, 58))));
            Gdiplus::Color border = hover ? Gdiplus::Color(255, 96, 165, 250) : Gdiplus::Color(255, 56, 70, 96);

            {
                Gdiplus::Graphics gb(bdc);
                gb.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
                ChessMotionGfx::fillRoundedRect(
                    gb, 1.0f, 1.0f,
                    static_cast<float>(bw - 2), static_cast<float>(bh - 2),
                    8.0f, fill, border, 1.0f);
            }

            wchar_t txt[64] = {};
            GetWindowTextW(dis->hwndItem, txt, 64);
            SetBkMode(bdc, TRANSPARENT);
            SetTextColor(bdc, Theme::TextMain);
            HGDIOBJ of = SelectObject(bdc, g_gdi.bodyFont);
            DrawTextW(bdc, txt, -1, &localR, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            SelectObject(bdc, of);

            BitBlt(dis->hDC, dis->rcItem.left, dis->rcItem.top, bw, bh, bdc, 0, 0, SRCCOPY);
            SelectObject(bdc, oldB);
            DeleteObject(bbmp);
            DeleteDC(bdc);
            return TRUE;
        }
        case WM_MOUSEMOVE: {
            int x = static_cast<short>(LOWORD(lParam));
            int y = static_cast<short>(HIWORD(lParam));
            if (g_drag.active) {
                g_drag.x = x; g_drag.y = y;
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            if (g_showSetup) return 0;
            int nh = -1;
            for (int i = 0; i < kButtonCount; ++i) {
                RECT br;
                if (GetWindowRect(g_buttons[i], &br)) {
                    MapWindowPoints(nullptr, hwnd, reinterpret_cast<POINT*>(&br), 2);
                    if (ptInRect(x, y, br)) { nh = i; break; }
                }
            }
            if (nh != g_hoverBtn) {
                g_hoverBtn = nh;
                for (int i = 0; i < kButtonCount; ++i) InvalidateRect(g_buttons[i], nullptr, FALSE);
            }
            return 0;
        }
        case WM_RBUTTONDOWN: {
            if (g_showSetup) return 0;
            int x = static_cast<short>(LOWORD(lParam));
            int y = static_cast<short>(HIWORD(lParam));
            RECT rc; GetClientRect(hwnd, &rc);
            int pad, barW, boardX, boardY, sq, boardSize;
            computeBoardMetrics(rc.right - rc.left, rc.bottom - rc.top, pad, barW, boardX, boardY, sq, boardSize);
            if (x >= boardX && x < boardX + boardSize && y >= boardY && y < boardY + boardSize) {
                int vc = (x - boardX) / sq;
                int vr = (y - boardY) / sq;
                g_rDragActive = true;
                g_rDragRow = g_flipped ? (7 - vr) : vr;
                g_rDragCol = g_flipped ? (7 - vc) : vc;
            }
            return 0;
        }
        case WM_RBUTTONUP: {
            if (!g_rDragActive) return 0;
            g_rDragActive = false;
            int x = static_cast<short>(LOWORD(lParam));
            int y = static_cast<short>(HIWORD(lParam));
            RECT rc; GetClientRect(hwnd, &rc);
            int pad, barW, boardX, boardY, sq, boardSize;
            computeBoardMetrics(rc.right - rc.left, rc.bottom - rc.top, pad, barW, boardX, boardY, sq, boardSize);
            if (x >= boardX && x < boardX + boardSize && y >= boardY && y < boardY + boardSize) {
                int vc = (x - boardX) / sq;
                int vr = (y - boardY) / sq;
                int br = g_flipped ? (7 - vr) : vr;
                int bc = g_flipped ? (7 - vc) : vc;
                if (br == g_rDragRow && bc == g_rDragCol) {
                    g_userHighlights[br][bc] = !g_userHighlights[br][bc];
                } else {
                    auto it = std::find_if(g_userArrows.begin(), g_userArrows.end(), [&](const auto& a) {
                        return a.r1 == g_rDragRow && a.c1 == g_rDragCol && a.r2 == br && a.c2 == bc;
                    });
                    if (it != g_userArrows.end()) g_userArrows.erase(it);
                    else g_userArrows.push_back({g_rDragRow, g_rDragCol, br, bc});
                }
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_LBUTTONDOWN: {
            int x = static_cast<short>(LOWORD(lParam));
            int y = static_cast<short>(HIWORD(lParam));
            RECT rc; GetClientRect(hwnd, &rc);
            int w = rc.right - rc.left, h = rc.bottom - rc.top;

            // Handle Setup Overlay clicks
            if (g_showSetup) {
                SetupLayout lo = computeSetupLayout(w, h);
                for (int i = 0; i < 3; ++i) {
                    if (ptInRect(x, y, lo.expRects[i]))  g_expertise = static_cast<ExpertiseLevel>(i);
                    if (ptInRect(x, y, lo.sideRects[i])) g_playSide = static_cast<PlaySide>(i);
                    if (ptInRect(x, y, lo.timeRects[i])) g_timeControl = static_cast<TimeControl>(i);
                }
                if (ptInRect(x, y, lo.startRect))  { startMatchFromConfig(hwnd); InvalidateRect(hwnd, nullptr, FALSE); return 0; }
                if (ptInRect(x, y, lo.puzzleRect)) { startPuzzle(hwnd, g_puzzleIndex); InvalidateRect(hwnd, nullptr, FALSE); return 0; }
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }

            int pad, barW, boardX, boardY, sq, boardSize;
            computeBoardMetrics(w, h, pad, barW, boardX, boardY, sq, boardSize);

            // Handle End-of-Game Summary clicks
            if (g_showSummary) {
                SummaryLayout slo = computeSummaryLayout(boardX, boardY, boardSize);
                if (ptInRect(x, y, slo.rematchRect)) { startMatchFromConfig(hwnd); InvalidateRect(hwnd, nullptr, FALSE); return 0; }
                if (ptInRect(x, y, slo.reviewRect))  { g_showSummary = false; setReviewPly(0); InvalidateRect(hwnd, nullptr, FALSE); return 0; }
                g_showSummary = false;
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }

            clearAnnotations();
            if (g_reviewPly >= 0) {
                setReviewPly(-1);
                InvalidateRect(hwnd, nullptr, FALSE);
            }

            if (g_promoPending) {
                int boxW = sq * 4 + 28, boxH = sq + 42;
                int bx = boardX + (boardSize - boxW) / 2;
                int by = boardY + (boardSize - boxH) / 2;
                if (x >= bx + 14 && x < bx + 14 + sq * 4 && y >= by + 26 && y < by + 26 + sq) {
                    int idx = (x - (bx + 14)) / sq;
                    const PieceType types[4] = { PieceType::Queen, PieceType::Rook, PieceType::Bishop, PieceType::Knight };
                    std::string uci = ChessEngine::toUci(g_promoFromR, g_promoFromC, g_promoToR, g_promoToC, types[idx]);
                    g_promoPending = false;
                    executeMove(hwnd, uci, false, false);
                } else {
                    g_promoPending = false;
                }
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }

            if (g_gameOver) return 0;

            if (x >= boardX && x < boardX + boardSize && y >= boardY && y < boardY + boardSize) {
                int vc = (x - boardX) / sq;
                int vr = (y - boardY) / sq;
                int br = g_flipped ? (7 - vr) : vr;
                int bc = g_flipped ? (7 - vc) : vc;
                Piece p = g_engine.pieceAt(br, bc);

                // Premove queueing while bot is thinking!
                if (g_botEnabled && g_engine.turn() == g_botColor) {
                    Color humanColor = (g_botColor == Color::White) ? Color::Black : Color::White;
                    if (!p.empty() && p.color == humanColor) {
                        g_selRow = br; g_selCol = bc; g_hasSelection = true;
                        g_drag = { true, br, bc, x, y, ChessEngine::pieceChar(p) };
                        SetCapture(hwnd);
                    } else if (g_hasSelection) {
                        g_premoveUci = ChessEngine::toUci(g_selRow, g_selCol, br, bc);
                        g_hasSelection = false;
                        g_toast.show(L"\u26A1 Premove queued: " + toWide(g_premoveUci), Theme::AccentRed, 1200);
                        ensureAnimTimer(hwnd);
                    } else {
                        g_premoveUci.clear();
                    }
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }

                if (g_hasSelection && g_legalTargets[br][bc]) {
                    tryPlayerMove(hwnd, g_selRow, g_selCol, br, bc);
                } else if (!p.empty() && p.color == g_engine.turn()) {
                    g_selRow = br; g_selCol = bc; g_hasSelection = true;
                    rebuildSelectionTargets();
                    g_drag = { true, br, bc, x, y, ChessEngine::pieceChar(p) };
                    SetCapture(hwnd);
                } else {
                    g_hasSelection = false;
                    rebuildSelectionTargets();
                }
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_LBUTTONUP: {
            if (!g_drag.active) return 0;
            ReleaseCapture();
            int fr = g_drag.fromRow, fc = g_drag.fromCol;
            int x = static_cast<short>(LOWORD(lParam));
            int y = static_cast<short>(HIWORD(lParam));
            g_drag.active = false;
            g_drag.piece = '.';

            RECT rc; GetClientRect(hwnd, &rc);
            int pad, barW, boardX, boardY, sq, boardSize;
            computeBoardMetrics(rc.right - rc.left, rc.bottom - rc.top, pad, barW, boardX, boardY, sq, boardSize);
            if (x >= boardX && x < boardX + boardSize && y >= boardY && y < boardY + boardSize) {
                int vc = (x - boardX) / sq;
                int vr = (y - boardY) / sq;
                int br = g_flipped ? (7 - vr) : vr;
                int bc = g_flipped ? (7 - vc) : vc;
                if (!(br == fr && bc == fc)) {
                    if (g_botEnabled && g_engine.turn() == g_botColor) {
                        g_premoveUci = ChessEngine::toUci(fr, fc, br, bc);
                        g_hasSelection = false;
                        g_toast.show(L"\u26A1 Premove queued: " + toWide(g_premoveUci), Theme::AccentRed, 1200);
                        ensureAnimTimer(hwnd);
                    } else if (g_legalTargets[br][bc]) {
                        tryPlayerMove(hwnd, fr, fc, br, bc);
                    }
                }
            }
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        case WM_KEYDOWN: {
            if (g_showSetup) {
                if (wParam == VK_RETURN) { startMatchFromConfig(hwnd); InvalidateRect(hwnd, nullptr, FALSE); }
                return 0;
            }
            bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
            if (g_promoPending) {
                PieceType pt = PieceType::None;
                if (wParam == 'Q') pt = PieceType::Queen;
                else if (wParam == 'R') pt = PieceType::Rook;
                else if (wParam == 'B') pt = PieceType::Bishop;
                else if (wParam == 'N') pt = PieceType::Knight;
                else if (wParam == VK_ESCAPE) { g_promoPending = false; InvalidateRect(hwnd, nullptr, FALSE); return 0; }
                if (pt != PieceType::None) {
                    g_promoPending = false;
                    executeMove(hwnd, ChessEngine::toUci(g_promoFromR, g_promoFromC, g_promoToR, g_promoToC, pt), false, false);
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
                return 0;
            }
            if (ctrl && wParam == 'Z') { undoLastTurn(hwnd); }
            else if (ctrl && wParam == 'S') { saveGameCmd(); }
            else if (ctrl && wParam == 'E') { exportPgnCmd(); }
            else if (wParam == 'F') { g_flipped = !g_flipped; }
            else if (wParam == 'H') { requestPrediction(hwnd); }
            else if (wParam == VK_SPACE && g_puzzleMode && g_puzzleSolved) { startPuzzle(hwnd, g_puzzleIndex + 1); }
            else if (wParam == 'T') {
                g_themeIndex = (g_themeIndex + 1) % static_cast<int>(ChessMotionGfx::kThemes.size());
            } else if (wParam == 'M') {
                g_sound.muted = !g_sound.muted;
                SetWindowTextW(g_buttons[8], g_sound.muted ? L"Sound: OFF" : L"Sound: ON");
            } else if (wParam == VK_LEFT && !g_notes.empty()) {
                int target = (g_reviewPly < 0) ? static_cast<int>(g_notes.size()) - 2 : std::max(0, g_reviewPly - 1);
                setReviewPly(target);
            } else if (wParam == VK_RIGHT && g_reviewPly >= 0) {
                setReviewPly(g_reviewPly + 1);
            } else if (wParam == VK_HOME && !g_notes.empty()) {
                setReviewPly(0);
            } else if (wParam == VK_END) {
                setReviewPly(-1);
            }
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        case WM_TIMER:
            if (wParam == ID_TIMER_CLOCK) {
                DWORD now = GetTickCount();
                int64_t dt = static_cast<int64_t>(now - g_lastClockTick);
                g_lastClockTick = now;

                // Execute humanized bot move once natural thinking time elapses
                if (g_botThinking && !g_pendingBotMove.empty() && now >= g_botExecuteAtTick) {
                    std::string mv = g_pendingBotMove;
                    g_pendingBotMove.clear();
                    g_botThinking = false;
                    executeMove(hwnd, mv, true, false);
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }

                if (g_clockRunning && !g_gameOver && !g_showSetup && !g_puzzleMode && !g_notes.empty()) {
                    if (g_engine.turn() == Color::White) {
                        g_whiteClockMs = std::max<int64_t>(0, g_whiteClockMs - dt);
                        if (g_whiteClockMs < 30000 && !g_lowTimeWarnedW) {
                            g_lowTimeWarnedW = true;
                            g_sound.play(ChessMotionGfx::SoundFx::Cue::LowTime);
                            g_toast.show(L"\u23F0 Low Time! Under 30 seconds!", Theme::AccentRed, 2000);
                        }
                        if (g_whiteClockMs == 0) {
                            triggerGameOver(hwnd, "Time Out - Black wins!", g_playSide == PlaySide::Black);
                        }
                    } else {
                        g_blackClockMs = std::max<int64_t>(0, g_blackClockMs - dt);
                        if (g_blackClockMs < 30000 && !g_lowTimeWarnedB) {
                            g_lowTimeWarnedB = true;
                            g_sound.play(ChessMotionGfx::SoundFx::Cue::LowTime);
                        }
                        if (g_blackClockMs == 0) {
                            triggerGameOver(hwnd, "Time Out - White wins!", g_playSide != PlaySide::Black);
                        }
                    }
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
            } else if (wParam == ID_TIMER_ANIM) {
                DWORD now = GetTickCount();
                if (g_anim.primary.active && now - g_anim.primary.startTick >= g_anim.primary.durationMs)
                    g_anim.primary.active = false;
                if (g_anim.secondary.active && now - g_anim.secondary.startTick >= g_anim.secondary.durationMs)
                    g_anim.secondary.active = false;
                if (g_burst.active && now - g_burst.startTick >= g_burst.durationMs)
                    g_burst.active = false;
                if (g_fireworks.active && now - g_fireworks.startTick >= g_fireworks.durationMs)
                    g_fireworks.active = false;
                if (g_toast.active && now - g_toast.startTick >= g_toast.durationMs)
                    g_toast.active = false;

                double diff = g_evalTargetFrac - g_evalDisplayFrac;
                if (std::abs(diff) > 0.002) g_evalDisplayFrac += diff * 0.22;
                else g_evalDisplayFrac = g_evalTargetFrac;

                bool badgeAnim = g_badge.active && (now - g_badge.startTick < g_badge.durationMs);
                bool needPulse = g_engine.isKingInCheck(g_engine.turn()) || !g_activeThreats.empty() || g_botThinking;
                if (!g_anim.anyActive() && !g_burst.active && !g_fireworks.active && !g_toast.active &&
                    !badgeAnim && std::abs(g_evalTargetFrac - g_evalDisplayFrac) <= 0.002 && !needPulse) {
                    KillTimer(hwnd, ID_TIMER_ANIM);
                }
                InvalidateRect(hwnd, nullptr, FALSE);
            } else if (wParam == ID_TIMER_BOT) {
                KillTimer(hwnd, ID_TIMER_BOT);
                requestBotMove(hwnd);
            }
            return 0;
        case WM_APP_ENGINE_DONE: {
            if (wParam == 1) {
                g_engineStatus = g_engineConnected.load() ? "Stockfish UCI" : "Built-in Tactical AI";
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            while (true) {
                EngineJobResult res;
                {
                    std::lock_guard<std::mutex> lk(g_resultMutex);
                    if (g_resultQueue.empty()) break;
                    res = std::move(g_resultQueue.front());
                    g_resultQueue.pop();
                }
                if (res.gen != g_gameGen.load()) continue;

                if (res.kind == JobKind::Predict) {
                    if (res.engineOk && !res.bestMove.empty()) {
                        g_hintArrowUci = res.bestMove;
                        g_predictReplyArrowUci = res.predictedReply;
                        std::string mySan = g_engine.uciToSan(res.bestMove);
                        std::string predMsg = "Best Move: " + mySan + " (" + res.bestMove + ")";
                        if (!res.predictedReply.empty()) {
                            ChessEngine tmp = g_engine;
                            if (tmp.makeMove(res.bestMove)) {
                                predMsg += "\nPredicted Reply: " + tmp.uciToSan(res.predictedReply) +
                                           " (" + res.predictedReply + ") [dashed red]";
                            }
                        }
                        g_showPlayerEval = true;
                        g_playerRating = "Predict";
                        g_playerGrade = MoveGrade::Great;
                        g_playerNote = predMsg;
                        g_toast.show(L"\U0001F52E Try " + toWide(mySan) + L"! Watch the dashed red reply.",
                                     Theme::AccentBlue, 2800);
                        g_sound.play(ChessMotionGfx::SoundFx::Cue::Notify);
                        ensureAnimTimer(hwnd);
                    }
                    continue;
                }

                if (res.kind == JobKind::BotMove) {
                    if (g_gameOver || g_engine.turn() != g_botColor) { g_botThinking = false; continue; }
                    if (res.engineOk && !res.botReplyMove.empty()) {
                        // Humanized natural thinking delay (700ms - 1,700ms)
                        static thread_local std::mt19937 rng{std::random_device{}()};
                        int minMs = (g_notes.size() < 6) ? 620 : 850;
                        int maxMs = (g_notes.size() < 6) ? 1050 : 1700;
                        std::uniform_int_distribution<int> dist(minMs, maxMs);
                        g_pendingBotMove = res.botReplyMove;
                        g_botExecuteAtTick = GetTickCount() + static_cast<DWORD>(dist(rng));
                        ensureAnimTimer(hwnd);
                    } else {
                        g_botThinking = false;
                    }
                } else {
                    if (res.moveIndex >= g_notes.size()) continue;
                    int evalBeforeMover = res.moverWhite ? res.beforeCp : -res.beforeCp;
                    int evalAfterMover  = res.moverWhite ? res.afterCp  : -res.afterCp;
                    int mateBeforeMover = res.moverWhite ? res.beforeMateIn : -res.beforeMateIn;
                    int mateAfterMover  = res.moverWhite ? res.afterMateIn  : -res.afterMateIn;
                    int secondBestMover = res.moverWhite ? res.secondBestCp : -res.secondBestCp;
                    int secondMateMover = res.moverWhite ? res.secondBestMateIn : -res.secondBestMateIn;
                    auto subHist = g_engine.historyUci();
                    if (res.moveIndex + 1 < subHist.size()) subHist.resize(res.moveIndex + 1);

                    EvaluationResult ev = g_coach.evaluateMove(
                        subHist, res.playedUci, res.bestMove,
                        evalBeforeMover, evalAfterMover, res.isSacrifice, res.legalCount,
                        res.beforeIsMate, mateBeforeMover, res.afterIsMate, mateAfterMover,
                        res.hasSecondBest, secondBestMover, res.secondBestIsMate, secondMateMover);

                    MoveAnnotation& note = g_notes[res.moveIndex];
                    note.analyzed = true;
                    note.grade = ev.grade;
                    note.gradeLabel = CoachAnalyzer::gradeToString(ev.grade);
                    note.winLossPct = ev.winLossPct;
                    note.accuracy = ev.moveAccuracy;
                    note.evalAfterCp = res.afterCp;
                    note.isMate = res.afterIsMate;
                    note.mateIn = res.afterMateIn;
                    note.bestMove = res.bestMove;

                    if (res.moveIndex + 1 < g_evalHistory.size()) {
                        g_evalHistory[res.moveIndex + 1] = res.afterCp;
                    }

                    if (!res.isBotMove) {
                        char buf[160];
                        std::snprintf(buf, sizeof(buf), "%s\n-%.1f%% win  |  Acc %.1f%%%s%s",
                                      ev.message.c_str(), ev.winLossPct, ev.moveAccuracy,
                                      (!res.bestMove.empty() && res.bestMove != res.playedUci) ? "  |  Best: " : "",
                                      (!res.bestMove.empty() && res.bestMove != res.playedUci) ? res.bestMove.c_str() : "");
                        note.note = buf;

                        // On-board grade badge + expressive emoji notification!
                        int tr = 0, tc = 0;
                        if (res.playedUci.size() >= 4 &&
                            ChessEngine::parseSquare(res.playedUci.substr(2, 2), tr, tc)) {
                            g_badge.active = true;
                            g_badge.row = tr; g_badge.col = tc;
                            g_badge.symbol = toWide(CoachAnalyzer::gradeShortSymbol(ev.grade));
                            g_badge.bgColor = gradeColor(ev.grade, note.gradeLabel);
                            g_badge.startTick = GetTickCount();
                        }
                        if (ev.grade == MoveGrade::Brilliant) {
                            g_toast.show(L"\U0001F525 Brilliant Move! Incredible vision!", Theme::AccentTeal, 2600);
                        } else if (ev.grade == MoveGrade::Great) {
                            g_toast.show(L"\U0001F3AF Great Move! Huge momentum shift!", Theme::AccentBlue, 2200);
                        } else if (ev.grade == MoveGrade::Blunder) {
                            g_sound.play(ChessMotionGfx::SoundFx::Cue::Blunder);
                            g_toast.show(L"\U0001F631 Blunder! Check the green best-move arrow.", Theme::AccentRed, 2600);
                        }
                        ensureAnimTimer(hwnd);
                    }

                    if (res.moveIndex + 1 == g_notes.size()) {
                        g_evalCp = note.evalAfterCp;
                        g_isMate = note.isMate;
                        g_mateIn = note.mateIn;
                        updateEvalTarget();
                        ensureAnimTimer(hwnd);
                        if (!res.isBotMove) {
                            g_showPlayerEval = true;
                            g_playerGrade = note.grade;
                            g_playerRating = note.gradeLabel;
                            g_playerNote = note.note;
                            g_bestArrowUci = (!res.bestMove.empty() && res.bestMove != res.playedUci) ? res.bestMove : "";
                        }
                    }
                }
            }
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        case WM_MOUSEWHEEL:
            g_moveScroll = (GET_WHEEL_DELTA_WPARAM(wParam) > 0)
                ? std::max(0, g_moveScroll - 2)
                : g_moveScroll + 2;
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case ID_BTN_UNDO:    undoLastTurn(hwnd); break;
                case ID_BTN_SETUP:
                    g_showSetup = true;
                    g_showSummary = false;
                    {
                        RECT rc; GetClientRect(hwnd, &rc);
                        layoutControls(rc.right - rc.left, rc.bottom - rc.top);
                    }
                    break;
                case ID_BTN_PREDICT: requestPrediction(hwnd); break;
                case ID_BTN_PUZZLES: startPuzzle(hwnd, g_puzzleMode ? (g_puzzleIndex + 1) : g_puzzleIndex); break;
                case ID_BTN_RESIGN:
                    if (!g_gameOver && !g_puzzleMode) {
                        std::string winner = (g_engine.turn() == Color::White) ? "Black wins by resignation." : "White wins by resignation.";
                        triggerGameOver(hwnd, winner, false);
                    }
                    break;
                case ID_BTN_DRAW:
                    if (!g_gameOver && !g_puzzleMode) {
                        triggerGameOver(hwnd, "Game drawn by agreement.", false);
                    }
                    break;
                case ID_BTN_THEME:
                    g_themeIndex = (g_themeIndex + 1) % static_cast<int>(ChessMotionGfx::kThemes.size());
                    g_toast.show(L"\U0001F3A8 Theme: " + std::wstring(ChessMotionGfx::kThemes[static_cast<size_t>(g_themeIndex)].name),
                                 Theme::AccentBlue, 1500);
                    ensureAnimTimer(hwnd);
                    break;
                case ID_BTN_STYLE:
                    g_useNeoPieces = !g_useNeoPieces;
                    SetWindowTextW(g_buttons[7], g_useNeoPieces ? L"3D Pieces" : L"Unicode");
                    break;
                case ID_BTN_MUTE:
                    g_sound.muted = !g_sound.muted;
                    SetWindowTextW(g_buttons[8], g_sound.muted ? L"Sound: OFF" : L"Sound: ON");
                    break;
                case ID_BTN_FLIP:    g_flipped = !g_flipped; break;
                case ID_BTN_SAVE:    saveGameCmd(); ensureAnimTimer(hwnd); break;
                case ID_BTN_EXPORT:  exportPgnCmd(); ensureAnimTimer(hwnd); break;
            }
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            paintScene(hwnd, hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_ERASEBKGND:
            return 1;
        case WM_DESTROY:
            g_workerStop.store(true);
            g_gameGen.fetch_add(1);
            g_jobCv.notify_all();
            if (g_workerThread.joinable()) g_workerThread.join();
            destroyBackbuffer();
            g_gdi.destroy();
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void enableDpiAwareness() {
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (!user32) return;
    using SetDpiCtxFn = BOOL(WINAPI*)(DPI_AWARENESS_CONTEXT);
    auto fn = reinterpret_cast<SetDpiCtxFn>(GetProcAddress(user32, "SetProcessDpiAwarenessContext"));
    if (fn) fn(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    else SetProcessDPIAware();
}

// --- Offscreen GDI+ Capture Helpers (--capture-shots & --record-demo) ---
bool getPngEncoderClsid(CLSID* outClsid) {
    UINT num = 0, size = 0;
    Gdiplus::GetImageEncodersSize(&num, &size);
    if (size == 0) return false;
    std::vector<uint8_t> buf(size);
    auto* codecs = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buf.data());
    Gdiplus::GetImageEncoders(num, size, codecs);
    for (UINT i = 0; i < num; ++i) {
        if (wcscmp(codecs[i].MimeType, L"image/png") == 0) {
            *outClsid = codecs[i].Clsid;
            return true;
        }
    }
    return false;
}

void drawButtonsOntoDc(HDC dc, int w, int h) {
    if (g_showSetup) return;
    int pad, barW, boardX, boardY, sq, boardSize;
    computeBoardMetrics(w, h, pad, barW, boardX, boardY, sq, boardSize);
    int sideX = boardX + boardSize + 24;
    int sideW = std::max(320, w - sideX - pad);
    int innerPad = 14, gap = 6, bh = 30, rows = 4;
    int bw3 = (sideW - innerPad * 2 - gap * 2) / 3;
    int by = h - pad - 12 - (bh * rows + gap * (rows - 1));
    const wchar_t* labels[kButtonCount] = {
        L"Undo", L"New / Mode", L"Predict (H)",
        L"Puzzles", L"Resign", L"Offer Draw",
        L"Theme (T)", L"3D Pieces", L"Sound: ON",
        L"Flip (F)", L"Save", L"Export PGN"
    };
    Gdiplus::Graphics gb(dc);
    gb.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, Theme::TextMain);
    HGDIOBJ of = SelectObject(dc, g_gdi.bodyFont);
    for (int i = 0; i < kButtonCount; ++i) {
        int r = i / 3, c = i % 3;
        int x = sideX + innerPad + c * (bw3 + gap);
        int y = by + r * (bh + gap);
        Gdiplus::Color fill = (i == 2) ? Gdiplus::Color(255, 14, 116, 144)
            : (i == 3 ? Gdiplus::Color(255, 91, 33, 182) : Gdiplus::Color(255, 30, 40, 58));
        Gdiplus::Color border(255, 56, 70, 96);
        ChessMotionGfx::fillRoundedRect(gb, static_cast<float>(x + 1), static_cast<float>(y + 1),
                                        static_cast<float>(bw3 - 2), static_cast<float>(bh - 2),
                                        8.0f, fill, border, 1.0f);
        RECT tr = { x, y, x + bw3, y + bh };
        DrawTextW(dc, labels[i], -1, &tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    SelectObject(dc, of);
}

void renderFrameToBackbuffer(HWND hwnd, int w, int h) {
    HDC screenDc = GetDC(hwnd);
    paintScene(hwnd, screenDc);
    if (g_backDc) drawButtonsOntoDc(g_backDc, w, h);
    ReleaseDC(hwnd, screenDc);
}

bool saveBackbufferPng(HWND hwnd, int w, int h, const std::wstring& outPath) {
    renderFrameToBackbuffer(hwnd, w, h);
    if (!g_backBmp) return false;
    CLSID pngClsid{};
    if (!getPngEncoderClsid(&pngClsid)) return false;
    Gdiplus::Bitmap bmp(g_backBmp, nullptr);
    return bmp.Save(outPath.c_str(), &pngClsid, nullptr) == Gdiplus::Ok;
}

void pushDemoMove(const std::string& uci, const std::string& grade, MoveGrade mg,
                  const std::string& sym, int evalCpAfter, const std::string& msg) {
    if (!g_engine.makeMove(uci)) return;
    const Move& lm = g_engine.history().back();
    MoveAnnotation n;
    n.uci = lm.uci; n.san = lm.san; n.fenAfter = g_engine.toFen();
    n.gradeLabel = grade; n.grade = mg; n.evalAfterCp = evalCpAfter;
    n.accuracy = (mg == MoveGrade::Blunder) ? 34.0 : (mg == MoveGrade::Inaccuracy ? 78.0 : 96.5);
    n.note = msg; n.analyzed = true; n.isBotMove = false;
    g_notes.push_back(std::move(n));
    g_evalHistory.push_back(evalCpAfter);
    g_evalCp = evalCpAfter;
    updateEvalTarget();
    g_evalDisplayFrac = g_evalTargetFrac;
    g_showPlayerEval = true;
    g_playerGrade = mg;
    g_playerRating = grade;
    g_playerNote = msg;
    g_badge.active = true;
    g_badge.row = lm.toRow; g_badge.col = lm.toCol;
    g_badge.symbol = toWide(sym);
    g_badge.bgColor = gradeColor(mg, grade);
    g_badge.startTick = GetTickCount() - 500;
}

int runCaptureShots(HWND hwnd, const std::string& dir) {
    CreateDirectoryA(dir.c_str(), nullptr);
    RECT rc; GetClientRect(hwnd, &rc);
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    g_sound.muted = true;
    g_engineStatus = "Stockfish MultiPV-2";

    // Shot 1: Setup & Opening
    g_themeIndex = 0; g_showSetup = true; g_showSummary = false;
    g_expertise = ExpertiseLevel::Beginner; g_playSide = PlaySide::White; g_timeControl = TimeControl::Blitz5_3;
    saveBackbufferPng(hwnd, w, h, toWide(dir + "\\01_setup_and_opening.png"));

    // Shot 2: Legal moves + Beginner Danger Dots (!)
    startMatchFromConfig(hwnd);
    pushDemoMove("e2e4", "Book", MoveGrade::Book, "B", 28, "Book move - King's Pawn Opening.");
    pushDemoMove("e7e5", "Book", MoveGrade::Book, "B", 25, "Book move - Classical response.");
    pushDemoMove("d1h5", "Inaccuracy", MoveGrade::Inaccuracy, "?!", -35, "Early Queen sortie - watch out for Black's knights!");
    pushDemoMove("g8f6", "Best", MoveGrade::Best, "*", -45, "Develops Knight with tempo on the White Queen.");
    g_selRow = 3; g_selCol = 7; g_hasSelection = true; // Select Qh5 (shows danger dots!)
    rebuildSelectionTargets();
    g_toast.active = false;
    saveBackbufferPng(hwnd, w, h, toWide(dir + "\\02_legal_moves_danger_dots.png"));

    // Shot 3: Special rules — Castling + Pawn Promotion picker
    startMatchFromConfig(hwnd);
    g_engine.loadFen("4k2r/1P3ppp/8/8/8/8/5PPP/R3K2R w KQk - 0 18");
    g_notes.clear(); g_evalHistory = {0, 120, 260, 420};
    g_evalCp = 480; updateEvalTarget(); g_evalDisplayFrac = g_evalTargetFrac;
    g_promoPending = true; g_promoFromR = 1; g_promoFromC = 1; g_promoToR = 0; g_promoToC = 1;
    g_showPlayerEval = true; g_playerRating = "Great"; g_playerGrade = MoveGrade::Great;
    g_playerNote = "Pawn promotion ready! Choose Queen, Rook, Bishop, or Knight (full underpromotion supported).";
    g_toast.active = false;
    saveBackbufferPng(hwnd, w, h, toWide(dir + "\\03_special_rules_castling_promo.png"));

    // Shot 4: Midgame AI 2-Step Prediction Arrows + Eval Sparkline + Clocks
    g_promoPending = false;
    startMatchFromConfig(hwnd);
    g_timeControl = TimeControl::Blitz5_3; g_whiteClockMs = 282000; g_blackClockMs = 291000;
    pushDemoMove("e2e4", "Book", MoveGrade::Book, "B", 28, "Italian Game opening.");
    pushDemoMove("e7e5", "Book", MoveGrade::Book, "B", 24, "Symmetric center.");
    pushDemoMove("g1f3", "Book", MoveGrade::Book, "B", 35, "Develops Knight attacking e5.");
    pushDemoMove("b8c6", "Book", MoveGrade::Book, "B", 30, "Defends e5 cleanly.");
    pushDemoMove("f1c4", "Book", MoveGrade::Book, "B", 42, "Italian Bishop aims at f7.");
    pushDemoMove("f8c5", "Book", MoveGrade::Book, "B", 36, "Giuoco Piano setup.");
    pushDemoMove("e1g1", "Best", MoveGrade::Best, "*", 48, "Castled kingside - King is safe!");
    pushDemoMove("g8f6", "Best", MoveGrade::Best, "*", 40, "Black develops toward castling.");
    g_hintArrowUci = "d2d3";
    g_predictReplyArrowUci = "d7d6";
    g_playerRating = "Predict"; g_playerGrade = MoveGrade::Great;
    g_playerNote = "Best Move (MultiPV-2): d3 (d2d3)\nPredicted Reply: d6 (d7d6) [dashed red]";
    g_toast.show(L"\U0001F52E 2-Step Prediction Active: d3 -> ...d6", Theme::AccentBlue, 5000);
    saveBackbufferPng(hwnd, w, h, toWide(dir + "\\04_ai_prediction_and_eval.png"));

    // Shot 5: Checkmate + Fireworks + End-of-Game Summary Modal
    startMatchFromConfig(hwnd);
    pushDemoMove("e2e4", "Book", MoveGrade::Book, "B", 30, "Book move.");
    pushDemoMove("e7e5", "Book", MoveGrade::Book, "B", 25, "Book move.");
    pushDemoMove("f1c4", "Book", MoveGrade::Book, "B", 35, "Bishop aims at f7.");
    pushDemoMove("b8c6", "Book", MoveGrade::Book, "B", 30, "Develops Knight.");
    pushDemoMove("d1h5", "Good", MoveGrade::Good, "ok", 40, "Targets f7.");
    pushDemoMove("g8f6", "Blunder", MoveGrade::Blunder, "??", 950, "Blunder! Allows forced checkmate in 1!");
    pushDemoMove("h5f7", "Great", MoveGrade::Great, "!", 10000, "Great move! Forced checkmate (Qxf7#).");
    g_gameOver = true; g_showSummary = true; g_gameResultText = "Checkmate - White wins!";
    g_toast.active = false;
    {
        int pad, barW, bx, by, sq, bs;
        computeBoardMetrics(w, h, pad, barW, bx, by, sq, bs);
        g_fireworks.trigger(bx + bs * 0.5f, by + bs * 0.45f);
        g_fireworks.startTick = GetTickCount() - 320;
    }
    saveBackbufferPng(hwnd, w, h, toWide(dir + "\\05_checkmate_summary.png"));

    // Shot 6: Tactical Puzzle Trainer + Emerald Club Theme
    g_showSummary = false; g_fireworks.active = false;
    g_themeIndex = 1; // Emerald Club
    startPuzzle(hwnd, 4); // Arabian Corner Mate
    g_puzzleStreak = 3;
    g_hintArrowUci = "g1g8";
    g_toast.show(L"\U0001F9E9 Puzzle 5: Arabian Corner Mate (Streak: 3 \U0001F525)", Theme::AccentPurp, 5000);
    saveBackbufferPng(hwnd, w, h, toWide(dir + "\\06_puzzle_trainer_emerald.png"));

    return 0;
}

int runRecordDemo(HWND hwnd, const std::string& outMp4, const std::string& wavPath, double totalSec) {
    RECT rc; GetClientRect(hwnd, &rc);
    int w = (rc.right - rc.left) & ~1; // Ensure even dimensions for yuv420p
    int h = (rc.bottom - rc.top) & ~1;
    g_sound.muted = true;
    g_engineStatus = "Stockfish MultiPV-2";

    std::string cmd = "ffmpeg -y -f rawvideo -pix_fmt bgra -s " + std::to_string(w) + "x" + std::to_string(h) +
                      " -r 30 -i - -i \"" + wavPath + "\" " +
                      "-c:v libx264 -preset medium -crf 18 -pix_fmt yuv420p " +
                      "-c:a aac -b:a 192k -movflags +faststart -shortest \"" + outMp4 + "\"";
    FILE* pipe = _popen(cmd.c_str(), "wb");
    if (!pipe) return 1;

    constexpr int fps = 30;
    int totalFrames = std::max(30, static_cast<int>(std::round(totalSec * fps)));
    std::vector<uint8_t> pixels(static_cast<size_t>(w) * static_cast<size_t>(h) * 4);

    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = w;
    bmi.bmiHeader.biHeight = -h; // Top-down
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    int lastEvent = -1;
    auto triggerSceneEvent = [&](int ev) {
        if (ev == lastEvent) return;
        lastEvent = ev;
        if (ev == 0) {
            g_themeIndex = 0; g_showSetup = true; g_showSummary = false;
            g_expertise = ExpertiseLevel::Beginner; g_playSide = PlaySide::White; g_timeControl = TimeControl::Blitz5_3;
        } else if (ev == 1) {
            startMatchFromConfig(hwnd);
            g_timeControl = TimeControl::Blitz5_3; g_whiteClockMs = 298000; g_blackClockMs = 300000;
            g_toast.show(L"\u265E Beginner Guided Mode + Live Clocks!", Theme::AccentTeal, 3500);
        } else if (ev == 2) {
            g_selRow = 6; g_selCol = 4; g_hasSelection = true; rebuildSelectionTargets();
        } else if (ev == 3) {
            g_hasSelection = false; rebuildSelectionTargets();
            pushDemoMove("e2e4", "Book", MoveGrade::Book, "B", 30, "Book move - King's Pawn Opening.");
            g_anim.primary = { true, 'P', 6, 4, 4, 4, GetTickCount(), 360 };
        } else if (ev == 4) {
            pushDemoMove("e7e5", "Book", MoveGrade::Book, "B", 26, "Book move - Classical response.");
            g_anim.primary = { true, 'p', 1, 4, 3, 4, GetTickCount(), 360 };
        } else if (ev == 5) {
            pushDemoMove("g1f3", "Book", MoveGrade::Book, "B", 36, "Develops Knight attacking e5.");
            g_anim.primary = { true, 'N', 7, 6, 5, 5, GetTickCount(), 360 };
        } else if (ev == 6) {
            pushDemoMove("b8c6", "Book", MoveGrade::Book, "B", 32, "Black defends e5.");
            pushDemoMove("f1c4", "Book", MoveGrade::Book, "B", 44, "Italian Game - Bishop aims at f7.");
            pushDemoMove("f8c5", "Book", MoveGrade::Book, "B", 38, "Giuoco Piano.");
            g_anim.primary = { true, 'b', 0, 5, 3, 2, GetTickCount(), 360 };
        } else if (ev == 7) {
            // Dual-piece castling animation!
            pushDemoMove("e1g1", "Best", MoveGrade::Best, "*", 52, "Castled kingside - King & Rook glide together!");
            DWORD now = GetTickCount();
            g_anim.primary   = { true, 'K', 7, 4, 7, 6, now, 450 };
            g_anim.secondary = { true, 'R', 7, 7, 7, 5, now, 450 };
            g_toast.show(L"\U0001F3F0 Castled! Dual-Piece Motion Graphics", Theme::AccentTeal, 3500);
        } else if (ev == 8) {
            pushDemoMove("g8f6", "Best", MoveGrade::Best, "*", 46, "Black develops Knight.");
            g_hintArrowUci = "d2d3";
            g_predictReplyArrowUci = "d7d6";
            g_playerRating = "Predict"; g_playerGrade = MoveGrade::Great;
            g_playerNote = "Best Move (MultiPV-2): d3\nPredicted Reply: d6 [dashed red arrow]";
            g_toast.show(L"\U0001F52E 2-Step AI Prediction: d3 -> ...d6", Theme::AccentBlue, 4500);
        } else if (ev == 9) {
            // Switch to Emerald theme & Puzzle Trainer
            g_hintArrowUci.clear(); g_predictReplyArrowUci.clear();
            g_themeIndex = 1;
            startPuzzle(hwnd, 4); // Arabian Corner Mate
            g_puzzleStreak = 2;
            g_hintArrowUci = "g1g8";
            g_toast.show(L"\U0001F9E9 Tactical Puzzle Trainer (10 Verified Puzzles)", Theme::AccentPurp, 4000);
        } else if (ev == 10) {
            // Solve puzzle with fireworks!
            g_hintArrowUci.clear();
            pushDemoMove("g1g8", "Great", MoveGrade::Great, "!", 10000, "Arabian Checkmate (Rg8#)! Streak: 3!");
            g_puzzleStreak = 3;
            g_anim.primary = { true, 'R', 7, 6, 0, 6, GetTickCount(), 380 };
            int pad, barW, bx, by, sq, bs;
            computeBoardMetrics(w, h, pad, barW, bx, by, sq, bs);
            g_fireworks.trigger(bx + bs * 0.5f, by + bs * 0.45f);
            g_toast.show(L"\U0001F389 Checkmate! Arabian Mate Solved!", Theme::AccentGrn, 4000);
        } else if (ev == 11) {
            // Classic Scholar's Mate Summary + Benchmarks highlight
            g_themeIndex = 0; g_fireworks.active = false;
            startMatchFromConfig(hwnd);
            pushDemoMove("e2e4", "Book", MoveGrade::Book, "B", 30, "Book.");
            pushDemoMove("e7e5", "Book", MoveGrade::Book, "B", 25, "Book.");
            pushDemoMove("f1c4", "Book", MoveGrade::Book, "B", 35, "Italian Bishop.");
            pushDemoMove("b8c6", "Book", MoveGrade::Book, "B", 30, "Develops Knight.");
            pushDemoMove("d1h5", "Good", MoveGrade::Good, "ok", 40, "Targets f7.");
            pushDemoMove("g8f6", "Blunder", MoveGrade::Blunder, "??", 950, "Allows forced mate in 1!");
            pushDemoMove("h5f7", "Great", MoveGrade::Great, "!", 10000, "Checkmate (Qxf7#)! 135/135 Unit & Perft Tests Passed.");
            g_gameOver = true; g_showSummary = true; g_gameResultText = "Checkmate - White wins!";
            int pad, barW, bx, by, sq, bs;
            computeBoardMetrics(w, h, pad, barW, bx, by, sq, bs);
            g_fireworks.trigger(bx + bs * 0.5f, by + bs * 0.45f);
        }
    };

    for (int f = 0; f < totalFrames; ++f) {
        double tSec = static_cast<double>(f) / static_cast<double>(fps);
        double frac = tSec / std::max(1.0, totalSec);

        if (frac < 0.11) triggerSceneEvent(0);
        else if (frac < 0.18) triggerSceneEvent(1);
        else if (frac < 0.23) triggerSceneEvent(2);
        else if (frac < 0.29) triggerSceneEvent(3);
        else if (frac < 0.34) triggerSceneEvent(4);
        else if (frac < 0.40) triggerSceneEvent(5);
        else if (frac < 0.48) triggerSceneEvent(6);
        else if (frac < 0.57) triggerSceneEvent(7);
        else if (frac < 0.69) triggerSceneEvent(8);
        else if (frac < 0.77) triggerSceneEvent(9);
        else if (frac < 0.85) triggerSceneEvent(10);
        else triggerSceneEvent(11);

        // Advance smooth animations deterministically
        DWORD now = GetTickCount();
        if (g_anim.primary.active && now - g_anim.primary.startTick >= g_anim.primary.durationMs)
            g_anim.primary.active = false;
        if (g_anim.secondary.active && now - g_anim.secondary.startTick >= g_anim.secondary.durationMs)
            g_anim.secondary.active = false;
        double diff = g_evalTargetFrac - g_evalDisplayFrac;
        g_evalDisplayFrac += diff * 0.16;

        renderFrameToBackbuffer(hwnd, w, h);
        GetDIBits(g_backDc, g_backBmp, 0, static_cast<UINT>(h), pixels.data(), &bmi, DIB_RGB_COLORS);
        fwrite(pixels.data(), 1, pixels.size(), pipe);
        Sleep(10); // Advance GetTickCount naturally for smooth animation curves
    }

    _pclose(pipe);
    return 0;
}

} // namespace

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR lpCmdLine, int nShow) {
    enableDpiAwareness();

    Gdiplus::GdiplusStartupInput gi;
    Gdiplus::GdiplusStartup(&g_gdiplusToken, &gi, nullptr);

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(nullptr, reinterpret_cast<LPCWSTR>(IDC_ARROW));
    wc.lpszClassName = L"ChessCoachPro3DV2";
    RegisterClassExW(&wc);

    std::string cmdStr = lpCmdLine ? lpCmdLine : "";
    bool headlessMode = (cmdStr.find("--capture-shots") != std::string::npos) ||
                        (cmdStr.find("--record-demo") != std::string::npos);

    HWND hwnd = CreateWindowExW(
        0, L"ChessCoachPro3DV2", L"Chess Coach Pro 3D",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, 1280, 820,
        nullptr, nullptr, hInst, nullptr);

    if (headlessMode) {
        std::istringstream iss(cmdStr);
        std::string flag;
        iss >> flag;
        int rc = 0;
        if (flag == "--capture-shots") {
            std::string dir = "screenshots";
            iss >> dir;
            rc = runCaptureShots(hwnd, dir);
        } else if (flag == "--record-demo") {
            std::string outMp4, wavPath;
            double dur = 82.0;
            iss >> outMp4 >> wavPath >> dur;
            rc = runRecordDemo(hwnd, outMp4, wavPath, dur);
        }
        DestroyWindow(hwnd);
        Gdiplus::GdiplusShutdown(g_gdiplusToken);
        return rc;
    }

    ShowWindow(hwnd, nShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    Gdiplus::GdiplusShutdown(g_gdiplusToken);
    return static_cast<int>(msg.wParam);
}
