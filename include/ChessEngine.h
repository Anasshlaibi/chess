#pragma once
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

enum class Color { White, Black };
enum class PieceType { None, Pawn, Knight, Bishop, Rook, Queen, King };

enum class GameStatus {
    Ongoing,
    CheckmateWhiteWins,
    CheckmateBlackWins,
    Stalemate,
    DrawFiftyMove,
    DrawInsufficientMaterial,
    DrawThreefoldRepetition
};

struct Piece {
    PieceType type = PieceType::None;
    Color color = Color::White;
    [[nodiscard]] bool empty() const noexcept { return type == PieceType::None; }
};

struct CastlingRights {
    bool wk = true;
    bool wq = true;
    bool bk = true;
    bool bq = true;

    [[nodiscard]] int mask() const noexcept {
        return (wk ? 1 : 0) | (wq ? 2 : 0) | (bk ? 4 : 0) | (bq ? 8 : 0);
    }
};

struct Move {
    int fromRow = 0, fromCol = 0;
    int toRow = 0, toCol = 0;
    Piece captured{};
    PieceType promotion = PieceType::None;
    bool isCastle = false;
    bool isEnPassant = false;
    int epCapturedRow = -1, epCapturedCol = -1;
    CastlingRights prevCastle{};
    int prevEpRow = -1, prevEpCol = -1;
    int prevHalfmoveClock = 0;
    uint64_t prevHash = 0;
    std::string uci;
    std::string san;
    int prevEvalCp = 0;
    bool prevIsMate = false;
    int prevMateIn = 0;
    std::string prevBestMoveUci;
};

class ChessEngine {
public:
    ChessEngine();
    void reset();

    // FEN import / export
    bool loadFen(const std::string& fen);
    [[nodiscard]] std::string toFen() const;

    // Move validation & execution
    [[nodiscard]] bool isValidUci(const std::string& uci) const;
    bool makeMove(const std::string& uci,
                  int prevEvalCp = 0,
                  const std::string& prevBestMove = "",
                  bool prevIsMate = false,
                  int prevMateIn = 0);
    bool undoMove(Move* outUndone = nullptr);

    // Board & state queries
    [[nodiscard]] Piece pieceAt(int row, int col) const;
    [[nodiscard]] Color turn() const noexcept { return sideToMove_; }
    [[nodiscard]] CastlingRights castlingRights() const noexcept { return castle_; }
    [[nodiscard]] int epRow() const noexcept { return epRow_; }
    [[nodiscard]] int epCol() const noexcept { return epCol_; }
    [[nodiscard]] int halfmoveClock() const noexcept { return halfmoveClock_; }
    [[nodiscard]] int fullmoveNumber() const noexcept { return fullmoveNumber_; }
    [[nodiscard]] uint64_t zobristHash() const noexcept { return currentHash_; }

    [[nodiscard]] const std::vector<Move>& history() const noexcept { return history_; }
    [[nodiscard]] std::vector<std::string> historyUci() const;
    [[nodiscard]] std::vector<std::string> legalMovesFrom(int row, int col) const;
    [[nodiscard]] std::vector<std::string> allLegalMoves() const;
    [[nodiscard]] std::string uciToSan(const std::string& uci) const;

    [[nodiscard]] bool isPromotionMove(int r1, int c1, int r2, int c2) const;
    [[nodiscard]] int materialBalanceCp() const;
    [[nodiscard]] int sideMaterialCp(Color c) const;
    [[nodiscard]] bool isKingInCheck(Color c) const;
    [[nodiscard]] bool isSquareAttacked(int targetRow, int targetCol, Color byColor) const;
    [[nodiscard]] bool isInsufficientMaterial() const;
    [[nodiscard]] bool isThreefoldRepetition() const;
    [[nodiscard]] GameStatus gameStatus() const;

    // Exact move-generation verification (Perft)
    [[nodiscard]] uint64_t perft(int depth);

    // Detects if the move just played gives up material (heuristic for Brilliant grading)
    [[nodiscard]] bool isLastMoveSacrifice() const;

    [[nodiscard]] std::string capturedByWhite() const;
    [[nodiscard]] std::string capturedByBlack() const;

    void printBoard(int evalCpWhitePov,
                    const std::string& lastMoveUci = "",
                    const std::string& openingName = "",
                    bool isMate = false,
                    int mateIn = 0) const;

    bool exportPgn(const std::string& path,
                   const std::string& whiteName = "White",
                   const std::string& blackName = "Black",
                   const std::string& resultStr = "") const;
    bool saveGame(const std::string& path) const;
    bool loadGame(const std::string& path);

    [[nodiscard]] static int pieceValueCp(PieceType t) noexcept;
    [[nodiscard]] static char pieceChar(Piece p) noexcept;
    [[nodiscard]] static bool inBounds(int r, int c) noexcept {
        return r >= 0 && r < 8 && c >= 0 && c < 8;
    }
    static bool parseSquare(const std::string& sq, int& row, int& col) noexcept;
    [[nodiscard]] static std::string toUci(int r1, int c1, int r2, int c2,
                                           PieceType promo = PieceType::None);
    [[nodiscard]] static std::string statusToPgnResult(GameStatus s);
    [[nodiscard]] static std::string statusToText(GameStatus s);

private:
    Piece board_[8][8]{};
    Color sideToMove_ = Color::White;
    CastlingRights castle_{};
    int epRow_ = -1, epCol_ = -1;
    int halfmoveClock_ = 0;
    int fullmoveNumber_ = 1;
    uint64_t currentHash_ = 0;
    std::vector<uint64_t> positionHashes_;
    std::vector<Move> history_;

    [[nodiscard]] uint64_t computeZobristHash() const noexcept;
    [[nodiscard]] bool isPseudoLegal(int r1, int c1, int r2, int c2, Color mover) const;
    [[nodiscard]] bool leavesOwnKingInCheck(int r1, int c1, int r2, int c2, Color mover) const;
    [[nodiscard]] bool isPathClear(int r1, int c1, int r2, int c2) const;
    [[nodiscard]] std::pair<int, int> findKing(Color c) const;
};
