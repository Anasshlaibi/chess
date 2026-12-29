#pragma once
#include "ChessEngine.h"
#include <cstdint>
#include <string>
#include <vector>

struct SearchResult {
    std::string bestMoveUci;
    std::string predictedReplyUci; // Opponent's likely response (2nd ply PV)
    int scoreCpWhitePov = 0;
    bool isMate = false;
    int mateIn = 0; // Positive = White mates in N, Negative = Black mates in |N|
    bool hasSecondBest = false;
    int secondBestCpWhitePov = 0;
    bool secondBestIsMate = false;
    int secondBestMateIn = 0;
    int depthReached = 0;
    uint64_t nodesSearched = 0;
    bool valid = false;
};

struct ThreatInfo {
    int attackerRow = -1, attackerCol = -1;
    int victimRow = -1, victimCol = -1;
    int materialAtRiskCp = 0;
    std::string description;
};

class SearchEngine {
public:
    SearchEngine();

    // Full-strength analysis for coaching, hints, and 2-step predictions
    [[nodiscard]] SearchResult analyze(const ChessEngine& engine,
                                       int maxDepth = 5,
                                       int timeLimitMs = 200,
                                       bool computeReply = false,
                                       bool computeSecondBest = false);

    // Calibrated bot move for difficulty levels 1..10
    [[nodiscard]] SearchResult findBotMove(const ChessEngine& engine, int level);

    // Beginner Threat Radar: finds player pieces currently hanging or attacked by cheaper pieces
    [[nodiscard]] static std::vector<ThreatInfo> detectThreats(const ChessEngine& engine, Color victimColor);

    // Beginner Danger Dot: returns true if playing `uci` allows an immediate profitable capture
    [[nodiscard]] static bool isMoveUnsafe(const ChessEngine& engine, const std::string& uci);

    void clearTranspositionTable();

private:
    enum class TTFlag : uint8_t { None = 0, Exact = 1, Lower = 2, Upper = 3 };

    struct TTEntry {
        uint64_t key = 0;
        int16_t score = 0;
        int8_t depth = 0;
        TTFlag flag = TTFlag::None;
        uint32_t bestMove = 0;
    };

    std::vector<TTEntry> tt_;
};
