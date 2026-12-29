#pragma once
#include <array>
#include <string>
#include <vector>

enum class MoveGrade {
    Book = 0,
    Brilliant = 1,
    Great = 2,
    Best = 3,
    Excellent = 4,
    Good = 5,
    Inaccuracy = 6,
    Mistake = 7,
    Blunder = 8
};

struct EvaluationResult {
    MoveGrade grade = MoveGrade::Good;
    int evalBeforeCp = 0;
    int evalAfterCp = 0;
    int cpLoss = 0;
    double winLossPct = 0.0;
    double moveAccuracy = 100.0;
    std::string bestMoveUci;
    std::string message;
};

struct PlayerStats {
    std::array<int, 9> counts{};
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
        int afterMateInMoverPov = 0
    ) const;

    [[nodiscard]] std::string detectOpening(const std::vector<std::string>& historyUci) const;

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
