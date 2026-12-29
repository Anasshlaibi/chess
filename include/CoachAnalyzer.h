#pragma once
#include <array>
#include <string>
#include <vector>

// Authentic 11-tier Chess.com-style move classification
enum class MoveGrade {
    Book = 0,
    Forced = 1,
    Brilliant = 2,
    Great = 3,
    Best = 4,
    Excellent = 5,
    Good = 6,
    Inaccuracy = 7,
    Mistake = 8,
    Miss = 9,
    Blunder = 10
};

struct EvaluationResult {
    MoveGrade grade = MoveGrade::Good;
    int evalBeforeCp = 0;
    int evalAfterCp = 0;
    int cpLoss = 0;
    double expectedPointsBefore = 0.5; // 0.00 .. 1.00
    double expectedPointsAfter = 0.5;  // 0.00 .. 1.00
    double expectedPointsLost = 0.0;   // 0.00 .. 1.00
    double winLossPct = 0.0;           // 0.0 .. 100.0
    double moveAccuracy = 100.0;
    std::string bestMoveUci;
    std::string message;
};

struct PlayerStats {
    static constexpr int kGradeCount = 11;
    std::array<int, kGradeCount> counts{};
    std::vector<EvaluationResult> moveLog;
    long long totalCpLoss = 0;
    double accuracySum = 0.0;

    void record(const EvaluationResult& res);
    void undoLast();
    void clear();
    [[nodiscard]] int totalMoves() const;
    [[nodiscard]] double accuracyPercent() const;
    [[nodiscard]] double averageCpLoss() const;
};

class CoachAnalyzer {
public:
    [[nodiscard]] EvaluationResult evaluateMove(
        const std::vector<std::string>& historyUci,
        const std::string& playedMoveUci,
        const std::string& engineBestMoveUci,
        int evalBeforeCpMoverPov,
        int evalAfterCpMoverPov,
        bool isSacrifice = false,
        int legalMoveCount = 20,
        bool beforeIsMate = false,
        int beforeMateInMoverPov = 0,
        bool afterIsMate = false,
        int afterMateInMoverPov = 0,
        bool hasSecondBest = false,
        int secondBestCpMoverPov = 0,
        bool secondBestIsMate = false,
        int secondBestMateInMoverPov = 0
    ) const;

    [[nodiscard]] std::string detectOpening(const std::vector<std::string>& historyUci) const;

    // Expected Points model (0.00..1.00) & Win% (0..100)
    [[nodiscard]] static double scoreToExpectedPoints(int cpMoverPov, bool isMate, int mateInMoverPov);
    [[nodiscard]] static double cpToWinPercent(int cpMoverPov);
    [[nodiscard]] static double winLossToAccuracy(double winLossPct);

    [[nodiscard]] static std::string gradeToString(MoveGrade grade);
    [[nodiscard]] static std::string gradeShortSymbol(MoveGrade grade);
    [[nodiscard]] static std::string gradeBadge(MoveGrade grade);
    [[nodiscard]] static std::string gradeColorAnsi(MoveGrade grade);
    static void printStatsReport(const PlayerStats& whiteStats, const PlayerStats& blackStats);

private:
    [[nodiscard]] bool isBookMove(const std::vector<std::string>& historyUci) const;
};
