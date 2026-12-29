#include "../include/ChessEngine.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace {
const std::string RESET    = "\033[0m";
const std::string BOLD     = "\033[1m";
const std::string BG_LAST  = "\033[48;5;100m";
const std::string FG_WHITE = "\033[97m";
const std::string FG_BLACK = "\033[96m";
const std::string FG_DIM   = "\033[90m";
const std::string FG_RED   = "\033[91m";
const std::string FG_MAG   = "\033[95m";

// Deterministic SplitMix64 Zobrist keys
struct ZobristTable {
    uint64_t piece[2][7][64]{};
    uint64_t castling[16]{};
    uint64_t epFile[8]{};
    uint64_t sideToMove = 0;

    ZobristTable() {
        uint64_t state = 0x9E3779B97F4A7C15ULL;
        auto next = [&]() -> uint64_t {
            uint64_t z = (state += 0x9E3779B97F4A7C15ULL);
            z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
            z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
            return z ^ (z >> 31);
        };
        for (int c = 0; c < 2; ++c)
            for (int pt = 1; pt <= 6; ++pt)
                for (int sq = 0; sq < 64; ++sq)
                    piece[c][pt][sq] = next();
        for (int i = 0; i < 16; ++i) castling[i] = next();
        for (int f = 0; f < 8; ++f) epFile[f] = next();
        sideToMove = next();
    }
};

const ZobristTable& zobrist() {
    static const ZobristTable table;
    return table;
}

std::string todayPgnDate() {
    std::time_t now = std::time(nullptr);
    std::tm* tmPtr = std::localtime(&now);
    if (!tmPtr) return "????.??.??";
    std::ostringstream oss;
    oss << std::setfill('0')
        << std::setw(4) << (tmPtr->tm_year + 1900) << "."
        << std::setw(2) << (tmPtr->tm_mon + 1) << "."
        << std::setw(2) << tmPtr->tm_mday;
    return oss.str();
}

char sanPieceLetter(PieceType t) noexcept {
    switch (t) {
        case PieceType::Knight: return 'N';
        case PieceType::Bishop: return 'B';
        case PieceType::Rook:   return 'R';
        case PieceType::Queen:  return 'Q';
        case PieceType::King:   return 'K';
        default:                return '\0';
    }
}
} // namespace

ChessEngine::ChessEngine() { reset(); }

void ChessEngine::reset() {
    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 8; ++c)
            board_[r][c] = Piece{};

    const PieceType backRank[8] = {
        PieceType::Rook, PieceType::Knight, PieceType::Bishop, PieceType::Queen,
        PieceType::King, PieceType::Bishop, PieceType::Knight, PieceType::Rook
    };

    for (int c = 0; c < 8; ++c) {
        board_[0][c] = {backRank[c], Color::Black};
        board_[1][c] = {PieceType::Pawn, Color::Black};
        board_[6][c] = {PieceType::Pawn, Color::White};
        board_[7][c] = {backRank[c], Color::White};
    }
    sideToMove_ = Color::White;
    castle_ = CastlingRights{};
    epRow_ = -1;
    epCol_ = -1;
    halfmoveClock_ = 0;
    fullmoveNumber_ = 1;
    history_.clear();
    currentHash_ = computeZobristHash();
    positionHashes_.clear();
    positionHashes_.push_back(currentHash_);
}

uint64_t ChessEngine::computeZobristHash() const noexcept {
    const auto& z = zobrist();
    uint64_t h = 0;
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            const Piece& p = board_[r][c];
            if (!p.empty()) {
                int ci = (p.color == Color::White) ? 0 : 1;
                int pt = static_cast<int>(p.type);
                h ^= z.piece[ci][pt][r * 8 + c];
            }
        }
    }
    h ^= z.castling[castle_.mask()];
    if (epRow_ >= 0 && epCol_ >= 0) {
        h ^= z.epFile[epCol_];
    }
    if (sideToMove_ == Color::Black) {
        h ^= z.sideToMove;
    }
    return h;
}

bool ChessEngine::loadFen(const std::string& fen) {
    std::istringstream iss(fen);
    std::string placement, active, castling, ep;
    int halfmove = 0, fullmove = 1;
    if (!(iss >> placement >> active >> castling >> ep)) return false;
    if (!(iss >> halfmove)) halfmove = 0;
    if (!(iss >> fullmove)) fullmove = 1;

    Piece newBoard[8][8]{};
    int r = 0, c = 0;
    for (char ch : placement) {
        if (ch == '/') {
            if (c != 8) return false;
            ++r;
            c = 0;
            if (r >= 8) return false;
        } else if (ch >= '1' && ch <= '8') {
            c += (ch - '0');
            if (c > 8) return false;
        } else {
            if (c >= 8) return false;
            Color col = std::isupper(static_cast<unsigned char>(ch)) ? Color::White : Color::Black;
            char lo = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            PieceType pt = PieceType::None;
            switch (lo) {
                case 'p': pt = PieceType::Pawn; break;
                case 'n': pt = PieceType::Knight; break;
                case 'b': pt = PieceType::Bishop; break;
                case 'r': pt = PieceType::Rook; break;
                case 'q': pt = PieceType::Queen; break;
                case 'k': pt = PieceType::King; break;
                default: return false;
            }
            newBoard[r][c++] = Piece{pt, col};
        }
    }
    if (r != 7 || c != 8) return false;

    Color newTurn = Color::White;
    if (active == "w") newTurn = Color::White;
    else if (active == "b") newTurn = Color::Black;
    else return false;

    CastlingRights newCastle{false, false, false, false};
    if (castling != "-") {
        for (char ch : castling) {
            if (ch == 'K') newCastle.wk = true;
            else if (ch == 'Q') newCastle.wq = true;
            else if (ch == 'k') newCastle.bk = true;
            else if (ch == 'q') newCastle.bq = true;
            else return false;
        }
    }

    int newEpRow = -1, newEpCol = -1;
    if (ep != "-") {
        if (!parseSquare(ep, newEpRow, newEpCol)) return false;
    }

    for (int rr = 0; rr < 8; ++rr)
        for (int cc = 0; cc < 8; ++cc)
            board_[rr][cc] = newBoard[rr][cc];

    sideToMove_ = newTurn;
    castle_ = newCastle;
    epRow_ = newEpRow;
    epCol_ = newEpCol;
    halfmoveClock_ = std::max(0, halfmove);
    fullmoveNumber_ = std::max(1, fullmove);
    history_.clear();
    currentHash_ = computeZobristHash();
    positionHashes_.clear();
    positionHashes_.push_back(currentHash_);
    return true;
}

std::string ChessEngine::toFen() const {
    std::ostringstream oss;
    for (int r = 0; r < 8; ++r) {
        int emptyCount = 0;
        for (int c = 0; c < 8; ++c) {
            if (board_[r][c].empty()) {
                ++emptyCount;
            } else {
                if (emptyCount > 0) { oss << emptyCount; emptyCount = 0; }
                oss << pieceChar(board_[r][c]);
            }
        }
        if (emptyCount > 0) oss << emptyCount;
        if (r < 7) oss << '/';
    }
    oss << ' ' << (sideToMove_ == Color::White ? 'w' : 'b') << ' ';
    std::string cs;
    if (castle_.wk) cs.push_back('K');
    if (castle_.wq) cs.push_back('Q');
    if (castle_.bk) cs.push_back('k');
    if (castle_.bq) cs.push_back('q');
    oss << (cs.empty() ? "-" : cs) << ' ';
    if (epRow_ >= 0 && epCol_ >= 0) {
        oss << static_cast<char>('a' + epCol_) << static_cast<char>('8' - epRow_);
    } else {
        oss << '-';
    }
    oss << ' ' << halfmoveClock_ << ' ' << fullmoveNumber_;
    return oss.str();
}

Piece ChessEngine::pieceAt(int row, int col) const {
    if (!inBounds(row, col)) return Piece{};
    return board_[row][col];
}

int ChessEngine::pieceValueCp(PieceType t) noexcept {
    switch (t) {
        case PieceType::Pawn:   return 100;
        case PieceType::Knight: return 320;
        case PieceType::Bishop: return 330;
        case PieceType::Rook:   return 500;
        case PieceType::Queen:  return 900;
        default:                return 0;
    }
}

char ChessEngine::pieceChar(Piece p) noexcept {
    if (p.empty()) return '.';
    char ch = '?';
    switch (p.type) {
        case PieceType::Pawn:   ch = 'p'; break;
        case PieceType::Knight: ch = 'n'; break;
        case PieceType::Bishop: ch = 'b'; break;
        case PieceType::Rook:   ch = 'r'; break;
        case PieceType::Queen:  ch = 'q'; break;
        case PieceType::King:   ch = 'k'; break;
        default: return '.';
    }
    return p.color == Color::White
        ? static_cast<char>(std::toupper(static_cast<unsigned char>(ch)))
        : ch;
}

bool ChessEngine::parseSquare(const std::string& sq, int& row, int& col) noexcept {
    if (sq.size() != 2) return false;
    char f = sq[0], r = sq[1];
    if (f < 'a' || f > 'h' || r < '1' || r > '8') return false;
    col = f - 'a';
    row = 8 - (r - '0');
    return true;
}

std::string ChessEngine::toUci(int r1, int c1, int r2, int c2, PieceType promo) {
    std::string s;
    s.reserve(5);
    s.push_back(static_cast<char>('a' + c1));
    s.push_back(static_cast<char>('8' - r1));
    s.push_back(static_cast<char>('a' + c2));
    s.push_back(static_cast<char>('8' - r2));
    if (promo == PieceType::Queen)  s.push_back('q');
    if (promo == PieceType::Rook)   s.push_back('r');
    if (promo == PieceType::Bishop) s.push_back('b');
    if (promo == PieceType::Knight) s.push_back('n');
    return s;
}

bool ChessEngine::isPathClear(int r1, int c1, int r2, int c2) const {
    int dr = (r2 > r1) - (r2 < r1);
    int dc = (c2 > c1) - (c2 < c1);
    int r = r1 + dr, c = c1 + dc;
    while (r != r2 || c != c2) {
        if (!inBounds(r, c) || !board_[r][c].empty()) return false;
        r += dr;
        c += dc;
    }
    return true;
}

std::pair<int, int> ChessEngine::findKing(Color c) const {
    for (int r = 0; r < 8; ++r)
        for (int col = 0; col < 8; ++col)
            if (board_[r][col].type == PieceType::King && board_[r][col].color == c)
                return {r, col};
    return {-1, -1};
}

bool ChessEngine::isSquareAttacked(int targetRow, int targetCol, Color byColor) const {
    if (!inBounds(targetRow, targetCol)) return false;

    // Pawns
    int pRow = (byColor == Color::White) ? (targetRow + 1) : (targetRow - 1);
    if (pRow >= 0 && pRow < 8) {
        for (int dc : {-1, 1}) {
            int pc = targetCol + dc;
            if (pc >= 0 && pc < 8) {
                const Piece& p = board_[pRow][pc];
                if (p.type == PieceType::Pawn && p.color == byColor) return true;
            }
        }
    }

    // Knights
    constexpr int kDr[8] = {-2, -2, -1, -1, 1, 1, 2, 2};
    constexpr int kDc[8] = {-1, 1, -2, 2, -2, 2, -1, 1};
    for (int i = 0; i < 8; ++i) {
        int nr = targetRow + kDr[i], nc = targetCol + kDc[i];
        if (inBounds(nr, nc)) {
            const Piece& p = board_[nr][nc];
            if (p.type == PieceType::Knight && p.color == byColor) return true;
        }
    }

    // Orthogonal sliders (Rook / Queen)
    constexpr int oDr[4] = {-1, 1, 0, 0};
    constexpr int oDc[4] = {0, 0, -1, 1};
    for (int i = 0; i < 4; ++i) {
        int nr = targetRow + oDr[i], nc = targetCol + oDc[i];
        while (inBounds(nr, nc)) {
            const Piece& p = board_[nr][nc];
            if (!p.empty()) {
                if (p.color == byColor && (p.type == PieceType::Rook || p.type == PieceType::Queen))
                    return true;
                break;
            }
            nr += oDr[i];
            nc += oDc[i];
        }
    }

    // Diagonal sliders (Bishop / Queen)
    constexpr int dDr[4] = {-1, -1, 1, 1};
    constexpr int dDc[4] = {-1, 1, -1, 1};
    for (int i = 0; i < 4; ++i) {
        int nr = targetRow + dDr[i], nc = targetCol + dDc[i];
        while (inBounds(nr, nc)) {
            const Piece& p = board_[nr][nc];
            if (!p.empty()) {
                if (p.color == byColor && (p.type == PieceType::Bishop || p.type == PieceType::Queen))
                    return true;
                break;
            }
            nr += dDr[i];
            nc += dDc[i];
        }
    }

    // King
    for (int dr = -1; dr <= 1; ++dr) {
        for (int dc = -1; dc <= 1; ++dc) {
            if (dr == 0 && dc == 0) continue;
            int nr = targetRow + dr, nc = targetCol + dc;
            if (inBounds(nr, nc)) {
                const Piece& p = board_[nr][nc];
                if (p.type == PieceType::King && p.color == byColor) return true;
            }
        }
    }
    return false;
}

bool ChessEngine::isKingInCheck(Color c) const {
    auto [kr, kc] = findKing(c);
    if (kr == -1) return false;
    Color opp = (c == Color::White) ? Color::Black : Color::White;
    return isSquareAttacked(kr, kc, opp);
}

bool ChessEngine::isPseudoLegal(int r1, int c1, int r2, int c2, Color mover) const {
    if (!inBounds(r1, c1) || !inBounds(r2, c2) || (r1 == r2 && c1 == c2)) return false;
    const Piece& src = board_[r1][c1];
    const Piece& dst = board_[r2][c2];
    if (src.empty() || src.color != mover) return false;
    if (!dst.empty() && dst.color == mover) return false;

    int dr = r2 - r1, dc = c2 - c1;
    int adr = std::abs(dr), adc = std::abs(dc);
    Color opp = (mover == Color::White) ? Color::Black : Color::White;

    switch (src.type) {
        case PieceType::Pawn: {
            int dir = (mover == Color::White) ? -1 : 1;
            int startRow = (mover == Color::White) ? 6 : 1;
            if (dc == 0 && dr == dir && dst.empty()) return true;
            if (dc == 0 && dr == 2 * dir && r1 == startRow && dst.empty() &&
                board_[r1 + dir][c1].empty()) return true;
            if (adc == 1 && dr == dir) {
                if (!dst.empty() && dst.color == opp) return true;
                if (dst.empty() && r2 == epRow_ && c2 == epCol_) return true;
            }
            return false;
        }
        case PieceType::Knight:
            return (adr == 2 && adc == 1) || (adr == 1 && adc == 2);
        case PieceType::Bishop:
            return adr == adc && isPathClear(r1, c1, r2, c2);
        case PieceType::Rook:
            return (adr == 0 || adc == 0) && isPathClear(r1, c1, r2, c2);
        case PieceType::Queen:
            return (adr == adc || adr == 0 || adc == 0) && isPathClear(r1, c1, r2, c2);
        case PieceType::King:
            if (adr <= 1 && adc <= 1) return true;
            if (adr == 0 && adc == 2) {
                if (mover == Color::White && r1 == 7 && c1 == 4) {
                    if (c2 == 6 && castle_.wk &&
                        board_[7][7].type == PieceType::Rook && board_[7][7].color == Color::White &&
                        board_[7][5].empty() && board_[7][6].empty() &&
                        !isSquareAttacked(7, 4, Color::Black) &&
                        !isSquareAttacked(7, 5, Color::Black) &&
                        !isSquareAttacked(7, 6, Color::Black)) return true;
                    if (c2 == 2 && castle_.wq &&
                        board_[7][0].type == PieceType::Rook && board_[7][0].color == Color::White &&
                        board_[7][1].empty() && board_[7][2].empty() && board_[7][3].empty() &&
                        !isSquareAttacked(7, 4, Color::Black) &&
                        !isSquareAttacked(7, 3, Color::Black) &&
                        !isSquareAttacked(7, 2, Color::Black)) return true;
                }
                if (mover == Color::Black && r1 == 0 && c1 == 4) {
                    if (c2 == 6 && castle_.bk &&
                        board_[0][7].type == PieceType::Rook && board_[0][7].color == Color::Black &&
                        board_[0][5].empty() && board_[0][6].empty() &&
                        !isSquareAttacked(0, 4, Color::White) &&
                        !isSquareAttacked(0, 5, Color::White) &&
                        !isSquareAttacked(0, 6, Color::White)) return true;
                    if (c2 == 2 && castle_.bq &&
                        board_[0][0].type == PieceType::Rook && board_[0][0].color == Color::Black &&
                        board_[0][1].empty() && board_[0][2].empty() && board_[0][3].empty() &&
                        !isSquareAttacked(0, 4, Color::White) &&
                        !isSquareAttacked(0, 3, Color::White) &&
                        !isSquareAttacked(0, 2, Color::White)) return true;
                }
            }
            return false;
        default:
            return false;
    }
}

bool ChessEngine::leavesOwnKingInCheck(int r1, int c1, int r2, int c2, Color mover) const {
    auto* self = const_cast<ChessEngine*>(this);
    Piece src = self->board_[r1][c1];
    Piece dst = self->board_[r2][c2];
    bool isEp = (src.type == PieceType::Pawn && c1 != c2 && dst.empty() &&
                 r2 == epRow_ && c2 == epCol_);
    Piece epCaptured{};
    if (isEp) {
        epCaptured = self->board_[r1][c2];
        self->board_[r1][c2] = Piece{};
    }

    self->board_[r2][c2] = src;
    self->board_[r1][c1] = Piece{};

    bool inCheck = self->isKingInCheck(mover);

    self->board_[r1][c1] = src;
    self->board_[r2][c2] = dst;
    if (isEp) self->board_[r1][c2] = epCaptured;
    return inCheck;
}

bool ChessEngine::isPromotionMove(int r1, int c1, int r2, int c2) const {
    if (!inBounds(r1, c1) || !inBounds(r2, c2)) return false;
    const Piece& src = board_[r1][c1];
    if (src.type != PieceType::Pawn) return false;
    if (src.color == Color::White && r2 == 0) return true;
    if (src.color == Color::Black && r2 == 7) return true;
    return false;
}

bool ChessEngine::isValidUci(const std::string& uci) const {
    if (uci.size() < 4 || uci.size() > 5) return false;
    int r1 = 0, c1 = 0, r2 = 0, c2 = 0;
    if (!parseSquare(uci.substr(0, 2), r1, c1)) return false;
    if (!parseSquare(uci.substr(2, 2), r2, c2)) return false;
    bool promo = isPromotionMove(r1, c1, r2, c2);
    if (uci.size() == 5) {
        if (!promo) return false;
        char p = static_cast<char>(std::tolower(static_cast<unsigned char>(uci[4])));
        if (p != 'q' && p != 'r' && p != 'b' && p != 'n') return false;
    }
    if (!isPseudoLegal(r1, c1, r2, c2, sideToMove_)) return false;
    return !leavesOwnKingInCheck(r1, c1, r2, c2, sideToMove_);
}

std::vector<std::string> ChessEngine::legalMovesFrom(int row, int col) const {
    std::vector<std::string> out;
    if (!inBounds(row, col)) return out;
    const Piece& p = board_[row][col];
    if (p.empty() || p.color != sideToMove_) return out;
    for (int r2 = 0; r2 < 8; ++r2) {
        for (int c2 = 0; c2 < 8; ++c2) {
            if (isPseudoLegal(row, col, r2, c2, sideToMove_) &&
                !leavesOwnKingInCheck(row, col, r2, c2, sideToMove_)) {
                if (isPromotionMove(row, col, r2, c2)) {
                    out.push_back(toUci(row, col, r2, c2, PieceType::Queen));
                    out.push_back(toUci(row, col, r2, c2, PieceType::Rook));
                    out.push_back(toUci(row, col, r2, c2, PieceType::Bishop));
                    out.push_back(toUci(row, col, r2, c2, PieceType::Knight));
                } else {
                    out.push_back(toUci(row, col, r2, c2, PieceType::None));
                }
            }
        }
    }
    return out;
}

std::vector<std::string> ChessEngine::allLegalMoves() const {
    std::vector<std::string> out;
    out.reserve(40);
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            if (!board_[r][c].empty() && board_[r][c].color == sideToMove_) {
                auto sub = legalMovesFrom(r, c);
                out.insert(out.end(), sub.begin(), sub.end());
            }
        }
    }
    return out;
}

std::string ChessEngine::uciToSan(const std::string& uci) const {
    if (!isValidUci(uci)) return uci;
    int r1 = 0, c1 = 0, r2 = 0, c2 = 0;
    parseSquare(uci.substr(0, 2), r1, c1);
    parseSquare(uci.substr(2, 2), r2, c2);
    const Piece moving = board_[r1][c1];
    const Piece dst = board_[r2][c2];
    const bool isEp = (moving.type == PieceType::Pawn && c1 != c2 && dst.empty() &&
                       r2 == epRow_ && c2 == epCol_);
    const bool isCapture = !dst.empty() || isEp;

    std::string san;
    if (moving.type == PieceType::King && std::abs(c2 - c1) == 2) {
        san = (c2 == 6) ? "O-O" : "O-O-O";
    } else {
        if (moving.type == PieceType::Pawn) {
            if (isCapture) {
                san.push_back(static_cast<char>('a' + c1));
                san.push_back('x');
            }
        } else {
            san.push_back(sanPieceLetter(moving.type));
            // Disambiguation: check if another same-type piece can legally reach (r2, c2)
            bool otherExists = false;
            bool sameFile = false;
            bool sameRank = false;
            for (int r = 0; r < 8; ++r) {
                for (int c = 0; c < 8; ++c) {
                    if (r == r1 && c == c1) continue;
                    const Piece& other = board_[r][c];
                    if (other.color == moving.color && other.type == moving.type &&
                        isPseudoLegal(r, c, r2, c2, moving.color) &&
                        !leavesOwnKingInCheck(r, c, r2, c2, moving.color)) {
                        otherExists = true;
                        if (c == c1) sameFile = true;
                        if (r == r1) sameRank = true;
                    }
                }
            }
            if (otherExists) {
                if (!sameFile) {
                    san.push_back(static_cast<char>('a' + c1));
                } else if (!sameRank) {
                    san.push_back(static_cast<char>('8' - r1));
                } else {
                    san.push_back(static_cast<char>('a' + c1));
                    san.push_back(static_cast<char>('8' - r1));
                }
            }
            if (isCapture) san.push_back('x');
        }
        san.push_back(static_cast<char>('a' + c2));
        san.push_back(static_cast<char>('8' - r2));

        if (isPromotionMove(r1, c1, r2, c2)) {
            char pc = (uci.size() == 5)
                ? static_cast<char>(std::toupper(static_cast<unsigned char>(uci[4])))
                : 'Q';
            san.push_back('=');
            san.push_back(pc);
        }
    }

    // Check / Checkmate suffix by simulating on a lightweight copy
    ChessEngine next = *this;
    next.history_.clear();
    next.positionHashes_.clear();
    // Apply move on copy directly without recursive SAN
    Piece mv = next.board_[r1][c1];
    if (isEp) next.board_[r1][c2] = Piece{};
    if (isPromotionMove(r1, c1, r2, c2)) {
        char pc = (uci.size() == 5)
            ? static_cast<char>(std::tolower(static_cast<unsigned char>(uci[4])))
            : 'q';
        if (pc == 'r') mv.type = PieceType::Rook;
        else if (pc == 'b') mv.type = PieceType::Bishop;
        else if (pc == 'n') mv.type = PieceType::Knight;
        else mv.type = PieceType::Queen;
    }
    if (mv.type == PieceType::King && std::abs(c2 - c1) == 2) {
        if (c2 == 6) { next.board_[r1][5] = next.board_[r1][7]; next.board_[r1][7] = Piece{}; }
        else if (c2 == 2) { next.board_[r1][3] = next.board_[r1][0]; next.board_[r1][0] = Piece{}; }
    }
    next.board_[r2][c2] = mv;
    next.board_[r1][c1] = Piece{};
    next.sideToMove_ = (sideToMove_ == Color::White) ? Color::Black : Color::White;
    next.epRow_ = (mv.type == PieceType::Pawn && std::abs(r2 - r1) == 2) ? (r1 + r2) / 2 : -1;
    next.epCol_ = (next.epRow_ >= 0) ? c1 : -1;

    if (next.isKingInCheck(next.sideToMove_)) {
        san.push_back(next.allLegalMoves().empty() ? '#' : '+');
    }
    return san;
}

bool ChessEngine::makeMove(const std::string& uci,
                           int prevEvalCp,
                           const std::string& prevBestMove,
                           bool prevIsMate,
                           int prevMateIn) {
    if (!isValidUci(uci)) return false;
    int r1 = 0, c1 = 0, r2 = 0, c2 = 0;
    parseSquare(uci.substr(0, 2), r1, c1);
    parseSquare(uci.substr(2, 2), r2, c2);

    std::string sanStr = uciToSan(uci);

    Move m;
    m.fromRow = r1; m.fromCol = c1;
    m.toRow = r2;   m.toCol = c2;
    m.prevCastle = castle_;
    m.prevEpRow = epRow_;
    m.prevEpCol = epCol_;
    m.prevHalfmoveClock = halfmoveClock_;
    m.prevHash = currentHash_;
    m.prevEvalCp = prevEvalCp;
    m.prevIsMate = prevIsMate;
    m.prevMateIn = prevMateIn;
    m.prevBestMoveUci = prevBestMove;
    m.san = std::move(sanStr);

    Piece moving = board_[r1][c1];
    Piece dst = board_[r2][c2];

    // En passant capture
    if (moving.type == PieceType::Pawn && c1 != c2 && dst.empty() && r2 == epRow_ && c2 == epCol_) {
        m.isEnPassant = true;
        m.epCapturedRow = r1;
        m.epCapturedCol = c2;
        m.captured = board_[r1][c2];
        board_[r1][c2] = Piece{};
    } else {
        m.captured = dst;
    }

    // Promotion (default to Queen if pawn reaches last rank without suffix)
    if (isPromotionMove(r1, c1, r2, c2)) {
        char pc = (uci.size() == 5)
            ? static_cast<char>(std::tolower(static_cast<unsigned char>(uci[4])))
            : 'q';
        if (pc == 'r') m.promotion = PieceType::Rook;
        else if (pc == 'b') m.promotion = PieceType::Bishop;
        else if (pc == 'n') m.promotion = PieceType::Knight;
        else m.promotion = PieceType::Queen;
        moving.type = m.promotion;
    }

    m.uci = toUci(r1, c1, r2, c2, m.promotion);

    // Castling rook move
    if (moving.type == PieceType::King && std::abs(c2 - c1) == 2) {
        m.isCastle = true;
        if (c2 == 6) {
            board_[r1][5] = board_[r1][7];
            board_[r1][7] = Piece{};
        } else if (c2 == 2) {
            board_[r1][3] = board_[r1][0];
            board_[r1][0] = Piece{};
        }
    }

    board_[r2][c2] = moving;
    board_[r1][c1] = Piece{};

    // Update castling rights
    if (moving.type == PieceType::King && moving.color == Color::White) { castle_.wk = castle_.wq = false; }
    if (moving.type == PieceType::King && moving.color == Color::Black) { castle_.bk = castle_.bq = false; }
    if ((r1 == 7 && c1 == 7) || (r2 == 7 && c2 == 7)) castle_.wk = false;
    if ((r1 == 7 && c1 == 0) || (r2 == 7 && c2 == 0)) castle_.wq = false;
    if ((r1 == 0 && c1 == 7) || (r2 == 0 && c2 == 7)) castle_.bk = false;
    if ((r1 == 0 && c1 == 0) || (r2 == 0 && c2 == 0)) castle_.bq = false;

    // Update en passant square
    if (board_[r2][c2].type == PieceType::Pawn && std::abs(r2 - r1) == 2) {
        epRow_ = (r1 + r2) / 2;
        epCol_ = c1;
    } else {
        epRow_ = -1;
        epCol_ = -1;
    }

    // Halfmove clock for 50-move draw
    if (board_[r2][c2].type == PieceType::Pawn || !m.captured.empty()) {
        halfmoveClock_ = 0;
    } else {
        ++halfmoveClock_;
    }

    if (sideToMove_ == Color::Black) {
        ++fullmoveNumber_;
    }

    history_.push_back(std::move(m));
    sideToMove_ = (sideToMove_ == Color::White) ? Color::Black : Color::White;
    currentHash_ = computeZobristHash();
    positionHashes_.push_back(currentHash_);
    return true;
}

bool ChessEngine::undoMove(Move* outUndone) {
    if (history_.empty()) return false;
    Move m = history_.back();
    history_.pop_back();
    if (!positionHashes_.empty()) positionHashes_.pop_back();

    Piece moved = board_[m.toRow][m.toCol];
    if (m.promotion != PieceType::None) moved.type = PieceType::Pawn;

    board_[m.fromRow][m.fromCol] = moved;
    if (m.isEnPassant) {
        board_[m.toRow][m.toCol] = Piece{};
        board_[m.epCapturedRow][m.epCapturedCol] = m.captured;
    } else {
        board_[m.toRow][m.toCol] = m.captured;
    }

    if (m.isCastle) {
        if (m.toCol == 6) {
            board_[m.fromRow][7] = board_[m.fromRow][5];
            board_[m.fromRow][5] = Piece{};
        } else if (m.toCol == 2) {
            board_[m.fromRow][0] = board_[m.fromRow][3];
            board_[m.fromRow][3] = Piece{};
        }
    }

    castle_ = m.prevCastle;
    epRow_ = m.prevEpRow;
    epCol_ = m.prevEpCol;
    halfmoveClock_ = m.prevHalfmoveClock;
    currentHash_ = m.prevHash;
    sideToMove_ = (sideToMove_ == Color::White) ? Color::Black : Color::White;
    if (sideToMove_ == Color::Black && fullmoveNumber_ > 1) {
        --fullmoveNumber_;
    }

    if (outUndone) *outUndone = std::move(m);
    return true;
}

uint64_t ChessEngine::perft(int depth) {
    if (depth <= 0) return 1ULL;
    auto moves = allLegalMoves();
    if (depth == 1) return static_cast<uint64_t>(moves.size());
    uint64_t nodes = 0;
    for (const auto& u : moves) {
        // Lightweight make/undo without SAN computation
        int r1 = 0, c1 = 0, r2 = 0, c2 = 0;
        parseSquare(u.substr(0, 2), r1, c1);
        parseSquare(u.substr(2, 2), r2, c2);

        Piece src = board_[r1][c1];
        Piece dst = board_[r2][c2];
        CastlingRights savedCastle = castle_;
        int savedEpR = epRow_, savedEpC = epCol_;
        int savedHalf = halfmoveClock_;

        bool isEp = (src.type == PieceType::Pawn && c1 != c2 && dst.empty() &&
                     r2 == epRow_ && c2 == epCol_);
        Piece epCap{};
        if (isEp) { epCap = board_[r1][c2]; board_[r1][c2] = Piece{}; }

        Piece moved = src;
        if (u.size() == 5) {
            char pc = u[4];
            if (pc == 'q') moved.type = PieceType::Queen;
            else if (pc == 'r') moved.type = PieceType::Rook;
            else if (pc == 'b') moved.type = PieceType::Bishop;
            else if (pc == 'n') moved.type = PieceType::Knight;
        }
        bool isCastle = (src.type == PieceType::King && std::abs(c2 - c1) == 2);
        if (isCastle) {
            if (c2 == 6) { board_[r1][5] = board_[r1][7]; board_[r1][7] = Piece{}; }
            else if (c2 == 2) { board_[r1][3] = board_[r1][0]; board_[r1][0] = Piece{}; }
        }
        board_[r2][c2] = moved;
        board_[r1][c1] = Piece{};

        if (src.type == PieceType::King && src.color == Color::White) castle_.wk = castle_.wq = false;
        if (src.type == PieceType::King && src.color == Color::Black) castle_.bk = castle_.bq = false;
        if ((r1 == 7 && c1 == 7) || (r2 == 7 && c2 == 7)) castle_.wk = false;
        if ((r1 == 7 && c1 == 0) || (r2 == 7 && c2 == 0)) castle_.wq = false;
        if ((r1 == 0 && c1 == 7) || (r2 == 0 && c2 == 7)) castle_.bk = false;
        if ((r1 == 0 && c1 == 0) || (r2 == 0 && c2 == 0)) castle_.bq = false;

        if (src.type == PieceType::Pawn && std::abs(r2 - r1) == 2) {
            epRow_ = (r1 + r2) / 2;
            epCol_ = c1;
        } else {
            epRow_ = -1;
            epCol_ = -1;
        }
        sideToMove_ = (sideToMove_ == Color::White) ? Color::Black : Color::White;

        nodes += perft(depth - 1);

        sideToMove_ = (sideToMove_ == Color::White) ? Color::Black : Color::White;
        board_[r1][c1] = src;
        board_[r2][c2] = dst;
        if (isEp) board_[r1][c2] = epCap;
        if (isCastle) {
            if (c2 == 6) { board_[r1][7] = board_[r1][5]; board_[r1][5] = Piece{}; }
            else if (c2 == 2) { board_[r1][0] = board_[r1][3]; board_[r1][3] = Piece{}; }
        }
        castle_ = savedCastle;
        epRow_ = savedEpR;
        epCol_ = savedEpC;
        halfmoveClock_ = savedHalf;
    }
    return nodes;
}

std::vector<std::string> ChessEngine::historyUci() const {
    std::vector<std::string> out;
    out.reserve(history_.size());
    for (const auto& m : history_) out.push_back(m.uci);
    return out;
}

int ChessEngine::sideMaterialCp(Color c) const {
    int total = 0;
    for (int r = 0; r < 8; ++r)
        for (int col = 0; col < 8; ++col)
            if (board_[r][col].color == c && !board_[r][col].empty())
                total += pieceValueCp(board_[r][col].type);
    return total;
}

int ChessEngine::materialBalanceCp() const {
    return sideMaterialCp(Color::White) - sideMaterialCp(Color::Black);
}

bool ChessEngine::isInsufficientMaterial() const {
    int knights = 0;
    int bishops = 0;
    int firstBishopSqColor = -1;
    bool allBishopsSameColor = true;

    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            const Piece& p = board_[r][c];
            if (p.empty() || p.type == PieceType::King) continue;
            if (p.type == PieceType::Pawn || p.type == PieceType::Rook || p.type == PieceType::Queen)
                return false;
            if (p.type == PieceType::Knight) {
                ++knights;
            } else if (p.type == PieceType::Bishop) {
                ++bishops;
                int sqColor = (r + c) & 1;
                if (firstBishopSqColor == -1) firstBishopSqColor = sqColor;
                else if (firstBishopSqColor != sqColor) allBishopsSameColor = false;
            }
        }
    }
    int minors = knights + bishops;
    if (minors <= 1) return true; // K vs K, K+B vs K, K+N vs K
    if (knights == 0 && bishops == 2 && allBishopsSameColor) return true; // K+B vs K+B same square color
    return false;
}

bool ChessEngine::isThreefoldRepetition() const {
    int count = 0;
    for (uint64_t h : positionHashes_) {
        if (h == currentHash_) {
            ++count;
            if (count >= 3) return true;
        }
    }
    return false;
}

GameStatus ChessEngine::gameStatus() const {
    if (allLegalMoves().empty()) {
        if (isKingInCheck(sideToMove_)) {
            return (sideToMove_ == Color::White)
                ? GameStatus::CheckmateBlackWins
                : GameStatus::CheckmateWhiteWins;
        }
        return GameStatus::Stalemate;
    }
    if (halfmoveClock_ >= 100) return GameStatus::DrawFiftyMove;
    if (isThreefoldRepetition()) return GameStatus::DrawThreefoldRepetition;
    if (isInsufficientMaterial()) return GameStatus::DrawInsufficientMaterial;
    return GameStatus::Ongoing;
}

bool ChessEngine::isLastMoveSacrifice() const {
    if (history_.empty()) return false;
    const Move& last = history_.back();
    const Piece& moved = board_[last.toRow][last.toCol];
    if (moved.empty() || moved.type == PieceType::King || moved.type == PieceType::Pawn) return false;
    Color opp = sideToMove_;
    int movedVal = pieceValueCp(moved.type);
    int capVal = last.captured.empty() ? 0 : pieceValueCp(last.captured.type);
    if (capVal >= movedVal) return false;
    return isSquareAttacked(last.toRow, last.toCol, opp);
}

std::string ChessEngine::capturedByWhite() const {
    std::string out;
    for (const auto& m : history_) {
        if (!m.captured.empty() && m.captured.color == Color::Black) {
            out.push_back(pieceChar(m.captured));
            out.push_back(' ');
        }
    }
    return out;
}

std::string ChessEngine::capturedByBlack() const {
    std::string out;
    for (const auto& m : history_) {
        if (!m.captured.empty() && m.captured.color == Color::White) {
            out.push_back(pieceChar(m.captured));
            out.push_back(' ');
        }
    }
    return out;
}

std::string ChessEngine::statusToPgnResult(GameStatus s) {
    switch (s) {
        case GameStatus::CheckmateWhiteWins:       return "1-0";
        case GameStatus::CheckmateBlackWins:       return "0-1";
        case GameStatus::Stalemate:
        case GameStatus::DrawFiftyMove:
        case GameStatus::DrawInsufficientMaterial:
        case GameStatus::DrawThreefoldRepetition:  return "1/2-1/2";
        default:                                   return "*";
    }
}

std::string ChessEngine::statusToText(GameStatus s) {
    switch (s) {
        case GameStatus::CheckmateWhiteWins:       return "Checkmate - White wins!";
        case GameStatus::CheckmateBlackWins:       return "Checkmate - Black wins!";
        case GameStatus::Stalemate:                return "Draw by stalemate.";
        case GameStatus::DrawFiftyMove:            return "Draw by 50-move rule.";
        case GameStatus::DrawInsufficientMaterial: return "Draw by insufficient material.";
        case GameStatus::DrawThreefoldRepetition:  return "Draw by threefold repetition.";
        default:                                   return "";
    }
}

void ChessEngine::printBoard(int evalCpWhitePov,
                             const std::string& lastMoveUci,
                             const std::string& openingName,
                             bool isMate,
                             int mateIn) const {
    int lr1 = -1, lc1 = -1, lr2 = -1, lc2 = -1;
    if (lastMoveUci.size() >= 4) {
        parseSquare(lastMoveUci.substr(0, 2), lr1, lc1);
        parseSquare(lastMoveUci.substr(2, 2), lr2, lc2);
    }

    if (isKingInCheck(sideToMove_)) {
        std::cout << BOLD << FG_RED << "\n[CHECK] "
                  << (sideToMove_ == Color::White ? "White" : "Black")
                  << " King is in check!" << RESET;
    }
    if (!openingName.empty() && openingName != "Starting / Unclassified") {
        std::cout << "\n" << FG_MAG << "Opening: " << openingName << RESET;
    }

    int clamped = isMate ? (mateIn > 0 ? 600 : -600) : std::clamp(evalCpWhitePov, -600, 600);
    int whiteSquares = static_cast<int>(std::round(((clamped + 600.0) / 1200.0) * 8.0));

    std::cout << "\n  a b c d e f g h    Eval\n";
    for (int r = 0; r < 8; ++r) {
        std::cout << (8 - r) << " ";
        for (int c = 0; c < 8; ++c) {
            bool isLast = (r == lr1 && c == lc1) || (r == lr2 && c == lc2);
            const Piece& p = board_[r][c];
            char ch = pieceChar(p);
            if (isLast) std::cout << BG_LAST;
            if (p.empty()) std::cout << FG_DIM << ch << RESET << " ";
            else if (p.color == Color::White) std::cout << BOLD << FG_WHITE << ch << RESET << " ";
            else std::cout << FG_BLACK << ch << RESET << " ";
        }
        bool isWhiteBar = (r >= (8 - whiteSquares));
        std::cout << (8 - r) << "  |" << (isWhiteBar ? "###" : "   ") << "|";
        if (r == 0) {
            if (isMate) {
                std::cout << "  M" << mateIn;
            } else {
                std::cout << std::fixed << std::setprecision(2)
                          << "  " << (evalCpWhitePov >= 0 ? "+" : "") << (evalCpWhitePov / 100.0);
            }
        }
        std::cout << "\n";
    }
    std::cout << "  a b c d e f g h    Turn: "
              << (sideToMove_ == Color::White ? "White" : "Black") << "\n";

    std::string capW = capturedByWhite();
    std::string capB = capturedByBlack();
    int matDiff = materialBalanceCp();
    std::cout << FG_DIM << "Captured  W: " << (capW.empty() ? "-" : capW)
              << "| B: " << (capB.empty() ? "-" : capB)
              << "| Mat: " << std::fixed << std::setprecision(1)
              << (matDiff >= 0 ? "+" : "") << (matDiff / 100.0) << RESET << "\n\n";
}

bool ChessEngine::exportPgn(const std::string& path,
                            const std::string& whiteName,
                            const std::string& blackName,
                            const std::string& resultStr) const {
    std::ofstream out(path);
    if (!out) return false;
    std::string res = resultStr.empty() ? statusToPgnResult(gameStatus()) : resultStr;
    out << "[Event \"Chess Coach Pro Game\"]\n";
    out << "[Site \"Chess Coach Pro\"]\n";
    out << "[Date \"" << todayPgnDate() << "\"]\n";
    out << "[White \"" << whiteName << "\"]\n";
    out << "[Black \"" << blackName << "\"]\n";
    out << "[Result \"" << res << "\"]\n\n";

    for (size_t i = 0; i < history_.size(); ++i) {
        if (i % 2 == 0) out << (i / 2 + 1) << ". ";
        const std::string& token = history_[i].san.empty() ? history_[i].uci : history_[i].san;
        out << token << " ";
        if ((i + 1) % 12 == 0) out << "\n";
    }
    out << res << "\n";
    return true;
}

bool ChessEngine::saveGame(const std::string& path) const {
    std::ofstream out(path);
    if (!out) return false;
    for (const auto& m : history_) out << m.uci << "\n";
    return true;
}

bool ChessEngine::loadGame(const std::string& path) {
    std::ifstream in(path);
    if (!in) return false;
    reset();
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty() && !makeMove(line)) return false;
    }
    return true;
}
