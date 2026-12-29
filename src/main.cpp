#include "../include/ChessEngine.h"
#include "../include/CoachAnalyzer.h"
#include "../include/SearchEngine.h"
#include "../include/UciClient.h"
#include <iostream>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    if (hOut != INVALID_HANDLE_VALUE && GetConsoleMode(hOut, &dwMode)) {
        SetConsoleMode(hOut, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
#endif

    ChessEngine engine;
    CoachAnalyzer coach;
    UciClient stockfish;
    SearchEngine builtinAi;
    PlayerStats whiteStats, blackStats;

    if (stockfish.isConnected()) {
        stockfish.setSkillLevel(10);
        std::cout << "[OK] Stockfish connected (" << stockfish.exePath() << ")!\n";
    } else {
        std::cout << "[OK] Built-in Tactical AI Engine active (Stockfish not found).\n";
    }

    auto analyzeCurrent = [&](int ms) -> EngineReply {
        if (stockfish.isConnected()) {
            return stockfish.analyze(engine.historyUci(), engine.turn() == Color::White, ms);
        }
        SearchResult sr = builtinAi.analyze(engine, 4, ms);
        EngineReply rep;
        rep.bestMoveUci = sr.bestMoveUci;
        rep.scoreCpWhitePov = sr.scoreCpWhitePov;
        rep.isMate = sr.isMate;
        rep.mateIn = sr.mateIn;
        rep.valid = sr.valid;
        return rep;
    };

    int lastEvalCp = 0;
    bool lastIsMate = false;
    int lastMateIn = 0;
    std::string lastBestMove;
    std::string lastMoveUci;

    while (true) {
        std::string opening = coach.detectOpening(engine.historyUci());
        engine.printBoard(lastEvalCp, lastMoveUci, opening, lastIsMate, lastMateIn);

        GameStatus status = engine.gameStatus();
        if (status != GameStatus::Ongoing) {
            std::cout << "\033[1;92m" << ChessEngine::statusToText(status) << "\033[0m\n";
            std::cout << "Command [new | undo | stats | save | pgn | fen | quit]: ";
        } else {
            std::cout << "Enter move (e.g. e2e4), or [hint | undo | new | stats | save | load | pgn | fen | quit]: ";
        }

        std::string input;
        if (!(std::cin >> input)) break;

        if (input == "quit" || input == "exit") {
            break;
        } else if (input == "new") {
            engine.reset();
            whiteStats.clear();
            blackStats.clear();
            lastEvalCp = 0;
            lastIsMate = false;
            lastMateIn = 0;
            lastBestMove.clear();
            lastMoveUci.clear();
            continue;
        } else if (input == "fen") {
            std::cout << "FEN: " << engine.toFen() << "\n";
            continue;
        } else if (input == "hint") {
            if (status == GameStatus::Ongoing) {
                EngineReply h = analyzeCurrent(180);
                if (h.valid) {
                    std::cout << "[Hint] Best move: " << engine.uciToSan(h.bestMoveUci)
                              << " (" << h.bestMoveUci << ")\n";
                }
            }
            continue;
        } else if (input == "undo") {
            Move undone;
            if (engine.undoMove(&undone)) {
                lastEvalCp = undone.prevEvalCp;
                lastIsMate = undone.prevIsMate;
                lastMateIn = undone.prevMateIn;
                lastBestMove = undone.prevBestMoveUci;
                if (engine.turn() == Color::White) whiteStats.undoLast();
                else blackStats.undoLast();
                lastMoveUci = engine.historyUci().empty() ? "" : engine.historyUci().back();
            } else {
                std::cout << "Nothing to undo.\n";
            }
            continue;
        } else if (input == "stats") {
            CoachAnalyzer::printStatsReport(whiteStats, blackStats);
            continue;
        } else if (input == "save") {
            std::cout << (engine.saveGame("game.txt") ? "Saved to game.txt\n" : "Save failed.\n");
            continue;
        } else if (input == "load") {
            if (engine.loadGame("game.txt")) {
                whiteStats.clear();
                blackStats.clear();
                lastEvalCp = engine.materialBalanceCp();
                lastIsMate = false;
                lastMateIn = 0;
                lastBestMove.clear();
                lastMoveUci = engine.historyUci().empty() ? "" : engine.historyUci().back();
                std::cout << "Loaded game.txt\n";
            } else {
                std::cout << "Load failed.\n";
            }
            continue;
        } else if (input == "pgn") {
            std::cout << (engine.exportPgn("game.pgn", "White", "Black")
                          ? "Exported to game.pgn\n" : "Export failed.\n");
            continue;
        }

        if (status != GameStatus::Ongoing) {
            std::cout << "Game is over. Type 'new', 'undo', or 'quit'.\n";
            continue;
        }

        if (!engine.isValidUci(input)) {
            std::cout << "Invalid or illegal move! Use UCI format like e2e4 (or e7e8q for promotion).\n";
            continue;
        }

        bool moverIsWhite = (engine.turn() == Color::White);
        int legalCount = static_cast<int>(engine.allLegalMoves().size());
        int evalBeforeMover = moverIsWhite ? lastEvalCp : -lastEvalCp;
        int mateBeforeMover = moverIsWhite ? lastMateIn : -lastMateIn;
        bool wasMate = lastIsMate;
        std::string engineBest = lastBestMove;

        if (engineBest.empty()) {
            EngineReply pre = analyzeCurrent(100);
            if (pre.valid) {
                engineBest = pre.bestMoveUci;
                evalBeforeMover = moverIsWhite ? pre.scoreCpWhitePov : -pre.scoreCpWhitePov;
                wasMate = pre.isMate;
                mateBeforeMover = moverIsWhite ? pre.mateIn : -pre.mateIn;
            }
        }

        engine.makeMove(input, lastEvalCp, lastBestMove, lastIsMate, lastMateIn);
        lastMoveUci = input;
        bool isSacrifice = engine.isLastMoveSacrifice();

        int evalAfterWhite = engine.materialBalanceCp();
        bool nextIsMate = false;
        int nextMateIn = 0;
        std::string nextBest;

        if (engine.gameStatus() == GameStatus::Ongoing) {
            EngineReply rep = analyzeCurrent(140);
            if (rep.valid) {
                evalAfterWhite = rep.scoreCpWhitePov;
                nextIsMate = rep.isMate;
                nextMateIn = rep.mateIn;
                nextBest = rep.bestMoveUci;
            }
        } else if (engine.gameStatus() == GameStatus::CheckmateWhiteWins) {
            evalAfterWhite = 10000; nextIsMate = true; nextMateIn = 1;
        } else if (engine.gameStatus() == GameStatus::CheckmateBlackWins) {
            evalAfterWhite = -10000; nextIsMate = true; nextMateIn = -1;
        }

        int evalAfterMover = moverIsWhite ? evalAfterWhite : -evalAfterWhite;
        int mateAfterMover = moverIsWhite ? nextMateIn : -nextMateIn;
        EvaluationResult res = coach.evaluateMove(
            engine.historyUci(),
            input,
            engineBest,
            evalBeforeMover,
            evalAfterMover,
            isSacrifice,
            legalCount,
            wasMate,
            mateBeforeMover,
            nextIsMate,
            mateAfterMover
        );

        if (moverIsWhite) whiteStats.record(res);
        else blackStats.record(res);

        std::cout << "\n" << CoachAnalyzer::gradeColorAnsi(res.grade)
                  << CoachAnalyzer::gradeBadge(res.grade) << " "
                  << CoachAnalyzer::gradeToString(res.grade) << "\033[0m - "
                  << res.message;
        if (!engineBest.empty() && engineBest != input) {
            std::cout << " (Best: " << engineBest << ")";
        }
        std::cout << "\n";

        lastEvalCp = evalAfterWhite;
        lastIsMate = nextIsMate;
        lastMateIn = nextMateIn;
        lastBestMove = nextBest;
    }

    CoachAnalyzer::printStatsReport(whiteStats, blackStats);
    return 0;
}
