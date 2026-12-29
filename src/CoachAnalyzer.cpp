#include "../include/CoachAnalyzer.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>

namespace {
const std::string RESET = "\033[0m";
const std::string BOLD  = "\033[1m";

struct OpeningEntry {
    const char* name;
    std::vector<const char*> moves;
};

const std::vector<OpeningEntry>& openingBook() {
    static const std::vector<OpeningEntry> book = {
        // Sicilian Defense
        {"B90 Sicilian Najdorf",           {"e2e4","c7c5","g1f3","d7d6","d2d4","c5d4","f3d4","g8f6","b1c3","a7a6"}},
        {"B70 Sicilian Dragon",            {"e2e4","c7c5","g1f3","d7d6","d2d4","c5d4","f3d4","g8f6","b1c3","g7g6"}},
        {"B50 Sicilian Open",              {"e2e4","c7c5","g1f3","d7d6","d2d4","c5d4"}},
        {"B32 Sicilian Open (Nc6)",        {"e2e4","c7c5","g1f3","b8c6","d2d4","c5d4"}},
        {"B40 Sicilian French Var.",       {"e2e4","c7c5","g1f3","e7e6"}},
        {"B23 Sicilian Closed",            {"e2e4","c7c5","b1c3"}},
        {"B22 Sicilian Alapin",            {"e2e4","c7c5","c2c3"}},
        {"B21 Smith-Morra Gambit",         {"e2e4","c7c5","d2d4","c5d4","c2c3"}},
        {"B20 Sicilian Defense",           {"e2e4","c7c5"}},

        // Ruy Lopez
        {"C78 Ruy Lopez (Morphy)",         {"e2e4","e7e5","g1f3","b8c6","f1b5","a7a6","b5a4","g8f6"}},
        {"C68 Ruy Lopez (Exchange)",       {"e2e4","e7e5","g1f3","b8c6","f1b5","a7a6","b5c6"}},
        {"C70 Ruy Lopez (Morphy Def.)",    {"e2e4","e7e5","g1f3","b8c6","f1b5","a7a6"}},
        {"C65 Ruy Lopez (Berlin Def.)",    {"e2e4","e7e5","g1f3","b8c6","f1b5","g8f6"}},
        {"C60 Ruy Lopez",                  {"e2e4","e7e5","g1f3","b8c6","f1b5"}},

        // Italian & King's Knight
        {"C53 Italian (Giuoco Piano)",     {"e2e4","e7e5","g1f3","b8c6","f1c4","f8c5","c2c3"}},
        {"C51 Evans Gambit",               {"e2e4","e7e5","g1f3","b8c6","f1c4","f8c5","b2b4"}},
        {"C50 Italian Game (Giuoco Piano)",{"e2e4","e7e5","g1f3","b8c6","f1c4","f8c5"}},
        {"C57 Fried Liver Setup",          {"e2e4","e7e5","g1f3","b8c6","f1c4","g8f6","f3g5"}},
        {"C55 Two Knights Defense",        {"e2e4","e7e5","g1f3","b8c6","f1c4","g8f6"}},
        {"C50 Italian Game",               {"e2e4","e7e5","g1f3","b8c6","f1c4"}},
        {"C45 Scotch Game",                {"e2e4","e7e5","g1f3","b8c6","d2d4","e5d4"}},
        {"C44 Scotch Opening",             {"e2e4","e7e5","g1f3","b8c6","d2d4"}},
        {"C48 Four Knights (Spanish)",     {"e2e4","e7e5","g1f3","b8c6","b1c3","g8f6","f1b5"}},
        {"C47 Four Knights Game",          {"e2e4","e7e5","g1f3","b8c6","b1c3","g8f6"}},
        {"C42 Petroff Defense",            {"e2e4","e7e5","g1f3","g8f6"}},
        {"C41 Philidor Defense",           {"e2e4","e7e5","g1f3","d7d6"}},
        {"C33 King's Gambit Accepted",     {"e2e4","e7e5","f2f4","e5f4"}},
        {"C30 King's Gambit",              {"e2e4","e7e5","f2f4"}},
        {"C25 Vienna Game",                {"e2e4","e7e5","b1c3"}},
        {"C23 Bishop's Opening",           {"e2e4","e7e5","f1c4"}},
        {"C20 King's Pawn Game",           {"e2e4","e7e5"}},

        // French, Caro-Kann, Scandinavian, Pirc, Alekhine
        {"C02 French Advance",             {"e2e4","e7e6","d2d4","d7d5","e4e5"}},
        {"C01 French Exchange",            {"e2e4","e7e6","d2d4","d7d5","e4d5"}},
        {"C10 French Defense",             {"e2e4","e7e6","d2d4","d7d5"}},
        {"C00 French Defense",             {"e2e4","e7e6"}},
        {"B12 Caro-Kann Advance",          {"e2e4","c7c6","d2d4","d7d5","e4e5"}},
        {"B13 Caro-Kann Exchange",         {"e2e4","c7c6","d2d4","d7d5","e4d5"}},
        {"B10 Caro-Kann Defense",          {"e2e4","c7c6"}},
        {"B01 Scandinavian Defense",       {"e2e4","d7d5"}},
        {"B07 Pirc Defense",               {"e2e4","d7d6","d2d4","g8f6"}},
        {"B06 Modern Defense",             {"e2e4","g7g6"}},
        {"B02 Alekhine's Defense",         {"e2e4","g8f6"}},
        {"B00 King's Pawn Opening",        {"e2e4"}},

        // Queen's Gambit & d4 Systems
        {"D37 Queen's Gambit Declined",    {"d2d4","d7d5","c2c4","e7e6","b1c3","g8f6"}},
        {"D30 Queen's Gambit Declined",    {"d2d4","d7d5","c2c4","e7e6"}},
        {"D20 Queen's Gambit Accepted",    {"d2d4","d7d5","c2c4","d5c4"}},
        {"D10 Slav Defense",               {"d2d4","d7d5","c2c4","c7c6"}},
        {"D06 Queen's Gambit",             {"d2d4","d7d5","c2c4"}},
        {"D02 London System",              {"d2d4","d7d5","c1f4"}},
        {"D02 London System",              {"d2d4","d7d5","g1f3","g8f6","c1f4"}},
        {"D00 Queen's Pawn Game",          {"d2d4","d7d5"}},

        // Indian Defenses
        {"E60 King's Indian Defense",      {"d2d4","g8f6","c2c4","g7g6","b1c3","f8g7"}},
        {"D85 Grunfeld Defense",           {"d2d4","g8f6","c2c4","g7g6","b1c3","d7d5"}},
        {"E60 King's Indian Setup",        {"d2d4","g8f6","c2c4","g7g6"}},
        {"E20 Nimzo-Indian Defense",       {"d2d4","g8f6","c2c4","e7e6","b1c3","f8b4"}},
        {"E12 Queen's Indian Defense",     {"d2d4","g8f6","c2c4","e7e6","g1f3","b7b6"}},
        {"E00 Catalan Opening",            {"d2d4","g8f6","c2c4","e7e6","g2g3"}},
        {"A56 Benoni Defense",             {"d2d4","g8f6","c2c4","c7c5"}},
        {"A45 Trompowsky Attack",          {"d2d4","g8f6","c1g5"}},
        {"A45 London System",              {"d2d4","g8f6","c1f4"}},
        {"A45 Indian Defense",             {"d2d4","g8f6"}},
        {"A80 Dutch Defense",              {"d2d4","f7f5"}},
        {"A40 Queen's Pawn Opening",       {"d2d4"}},

        // Flank Openings
        {"A20 English (Reversed Sicilian)",{"c2c4","e7e5"}},
        {"A30 English (Symmetrical)",      {"c2c4","c7c5"}},
        {"A10 English Opening",            {"c2c4"}},
        {"A09 Reti Opening",               {"g1f3","d7d5","c2c4"}},
        {"A04 Reti Opening",               {"g1f3"}},
        {"A02 Bird's Opening",             {"f2f4"}},
        {"A01 Nimzowitsch-Larsen Attack",  {"b2b3"}},
        {"A00 King's Fianchetto",          {"g2g3"}}
    };
    return book;
}
} // namespace

void PlayerStats::record(const EvaluationResult& res) {
    int idx = static_cast<int>(res.grade);
    if (idx >= 0 && idx < kGradeCount) counts[idx]++;
    moveLog.push_back(res);
    totalCpLoss += std::max(0, res.cpLoss);
    accuracySum += res.moveAccuracy;
}

void PlayerStats::undoLast() {
    if (moveLog.empty()) return;
    EvaluationResult last = moveLog.back();
    moveLog.pop_back();
    int idx = static_cast<int>(last.grade);
    if (idx >= 0 && idx < kGradeCount && counts[idx] > 0) counts[idx]--;
    totalCpLoss = std::max(0LL, totalCpLoss - std::max(0, last.cpLoss));
    accuracySum = std::max(0.0, accuracySum - last.moveAccuracy);
}

void PlayerStats::clear() {
    counts.fill(0);
    moveLog.clear();
    totalCpLoss = 0;
    accuracySum = 0.0;
}

int PlayerStats::totalMoves() const {
    return static_cast<int>(moveLog.size());
}

double PlayerStats::accuracyPercent() const {
    if (moveLog.empty()) return 100.0;
    return std::clamp(accuracySum / static_cast<double>(moveLog.size()), 0.0, 100.0);
}

double PlayerStats::averageCpLoss() const {
    if (moveLog.empty()) return 0.0;
    return static_cast<double>(totalCpLoss) / static_cast<double>(moveLog.size());
}

double CoachAnalyzer::cpToWinPercent(int cpMoverPov) {
    int cl = std::clamp(cpMoverPov, -1000, 1000);
    return std::clamp(50.0 + 50.0 * (2.0 / (1.0 + std::exp(-0.00368208 * cl)) - 1.0), 0.0, 100.0);
}

double CoachAnalyzer::scoreToExpectedPoints(int cpMoverPov, bool isMate, int mateInMoverPov) {
    if (isMate) return (mateInMoverPov > 0) ? 1.0 : 0.0;
    return cpToWinPercent(cpMoverPov) / 100.0;
}

double CoachAnalyzer::winLossToAccuracy(double winLossPct) {
    return std::clamp(103.1668 * std::exp(-0.04354 * std::max(0.0, winLossPct)) - 3.1669, 0.0, 100.0);
}

bool CoachAnalyzer::isBookMove(const std::vector<std::string>& historyUci) const {
    if (historyUci.size() > 10) return false;
    return detectOpening(historyUci) != "Starting / Unclassified";
}

EvaluationResult CoachAnalyzer::evaluateMove(
    const std::vector<std::string>& historyUci,
    const std::string& playedMoveUci,
    const std::string& engineBestMoveUci,
    int evalBeforeCpMoverPov,
    int evalAfterCpMoverPov,
    bool isSacrifice,
    int legalMoveCount,
    bool beforeIsMate,
    int beforeMateInMoverPov,
    bool afterIsMate,
    int afterMateInMoverPov,
    bool hasSecondBest,
    int secondBestCpMoverPov,
    bool secondBestIsMate,
    int secondBestMateInMoverPov
) const {
    EvaluationResult res;
    res.evalBeforeCp = evalBeforeCpMoverPov;
    res.evalAfterCp = evalAfterCpMoverPov;
    res.bestMoveUci = engineBestMoveUci;

    int cpLoss = std::max(0, evalBeforeCpMoverPov - evalAfterCpMoverPov);
    res.cpLoss = cpLoss;

    double epBefore = scoreToExpectedPoints(evalBeforeCpMoverPov, beforeIsMate, beforeMateInMoverPov);
    double epAfter  = scoreToExpectedPoints(evalAfterCpMoverPov,  afterIsMate,  afterMateInMoverPov);
    double epLost   = std::max(0.0, epBefore - epAfter);

    res.expectedPointsBefore = epBefore;
    res.expectedPointsAfter  = epAfter;
    res.expectedPointsLost   = epLost;
    res.winLossPct           = epLost * 100.0;
    res.moveAccuracy         = (legalMoveCount <= 1) ? 100.0 : winLossToAccuracy(res.winLossPct);

    bool isBest = (!engineBestMoveUci.empty() && playedMoveUci == engineBestMoveUci);
    double epGapOverSecond = 0.0;
    if (hasSecondBest) {
        double epSecond = scoreToExpectedPoints(secondBestCpMoverPov, secondBestIsMate, secondBestMateInMoverPov);
        epGapOverSecond = std::max(0.0, epBefore - epSecond);
    }

    // 1. Forced move (only 1 legal move)
    if (legalMoveCount <= 1) {
        res.grade = MoveGrade::Forced;
        res.message = "Forced move - only legal option.";
        return res;
    }

    // 2. Book move (known opening theory, unless delivering forced checkmate)
    if (!afterIsMate && isBookMove(historyUci) && epLost <= 0.03) {
        res.grade = MoveGrade::Book;
        res.message = "Book move - known opening theory.";
        res.moveAccuracy = 100.0;
        return res;
    }

    // 3. Brilliant (!!): sound material sacrifice, top-level accuracy, NOT already completely winning
    if (isSacrifice && (isBest || epLost <= 0.02) && epBefore < 0.85 && epAfter >= 0.45) {
        res.grade = MoveGrade::Brilliant;
        res.message = "Brilliant sacrifice! Sound tactical vision.";
        res.moveAccuracy = 100.0;
        return res;
    }

    // 4. Great (!): found new forced mate OR only winning/saving move (MultiPV-2 gap >= 0.18 EP)
    if (afterIsMate && afterMateInMoverPov > 0 && (!beforeIsMate || beforeMateInMoverPov <= 0)) {
        res.grade = MoveGrade::Great;
        res.message = "Great move! Forced checkmate in " + std::to_string(afterMateInMoverPov) + ".";
        res.moveAccuracy = 100.0;
        return res;
    }
    if ((isBest || epLost <= 0.015) && hasSecondBest && epGapOverSecond >= 0.18) {
        res.grade = MoveGrade::Great;
        res.message = "Great move! Only move that keeps your advantage (+" +
                      std::to_string(static_cast<int>(std::round(epGapOverSecond * 100.0))) + "% over 2nd best).";
        res.moveAccuracy = 100.0;
        return res;
    }

    // 5. Allows forced checkmate -> Blunder
    if (!beforeIsMate && afterIsMate && afterMateInMoverPov < 0) {
        res.grade = MoveGrade::Blunder;
        res.message = "Blunder! Allows forced checkmate in " + std::to_string(std::abs(afterMateInMoverPov)) + ".";
        return res;
    }

    // 6. Miss (X): missed a forced mate or clear winning tactic while staying non-losing
    if (beforeIsMate && beforeMateInMoverPov > 0 && (!afterIsMate || afterMateInMoverPov <= 0)) {
        if (epAfter >= 0.45) {
            res.grade = MoveGrade::Miss;
            res.message = "Miss! You missed a forced checkmate.";
        } else {
            res.grade = MoveGrade::Blunder;
            res.message = "Blunder! Missed forced checkmate and lost the advantage.";
        }
        return res;
    }
    if (epBefore >= 0.80 && epLost >= 0.15 && epAfter >= 0.45) {
        res.grade = MoveGrade::Miss;
        res.message = "Miss! You missed a winning continuation.";
        return res;
    }

    // 7. Standard Chess.com Expected Points Lost (delta EP) tiers
    if (isBest || epLost <= 0.005) {
        res.grade = MoveGrade::Best;
        res.message = "Best move! Top engine choice.";
    } else if (epLost <= 0.02) {
        res.grade = MoveGrade::Excellent;
        res.message = "Excellent move - nearly as strong as the best line.";
    } else if (epLost <= 0.05) {
        res.grade = MoveGrade::Good;
        res.message = "Good, solid playable move.";
    } else if (epLost <= 0.10) {
        res.grade = MoveGrade::Inaccuracy;
        res.message = "Inaccuracy - slightly imprecise.";
    } else if (epLost <= 0.20) {
        res.grade = MoveGrade::Mistake;
        res.message = "Mistake - drops noticeable winning chances.";
    } else {
        res.grade = MoveGrade::Blunder;
        res.message = "Blunder - severe drop in winning chances!";
    }
    return res;
}

std::string CoachAnalyzer::detectOpening(const std::vector<std::string>& h) const {
    if (h.empty()) return "Starting / Unclassified";

    const char* bestName = "Starting / Unclassified";
    size_t bestLen = 0;

    for (const auto& entry : openingBook()) {
        if (entry.moves.size() > h.size() || entry.moves.size() <= bestLen) continue;
        bool match = true;
        for (size_t i = 0; i < entry.moves.size(); ++i) {
            if (h[i] != entry.moves[i]) { match = false; break; }
        }
        if (match) {
            bestLen = entry.moves.size();
            bestName = entry.name;
        }
    }
    return bestName;
}

std::string CoachAnalyzer::gradeToString(MoveGrade grade) {
    switch (grade) {
        case MoveGrade::Book:       return "Book";
        case MoveGrade::Forced:     return "Forced";
        case MoveGrade::Brilliant:  return "Brilliant";
        case MoveGrade::Great:      return "Great";
        case MoveGrade::Best:       return "Best";
        case MoveGrade::Excellent:  return "Excellent";
        case MoveGrade::Good:       return "Good";
        case MoveGrade::Inaccuracy: return "Inaccuracy";
        case MoveGrade::Mistake:    return "Mistake";
        case MoveGrade::Miss:       return "Miss";
        case MoveGrade::Blunder:    return "Blunder";
    }
    return "Good";
}

std::string CoachAnalyzer::gradeShortSymbol(MoveGrade grade) {
    switch (grade) {
        case MoveGrade::Book:       return "B";
        case MoveGrade::Forced:     return "[]";
        case MoveGrade::Brilliant:  return "!!";
        case MoveGrade::Great:      return "!";
        case MoveGrade::Best:       return "*";
        case MoveGrade::Excellent:  return "+";
        case MoveGrade::Good:       return "ok";
        case MoveGrade::Inaccuracy: return "?!";
        case MoveGrade::Mistake:    return "?";
        case MoveGrade::Miss:       return "X";
        case MoveGrade::Blunder:    return "??";
    }
    return "ok";
}

std::string CoachAnalyzer::gradeBadge(MoveGrade grade) {
    switch (grade) {
        case MoveGrade::Book:       return "[ BOOK ]";
        case MoveGrade::Forced:     return "[ [] ]";
        case MoveGrade::Brilliant:  return "[ !! ]";
        case MoveGrade::Great:      return "[ ! ]";
        case MoveGrade::Best:       return "[ * ]";
        case MoveGrade::Excellent:  return "[ + ]";
        case MoveGrade::Good:       return "[ ok ]";
        case MoveGrade::Inaccuracy: return "[ ?! ]";
        case MoveGrade::Mistake:    return "[ ? ]";
        case MoveGrade::Miss:       return "[ X ]";
        case MoveGrade::Blunder:    return "[ ?? ]";
    }
    return "[ ok ]";
}

std::string CoachAnalyzer::gradeColorAnsi(MoveGrade grade) {
    switch (grade) {
        case MoveGrade::Brilliant:  return "\033[38;5;37m";
        case MoveGrade::Great:      return "\033[38;5;38m";
        case MoveGrade::Best:       return "\033[38;5;71m";
        case MoveGrade::Excellent:  return "\033[38;5;77m";
        case MoveGrade::Good:       return "\033[38;5;113m";
        case MoveGrade::Book:       return "\033[38;5;173m";
        case MoveGrade::Forced:     return "\033[38;5;146m";
        case MoveGrade::Inaccuracy: return "\033[38;5;220m";
        case MoveGrade::Mistake:    return "\033[38;5;208m";
        case MoveGrade::Miss:       return "\033[38;5;203m";
        case MoveGrade::Blunder:    return "\033[38;5;196m";
    }
    return RESET;
}

void CoachAnalyzer::printStatsReport(const PlayerStats& whiteStats, const PlayerStats& blackStats) {
    std::cout << "\n" << BOLD << "=== Game Accuracy & Move Grades ===" << RESET << "\n";
    std::cout << std::fixed << std::setprecision(1)
              << "White Accuracy: " << whiteStats.accuracyPercent()
              << "% (" << whiteStats.totalMoves() << " moves, avg loss: " << whiteStats.averageCpLoss() << " cp)\n"
              << "Black Accuracy: " << blackStats.accuracyPercent()
              << "% (" << blackStats.totalMoves() << " moves, avg loss: " << blackStats.averageCpLoss() << " cp)\n\n";

    for (int i = 0; i < PlayerStats::kGradeCount; ++i) {
        MoveGrade g = static_cast<MoveGrade>(i);
        std::cout << gradeColorAnsi(g) << BOLD
                  << std::setw(10) << gradeBadge(g) << " "
                  << std::left << std::setw(11) << gradeToString(g) << RESET
                  << " W: " << std::setw(3) << whiteStats.counts[i]
                  << " | B: " << std::setw(3) << blackStats.counts[i] << "\n";
    }
    std::cout << "\n";
}
