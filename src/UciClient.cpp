#include "../include/UciClient.h"
#include <algorithm>
#include <cstdlib>
#include <sstream>

std::string UciClient::findStockfishPath(const std::string& hint) {
#ifdef _WIN32
    std::vector<std::string> candidates;
    if (!hint.empty()) candidates.push_back(hint);
    candidates.push_back("stockfish.exe");
    candidates.push_back("engine\\stockfish.exe");
    candidates.push_back("..\\stockfish.exe");
    candidates.push_back("..\\engine\\stockfish.exe");
    for (const auto& p : candidates) {
        DWORD attr = GetFileAttributesA(p.c_str());
        if (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY)) {
            return p;
        }
    }
#else
    (void)hint;
#endif
    return "";
}

UciClient::UciClient(const std::string& exePath) {
#ifdef _WIN32
    exePath_ = findStockfishPath(exePath);
    if (exePath_.empty()) return;

    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE stdinRead = nullptr, stdoutWrite = nullptr;
    if (!CreatePipe(&stdinRead, &childStdinWrite_, &sa, 0)) return;
    if (!SetHandleInformation(childStdinWrite_, HANDLE_FLAG_INHERIT, 0)) {
        CloseHandle(stdinRead);
        CloseHandle(childStdinWrite_);
        childStdinWrite_ = nullptr;
        return;
    }

    if (!CreatePipe(&childStdoutRead_, &stdoutWrite, &sa, 0)) {
        CloseHandle(stdinRead);
        CloseHandle(childStdinWrite_);
        childStdinWrite_ = nullptr;
        return;
    }
    if (!SetHandleInformation(childStdoutRead_, HANDLE_FLAG_INHERIT, 0)) {
        CloseHandle(stdinRead);
        CloseHandle(stdoutWrite);
        CloseHandle(childStdinWrite_);
        CloseHandle(childStdoutRead_);
        childStdinWrite_ = nullptr;
        childStdoutRead_ = nullptr;
        return;
    }

    STARTUPINFOA si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdInput = stdinRead;
    si.hStdOutput = stdoutWrite;
    si.hStdError = stdoutWrite;

    std::string cmd = "\"" + exePath_ + "\"";
    if (CreateProcessA(nullptr, cmd.data(), nullptr, nullptr, TRUE,
                       CREATE_NO_WINDOW, nullptr, nullptr, &si, &procInfo_)) {
        connected_ = true;
        sendLine("uci");
        std::string line;
        while (readLine(line, 1500)) {
            if (line == "uciok") break;
        }
        sendLine("isready");
        while (readLine(line, 1500)) {
            if (line == "readyok") break;
        }
    }

    CloseHandle(stdinRead);
    CloseHandle(stdoutWrite);
    if (!connected_) {
        CloseHandle(childStdinWrite_);
        CloseHandle(childStdoutRead_);
        childStdinWrite_ = nullptr;
        childStdoutRead_ = nullptr;
    }
#else
    (void)exePath;
#endif
}

UciClient::~UciClient() {
#ifdef _WIN32
    if (connected_) {
        sendLine("quit");
        if (WaitForSingleObject(procInfo_.hProcess, 400) == WAIT_TIMEOUT) {
            TerminateProcess(procInfo_.hProcess, 0);
        }
        CloseHandle(procInfo_.hProcess);
        CloseHandle(procInfo_.hThread);
    }
    if (childStdinWrite_) CloseHandle(childStdinWrite_);
    if (childStdoutRead_) CloseHandle(childStdoutRead_);
#endif
}

bool UciClient::sendLine(const std::string& line) {
#ifdef _WIN32
    if (!connected_ || !childStdinWrite_) return false;
    std::string data = line + "\n";
    DWORD written = 0;
    return WriteFile(childStdinWrite_, data.data(),
                     static_cast<DWORD>(data.size()), &written, nullptr) != 0;
#else
    (void)line;
    return false;
#endif
}

bool UciClient::readLine(std::string& outLine, int timeoutMs) {
#ifdef _WIN32
    if (!connected_ || !childStdoutRead_) return false;
    outLine.clear();
    DWORD start = GetTickCount();
    char chunk[1024];

    while (static_cast<int>(GetTickCount() - start) < timeoutMs) {
        size_t nl = readBuf_.find('\n');
        if (nl != std::string::npos) {
            outLine = readBuf_.substr(0, nl);
            readBuf_.erase(0, nl + 1);
            if (!outLine.empty() && outLine.back() == '\r') outLine.pop_back();
            return true;
        }

        DWORD avail = 0;
        if (!PeekNamedPipe(childStdoutRead_, nullptr, 0, nullptr, &avail, nullptr)) return false;
        if (avail > 0) {
            DWORD want = std::min<DWORD>(avail, sizeof(chunk));
            DWORD read = 0;
            if (ReadFile(childStdoutRead_, chunk, want, &read, nullptr) && read > 0) {
                readBuf_.append(chunk, read);
                continue;
            }
        }
        Sleep(4);
    }
    return false;
#else
    (void)outLine;
    (void)timeoutMs;
    return false;
#endif
}

void UciClient::setSkillLevel(int level) {
    if (!connected_) return;
    level = std::clamp(level, 0, 20);
    sendLine("setoption name Skill Level value " + std::to_string(level));
    sendLine("isready");
    std::string line;
    while (readLine(line, 1000)) {
        if (line == "readyok") break;
    }
}

EngineReply UciClient::analyze(const std::vector<std::string>& historyUci,
                               bool whiteToMove,
                               int moveTimeMs) {
    EngineReply reply;
    if (!connected_) return reply;

    std::ostringstream pos;
    pos << "position startpos";
    if (!historyUci.empty()) {
        pos << " moves";
        for (const auto& m : historyUci) pos << " " << m;
    }
    sendLine(pos.str());
    sendLine("go movetime " + std::to_string(std::max(20, moveTimeMs)));

    std::string line;
    int lastScoreCp = 0;
    bool lastIsMate = false;
    int lastMateIn = 0;

    while (readLine(line, moveTimeMs + 2500)) {
        if (line.rfind("info ", 0) == 0) {
            auto matePos = line.find(" score mate ");
            if (matePos != std::string::npos) {
                std::istringstream iss(line.substr(matePos + 12));
                int m = 0;
                if (iss >> m) {
                    lastMateIn = whiteToMove ? m : -m;
                    lastScoreCp = (lastMateIn >= 0) ? 10000 : -10000;
                    lastIsMate = true;
                }
            } else {
                auto cpPos = line.find(" score cp ");
                if (cpPos != std::string::npos) {
                    std::istringstream iss(line.substr(cpPos + 10));
                    int cp = 0;
                    if (iss >> cp) {
                        lastScoreCp = whiteToMove ? cp : -cp;
                        lastIsMate = false;
                        lastMateIn = 0;
                    }
                }
            }
        } else if (line.rfind("bestmove ", 0) == 0) {
            std::istringstream iss(line.substr(9));
            iss >> reply.bestMoveUci;
            reply.scoreCpWhitePov = lastScoreCp;
            reply.isMate = lastIsMate;
            reply.mateIn = lastMateIn;
            reply.valid = !reply.bestMoveUci.empty() && reply.bestMoveUci != "(none)";
            return reply;
        }
    }
    return reply;
}
