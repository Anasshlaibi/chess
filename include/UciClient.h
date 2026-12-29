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
    int scoreCpWhitePov = 0; // Normalized to White POV
    bool isMate = false;
    int mateIn = 0;          // Positive = White mates in N, Negative = Black mates in |N|
    bool valid = false;
};

class UciClient {
public:
    explicit UciClient(const std::string& exePath = "");
    ~UciClient();

    UciClient(const UciClient&) = delete;
    UciClient& operator=(const UciClient&) = delete;

    bool isConnected() const { return connected_; }
    std::string exePath() const { return exePath_; }
    void setSkillLevel(int level); // 0..20
    EngineReply analyze(const std::vector<std::string>& historyUci,
                        bool whiteToMove,
                        int moveTimeMs = 150);

private:
    bool connected_ = false;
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
