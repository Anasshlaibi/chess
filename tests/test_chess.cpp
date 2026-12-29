#include "../include/ChessEngine.h"
#include "../include/CoachAnalyzer.h"
#include "../include/Puzzles.h"
#include "../include/SearchEngine.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

int g_passed = 0;
int g_failed = 0;

void expect(bool cond, const char* expr, const char* testName, int line) {
    if (cond) {
        ++g_passed;
    } else {
        ++g_failed;
        std::cerr << "[FAIL] " << testName << " (line " << line << "): " << expr << '\n';
    }
}

#define EXPECT(cond) expect((cond), #cond, __func__, __LINE__)

void testPerftBenchmarks() {
    ChessEngine e;
    // Standard initial position
    EXPECT(e.perft(1) == 20ULL);
    EXPECT(e.perft(2) == 400ULL);
    EXPECT(e.perft(3) == 8902ULL);

    // Kiwipete (castling, en passant, pins, promotions)
    EXPECT(e.loadFen("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1"));
    EXPECT(e.perft(1) == 48ULL);
    EXPECT(e.perft(2) == 2039ULL);

    // Position 3: En passant horizontal pin edge case
    EXPECT(e.loadFen("8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1"));
    EXPECT(e.perft(1) == 14ULL);
    EXPECT(e.perft(2) == 191ULL);
    EXPECT(e.perft(3) == 2812ULL);

    // Position 4: Underpromotions + castling
    EXPECT(e.loadFen("r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1"));
    EXPECT(e.perft(1) == 6ULL);
    EXPECT(e.perft(2) == 264ULL);
}

void testFenAndValidation() {
    ChessEngine e;
    const std::string startFen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
    EXPECT(e.toFen() == startFen);

    // Non-promotion move with 5th promo char must be rejected
    EXPECT(!e.isValidUci("e2e4q"));
    EXPECT(e.isValidUci("e2e4"));

    // Underpromotion test + undo
    EXPECT(e.loadFen("4k3/P7/8/8/8/8/8/4K3 w - - 0 1"));
    auto moves = e.legalMovesFrom(1, 0);
    EXPECT(moves.size() == 4); // a7a8q, a7a8r, a7a8b, a7a8n
    EXPECT(e.makeMove("a7a8n"));
    EXPECT(e.pieceAt(0, 0).type == PieceType::Knight);
    EXPECT(e.undoMove());
    EXPECT(e.pieceAt(1, 0).type == PieceType::Pawn);
    EXPECT(e.pieceAt(0, 0).empty());
}

void testDrawRulesAndCheckmate() {
    ChessEngine e;

    // Threefold repetition via Knight shuffle
    const std::vector<std::string> repMoves = {
        "g1f3", "g8f6", "f3g1", "f6g8",
        "g1f3", "g8f6", "f3g1", "f6g8"
    };
    for (const auto& m : repMoves) EXPECT(e.makeMove(m));
    EXPECT(e.isThreefoldRepetition());
    EXPECT(e.gameStatus() == GameStatus::DrawThreefoldRepetition);

    // Insufficient material: K+B vs K+B same color squares -> draw
    EXPECT(e.loadFen("4k3/8/8/2b5/8/2B5/8/4K3 w - - 0 1"));
    // c5 is (3,2) -> (3+2)%2=1; c3 is (5,2) -> (5+2)%2=1 (same color!)
    EXPECT(e.isInsufficientMaterial());
    EXPECT(e.gameStatus() == GameStatus::DrawInsufficientMaterial);

    // Opposite-color bishops -> NOT insufficient material
    EXPECT(e.loadFen("4k3/8/8/2b5/8/3B4/8/4K3 w - - 0 1"));
    // c5 is (3,2)->1; d3 is (5,3)->0 (opposite colors!)
    EXPECT(!e.isInsufficientMaterial());
    EXPECT(e.gameStatus() == GameStatus::Ongoing);

    // 50-move rule
    EXPECT(e.loadFen("4k3/8/8/8/8/8/8/R3K3 w - - 100 60"));
    EXPECT(e.gameStatus() == GameStatus::DrawFiftyMove);

    // Stalemate
    EXPECT(e.loadFen("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1"));
    EXPECT(e.gameStatus() == GameStatus::Stalemate);

    // Scholar's Mate
    e.reset();
    EXPECT(e.makeMove("e2e4"));
    EXPECT(e.makeMove("e7e5"));
    EXPECT(e.makeMove("f1c4"));
    EXPECT(e.makeMove("b8c6"));
    EXPECT(e.makeMove("d1h5"));
    EXPECT(e.makeMove("g8f6"));
    EXPECT(e.makeMove("h5f7"));
    EXPECT(e.gameStatus() == GameStatus::CheckmateWhiteWins);
    EXPECT(e.history().back().san == "Qxf7#");
}

void testSanAndPgnExport() {
    ChessEngine e;
    EXPECT(e.makeMove("e2e4"));
    EXPECT(e.history().back().san == "e4");
    EXPECT(e.makeMove("e7e5"));
    EXPECT(e.makeMove("g1f3"));
    EXPECT(e.history().back().san == "Nf3");
    EXPECT(e.makeMove("b8c6"));
    EXPECT(e.makeMove("f1c4"));
    EXPECT(e.makeMove("f8c5"));
    EXPECT(e.makeMove("e1g1"));
    EXPECT(e.history().back().san == "O-O");

    const std::string pgnPath = "test_export_tmp.pgn";
    EXPECT(e.exportPgn(pgnPath, "TesterW", "TesterB"));
    std::ifstream in(pgnPath);
    std::ostringstream ss;
    ss << in.rdbuf();
    in.close();
    std::remove(pgnPath.c_str());
    std::string pgn = ss.str();
    EXPECT(pgn.find("1. e4 e5") != std::string::npos);
    EXPECT(pgn.find("4. O-O") != std::string::npos);

    // Disambiguation: two Knights able to reach d2
    EXPECT(e.loadFen("4k3/8/8/8/8/5N2/8/1N2K3 w - - 0 1"));
    EXPECT(e.uciToSan("b1d2") == "Nbd2");
    EXPECT(e.uciToSan("f3d2") == "Nfd2");
}

void testSearchEngineIntelligence() {
    SearchEngine ai;
    ChessEngine e;

    // 1. Mate-in-1 (Scholar's Mate)
    EXPECT(e.loadFen("r1bqkb1r/pppp1ppp/2n2n2/4p2Q/2B1P3/8/PPPP1PPP/RNB1K1NR w KQkq - 4 4"));
    SearchResult r1 = ai.analyze(e, 4, 250);
    EXPECT(r1.valid);
    EXPECT(r1.bestMoveUci == "h5f7");
    EXPECT(r1.isMate && r1.mateIn == 1);

    // 2. Back-rank Mate-in-1
    EXPECT(e.loadFen("6k1/5ppp/8/8/8/8/8/3R2K1 w - - 0 1"));
    SearchResult r2 = ai.analyze(e, 4, 250);
    EXPECT(r2.valid);
    EXPECT(r2.bestMoveUci == "d1d8");
    EXPECT(r2.isMate && r2.mateIn == 1);

    // 3. Captures hanging Queen
    EXPECT(e.loadFen("4k3/8/8/3q4/8/8/3R4/4K3 w - - 0 1"));
    SearchResult r3 = ai.analyze(e, 4, 250);
    EXPECT(r3.valid);
    EXPECT(r3.bestMoveUci == "d2d5");

    // 4. All bot levels 1..10 produce valid moves from startpos
    e.reset();
    for (int lvl = 1; lvl <= 10; ++lvl) {
        SearchResult br = ai.findBotMove(e, lvl);
        EXPECT(br.valid && e.isValidUci(br.bestMoveUci));
    }
}

void testCoachAnalyzer() {
    CoachAnalyzer coach;

    // Opening book detection
    std::vector<std::string> najdorf = {"e2e4","c7c5","g1f3","d7d6","d2d4","c5d4","f3d4","g8f6","b1c3","a7a6"};
    EXPECT(coach.detectOpening(najdorf).find("Najdorf") != std::string::npos);

    std::vector<std::string> ruy = {"e2e4","e7e5","g1f3","b8c6","f1b5","a7a6"};
    EXPECT(coach.detectOpening(ruy).find("Ruy Lopez") != std::string::npos);

    // Forced mate found -> Great
    EvaluationResult foundMate = coach.evaluateMove(
        {"e2e4","e7e5","f1c4","b8c6","d1h5","g8f6","h5f7"},
        "h5f7", "h5f7", 300, 10000, false, 30, false, 0, true, 1);
    EXPECT(foundMate.grade == MoveGrade::Great);

    // Missed forced mate while still equal/non-losing -> Miss (Chess.com Expected Points model)
    EvaluationResult missedMate = coach.evaluateMove(
        {"e2e4","e7e5","f1c4","b8c6","d1h5","g8f6","h5e2"},
        "h5e2", "h5f7", 10000, 50, false, 30, true, 1, false, 0);
    EXPECT(missedMate.grade == MoveGrade::Miss);

    // Forced move (only 1 legal move) -> Forced
    EvaluationResult forcedMove = coach.evaluateMove(
        {"e2e4","e7e5"}, "e1e2", "e1e2", -200, -200, false, 1);
    EXPECT(forcedMove.grade == MoveGrade::Forced);

    // Great move (!): only winning move with MultiPV-2 gap >= 0.18 EP (+350 vs -50)
    EvaluationResult greatOnly = coach.evaluateMove(
        {"e2e4","e7e5","g1f3","b8c6","f1b5","a7a6","b5a4","g8f6","e1g1","f8e7","d2d4"},
        "d2d4", "d2d4", 350, 350, false, 28,
        false, 0, false, 0,
        true, -50, false, 0);
    EXPECT(greatOnly.grade == MoveGrade::Great);

    // Brilliant (!!): sound sacrifice when NOT already completely winning (epBefore < 0.85)
    EvaluationResult brilliantSac = coach.evaluateMove(
        {"e2e4","e7e5","g1f3","b8c6","f1c4","f8c5","c2c3","g8f6","d2d4","e5d4","c4f7"},
        "c4f7", "c4f7", 120, 120, true, 25);
    EXPECT(brilliantSac.grade == MoveGrade::Brilliant);

    // Sacrifice when ALREADY up +900 cp (epBefore >= 0.85) must NOT be Brilliant (Chess.com rule!)
    EvaluationResult trivialSac = coach.evaluateMove(
        {"e2e4","e7e5","g1f3","b8c6","f1c4","f8c5","c2c3","g8f6","d2d4","e5d4","c4f7"},
        "c4f7", "c4f7", 900, 900, true, 25);
    EXPECT(trivialSac.grade == MoveGrade::Best);
}

void testV2PredictionsThreatsAndPuzzles() {
    SearchEngine ai;
    ChessEngine e;

    // 1. 2-Step Prediction returns both bestMoveUci and predictedReplyUci
    e.reset();
    SearchResult pred = ai.analyze(e, 3, 200, true);
    EXPECT(pred.valid && !pred.bestMoveUci.empty() && !pred.predictedReplyUci.empty());

    // 2. Threat Radar detects truly undefended White Knight attacked by Black Bishop
    EXPECT(e.loadFen("4k3/8/8/2b5/8/8/5N2/K7 w - - 0 1"));
    auto threats = SearchEngine::detectThreats(e, Color::White);
    EXPECT(!threats.empty());
    EXPECT(threats.front().victimRow == 6 && threats.front().victimCol == 5); // f2

    // 3. Unsafe move detector flags walking Queen into a defended pawn capture
    EXPECT(e.loadFen("4k3/4p3/3p4/8/8/8/4Q3/4K3 w - - 0 1"));
    EXPECT(SearchEngine::isMoveUnsafe(e, "e2e5")); // e5 attacked by d6 pawn!
    EXPECT(!SearchEngine::isMoveUnsafe(e, "e2e3")); // e3 is safe

    // 4. Every built-in puzzle has a valid FEN and valid legal solution move
    const auto& puzzles = builtInPuzzles();
    EXPECT(puzzles.size() >= 10);
    for (const auto& pz : puzzles) {
        ChessEngine pe;
        EXPECT(pe.loadFen(pz.fen));
        EXPECT(pe.isValidUci(pz.solutionUci));
        EXPECT(pe.makeMove(pz.solutionUci));
    }
}

int plainMinimaxNodes(ChessEngine& e, int depth, uint64_t& nodes) {
    ++nodes;
    if (depth <= 0) return (e.turn() == Color::White) ? e.materialBalanceCp() : -e.materialBalanceCp();
    auto moves = e.allLegalMoves();
    if (moves.empty()) return e.isKingInCheck(e.turn()) ? -29000 : 0;
    int best = -30000;
    for (const auto& u : moves) {
        if (!e.makeMove(u)) continue;
        int val = -plainMinimaxNodes(e, depth - 1, nodes);
        e.undoMove();
        if (val > best) best = val;
    }
    return best;
}

void runBenchmarks() {
    std::cout << "\n=== Perft Benchmarks (Initial Position) ===\n";
    ChessEngine e;
    const uint64_t expected[4] = { 20ULL, 400ULL, 8902ULL, 197281ULL };
    for (int d = 1; d <= 4; ++d) {
        e.reset();
        auto t0 = std::chrono::steady_clock::now();
        uint64_t nodes = e.perft(d);
        auto t1 = std::chrono::steady_clock::now();
        double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        double nps = (ms > 0.001) ? (static_cast<double>(nodes) / (ms / 1000.0)) : 0.0;
        std::cout << "PERFT_ROW|" << d << "|" << nodes << "|" << expected[d - 1]
                  << "|" << std::fixed << std::setprecision(2) << ms
                  << "|" << static_cast<uint64_t>(nps) << "\n";
    }

    std::cout << "\n=== AI Search Benchmark (Midgame Tactical Position) ===\n";
    const std::string midFen = "r1bq1rk1/ppp2ppp/2np1n2/2b1p3/2B1P3/2NP1N2/PPP2PPP/R1BQ1RK1 w - - 4 6";
    SearchEngine ai;
    for (int d = 1; d <= 5; ++d) {
        uint64_t mmNodes = 0;
        double mmMs = 0.0;
        if (d <= 3) {
            ChessEngine em;
            em.loadFen(midFen);
            auto t0 = std::chrono::steady_clock::now();
            plainMinimaxNodes(em, d, mmNodes);
            auto t1 = std::chrono::steady_clock::now();
            mmMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
        }
        ChessEngine ea;
        ea.loadFen(midFen);
        ai.clearTranspositionTable();
        auto t0 = std::chrono::steady_clock::now();
        SearchResult sr = ai.analyze(ea, d, 10000, false, false);
        auto t1 = std::chrono::steady_clock::now();
        double abMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
        std::cout << "AI_ROW|" << d << "|" << mmNodes << "|" << std::fixed << std::setprecision(2) << mmMs
                  << "|" << sr.nodesSearched << "|" << abMs << "|" << sr.bestMoveUci << "\n";
    }
}

} // namespace

int main(int argc, char** argv) {
    bool doBench = (argc > 1 && std::string(argv[1]) == "--benchmark");
    std::cout << "=== Chess Coach Pro Automated Test Suite ===\n";
    testPerftBenchmarks();
    testFenAndValidation();
    testDrawRulesAndCheckmate();
    testSanAndPgnExport();
    testSearchEngineIntelligence();
    testCoachAnalyzer();
    testV2PredictionsThreatsAndPuzzles();

    std::cout << "Passed: " << g_passed << " | Failed: " << g_failed << '\n';
    if (doBench && g_failed == 0) runBenchmarks();
    return (g_failed == 0) ? 0 : 1;
}
