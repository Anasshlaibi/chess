#pragma once
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

struct EngineReply {
    std::string bestMoveUci;
    std::string pvLine;          // Principal variation (space-separated UCI moves)
    int scoreCpWhitePov = 0;     // Normalized to White POV (MultiPV 1)
    bool isMate = false;
    int mateIn = 0;              // Positive = White mates in N, Negative = Black mates in |N|
    int depth = 0;

    // Second-best move (MultiPV 2) for Chess.com-style "Great (!)" single-move gap detection
    bool hasSecondBest = false;
    std::string secondBestUci;
    int secondBestCpWhitePov = 0;
    bool secondBestIsMate = false;
    int secondBestMateIn = 0;

    bool valid = false;
};

class UciClient {
public:
    explicit UciClient(const std::string& exePath = "");
    ~UciClient();

    UciClient(const UciClient&) = delete;
    UciClient& operator=(const UciClient&) = delete;

    [[nodiscard]] bool isConnected() const noexcept { return connected_; }
    [[nodiscard]] std::string exePath() const { return exePath_; }
    void setSkillLevel(int level); // 0..20
    void setMultiPV(int count);    // 1..3
    [[nodiscard]] EngineReply analyze(const std::vector<std::string>& historyUci,
                                      bool whiteToMove,
                                      int moveTimeMs = 150,
                                      int multiPv = 1);

private:
    bool connected_ = false;
    int currentMultiPv_ = 1;
    std::string exePath_;
#ifdef _WIN32
    HANDLE childStdinWrite_ = nullptr;
    HANDLE childStdoutRead_ = nullptr;
    PROCESS_INFORMATION procInfo_{};
    std::string readBuf_;
#endif
    static std::string findStockfishPath(const std::string& hint);
    bool sendLine(const std::string& line);
    bool readLine(std::string& outLine, int timeoutMs = 2000);
};
