#include "../include/SearchEngine.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <random>

namespace {

constexpr int INF_SCORE  = 30000;
constexpr int MATE_SCORE = 29000;
constexpr int MATE_THRESHOLD = 28000;
constexpr int MAX_PLY = 64;

// Compact move encoding:
// bits 0..5:   from (0..63)
// bits 6..11:  to (0..63)
// bits 12..14: promo piece type (0=none, 2=N, 3=B, 4=R, 5=Q)
// bit 15:      capture flag
// bit 16:      en passant flag
// bit 17:      castle flag
inline uint32_t packMove(int from, int to, int promo = 0,
                         bool cap = false, bool ep = false, bool castle = false) noexcept {
    return static_cast<uint32_t>(from)
         | (static_cast<uint32_t>(to) << 6)
         | (static_cast<uint32_t>(promo) << 12)
         | (cap ? (1U << 15) : 0U)
         | (ep ? (1U << 16) : 0U)
         | (castle ? (1U << 17) : 0U);
}
inline int moveFrom(uint32_t m) noexcept { return static_cast<int>(m & 63U); }
inline int moveTo(uint32_t m) noexcept { return static_cast<int>((m >> 6) & 63U); }
inline int movePromo(uint32_t m) noexcept { return static_cast<int>((m >> 12) & 7U); }
inline bool moveIsCap(uint32_t m) noexcept { return (m & (1U << 15)) != 0U; }
inline bool moveIsEp(uint32_t m) noexcept { return (m & (1U << 16)) != 0U; }
inline bool moveIsCastle(uint32_t m) noexcept { return (m & (1U << 17)) != 0U; }

std::string moveToUciString(uint32_t m) {
    int f = moveFrom(m), t = moveTo(m), pr = movePromo(m);
    PieceType pt = PieceType::None;
    if (pr == 2) pt = PieceType::Knight;
    else if (pr == 3) pt = PieceType::Bishop;
    else if (pr == 4) pt = PieceType::Rook;
    else if (pr == 5) pt = PieceType::Queen;
    return ChessEngine::toUci(f / 8, f % 8, t / 8, t % 8, pt);
}

// Piece-Square Tables (White POV, rank 8 at index 0 .. rank 1 at index 56)
constexpr int PST_PAWN_MG[64] = {
      0,  0,  0,  0,  0,  0,  0,  0,
     50, 50, 50, 50, 50, 50, 50, 50,
     12, 12, 22, 32, 32, 22, 12, 12,
      6,  6, 12, 27, 27, 12,  6,  6,
      0,  0,  4, 22, 22,  4,  0,  0,
      5, -4, -8,  2,  2, -8, -4,  5,
      5, 10, 10,-20,-20, 10, 10,  5,
      0,  0,  0,  0,  0,  0,  0,  0
};
constexpr int PST_PAWN_EG[64] = {
      0,  0,  0,  0,  0,  0,  0,  0,
     85, 85, 85, 85, 85, 85, 85, 85,
     55, 55, 55, 55, 55, 55, 55, 55,
     32, 32, 32, 32, 32, 32, 32, 32,
     18, 18, 18, 18, 18, 18, 18, 18,
      8,  8,  8,  8,  8,  8,  8,  8,
      4,  4,  4,  4,  4,  4,  4,  4,
      0,  0,  0,  0,  0,  0,  0,  0
};
constexpr int PST_KNIGHT[64] = {
    -50,-40,-30,-30,-30,-30,-40,-50,
    -40,-20,  0,  5,  5,  0,-20,-40,
    -30,  5, 12, 16, 16, 12,  5,-30,
    -30,  5, 16, 22, 22, 16,  5,-30,
    -30,  5, 16, 22, 22, 16,  5,-30,
    -30,  5, 12, 16, 16, 12,  5,-30,
    -40,-20,  0,  5,  5,  0,-20,-40,
    -50,-40,-30,-30,-30,-30,-40,-50
};
constexpr int PST_BISHOP[64] = {
    -20,-10,-10,-10,-10,-10,-10,-20,
    -10,  2,  0,  0,  0,  0,  2,-10,
    -10,  4,  8, 12, 12,  8,  4,-10,
    -10,  6,  8, 14, 14,  8,  6,-10,
    -10,  2, 12, 14, 14, 12,  2,-10,
    -10, 10, 10, 12, 12, 10, 10,-10,
    -10,  6,  0,  0,  0,  0,  6,-10,
    -20,-10,-10,-10,-10,-10,-10,-20
};
constexpr int PST_ROOK[64] = {
      0,  0,  2,  5,  5,  2,  0,  0,
      8, 12, 12, 12, 12, 12, 12,  8,
     -5,  0,  0,  0,  0,  0,  0, -5,
     -5,  0,  0,  0,  0,  0,  0, -5,
     -5,  0,  0,  0,  0,  0,  0, -5,
     -5,  0,  0,  0,  0,  0,  0, -5,
     -5,  0,  0,  0,  0,  0,  0, -5,
      0,  0,  2,  8,  8,  2,  0,  0
};
constexpr int PST_QUEEN[64] = {
    -20,-10,-10, -5, -5,-10,-10,-20,
    -10,  0,  0,  0,  0,  0,  0,-10,
    -10,  0,  5,  5,  5,  5,  0,-10,
     -5,  0,  5,  6,  6,  5,  0, -5,
      0,  0,  5,  6,  6,  5,  0, -5,
    -10,  5,  5,  5,  5,  5,  0,-10,
    -10,  0,  5,  0,  0,  0,  0,-10,
    -20,-10,-10, -5, -5,-10,-10,-20
};
constexpr int PST_KING_MG[64] = {
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -20,-30,-30,-40,-40,-30,-30,-20,
    -10,-20,-20,-20,-20,-20,-20,-10,
     18, 18,  0,  0,  0,  0, 18, 18,
     20, 30, 10,  0,  0, 10, 30, 20
};
constexpr int PST_KING_EG[64] = {
    -50,-35,-25,-20,-20,-25,-35,-50,
    -30,-15, -5,  0,  0, -5,-15,-30,
    -25, -5, 15, 22, 22, 15, -5,-25,
    -20,  0, 22, 30, 30, 22,  0,-20,
    -20,  0, 22, 30, 30, 22,  0,-20,
    -25, -5, 15, 22, 22, 15, -5,-25,
    -30,-20, -5,  0,  0, -5,-20,-30,
    -50,-35,-25,-20,-20,-25,-35,-50
};

constexpr int PIECE_VAL[7] = { 0, 100, 320, 330, 500, 900, 20000 };
constexpr int PHASE_VAL[7] = { 0, 0, 1, 1, 2, 4, 0 };

struct FastZobrist {
    uint64_t piece[2][7][64]{};
    uint64_t castling[16]{};
    uint64_t epFile[8]{};
    uint64_t side = 0;

    FastZobrist() {
        uint64_t s = 0xD1B54A32D192ED03ULL;
        auto next = [&]() -> uint64_t {
            uint64_t z = (s += 0x9E3779B97F4A7C15ULL);
            z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
            z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
            return z ^ (z >> 31);
        };
        for (int c = 0; c < 2; ++c)
            for (int p = 1; p <= 6; ++p)
                for (int sq = 0; sq < 64; ++sq)
                    piece[c][p][sq] = next();
        for (int i = 0; i < 16; ++i) castling[i] = next();
        for (int f = 0; f < 8; ++f) epFile[f] = next();
        side = next();
    }
};

const FastZobrist& fz() {
    static const FastZobrist t;
    return t;
}

struct UndoInfo {
    int8_t captured = 0;
    uint8_t prevCastle = 0;
    int8_t prevEpSq = -1;
    uint64_t prevHash = 0;
};

struct FastBoard {
    int8_t b[64]{}; // >0 white (1..6), <0 black (-1..-6), 0 empty
    int side = 1;   // +1 white, -1 black
    uint8_t castle = 0;
    int8_t epSq = -1;
    int whiteKingSq = 60;
    int blackKingSq = 4;
    uint64_t hash = 0;

    void initFrom(const ChessEngine& eng) {
        std::fill(std::begin(b), std::end(b), static_cast<int8_t>(0));
        whiteKingSq = 60;
        blackKingSq = 4;
        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                Piece p = eng.pieceAt(r, c);
                if (!p.empty()) {
                    int8_t val = static_cast<int8_t>(p.type);
                    int sq = r * 8 + c;
                    b[sq] = (p.color == Color::White) ? val : static_cast<int8_t>(-val);
                    if (p.type == PieceType::King) {
                        if (p.color == Color::White) whiteKingSq = sq;
                        else blackKingSq = sq;
                    }
                }
            }
        }
        side = (eng.turn() == Color::White) ? 1 : -1;
        castle = static_cast<uint8_t>(eng.castlingRights().mask());
        epSq = (eng.epRow() >= 0 && eng.epCol() >= 0)
            ? static_cast<int8_t>(eng.epRow() * 8 + eng.epCol())
            : static_cast<int8_t>(-1);
        recomputeHash();
    }

    void recomputeHash() noexcept {
        const auto& z = fz();
        uint64_t h = 0;
        for (int sq = 0; sq < 64; ++sq) {
            int8_t p = b[sq];
            if (p != 0) {
                int ci = (p > 0) ? 0 : 1;
                h ^= z.piece[ci][std::abs(p)][sq];
            }
        }
        h ^= z.castling[castle & 15U];
        if (epSq >= 0) h ^= z.epFile[epSq & 7];
        if (side < 0) h ^= z.side;
        hash = h;
    }

    [[nodiscard]] bool isSquareAttacked(int sq, int bySide) const noexcept {
        int r = sq >> 3, c = sq & 7;
        // Pawns
        int pr = (bySide > 0) ? (r + 1) : (r - 1);
        if (pr >= 0 && pr < 8) {
            int8_t pawn = static_cast<int8_t>(bySide * 1);
            if (c > 0 && b[pr * 8 + (c - 1)] == pawn) return true;
            if (c < 7 && b[pr * 8 + (c + 1)] == pawn) return true;
        }
        // Knights
        constexpr int kDr[8] = {-2,-2,-1,-1, 1, 1, 2, 2};
        constexpr int kDc[8] = {-1, 1,-2, 2,-2, 2,-1, 1};
        int8_t knight = static_cast<int8_t>(bySide * 2);
        for (int i = 0; i < 8; ++i) {
            int nr = r + kDr[i], nc = c + kDc[i];
            if (nr >= 0 && nr < 8 && nc >= 0 && nc < 8 && b[nr * 8 + nc] == knight) return true;
        }
        // Orthogonal sliders (Rook/Queen)
        constexpr int oDr[4] = {-1, 1, 0, 0};
        constexpr int oDc[4] = { 0, 0,-1, 1};
        int8_t rook = static_cast<int8_t>(bySide * 4);
        int8_t queen = static_cast<int8_t>(bySide * 5);
        for (int i = 0; i < 4; ++i) {
            int nr = r + oDr[i], nc = c + oDc[i];
            while (nr >= 0 && nr < 8 && nc >= 0 && nc < 8) {
                int8_t p = b[nr * 8 + nc];
                if (p != 0) {
                    if (p == rook || p == queen) return true;
                    break;
                }
                nr += oDr[i]; nc += oDc[i];
            }
        }
        // Diagonal sliders (Bishop/Queen)
        constexpr int dDr[4] = {-1,-1, 1, 1};
        constexpr int dDc[4] = {-1, 1,-1, 1};
        int8_t bishop = static_cast<int8_t>(bySide * 3);
        for (int i = 0; i < 4; ++i) {
            int nr = r + dDr[i], nc = c + dDc[i];
            while (nr >= 0 && nr < 8 && nc >= 0 && nc < 8) {
                int8_t p = b[nr * 8 + nc];
                if (p != 0) {
                    if (p == bishop || p == queen) return true;
                    break;
                }
                nr += dDr[i]; nc += dDc[i];
            }
        }
        // King
        int oppKingSq = (bySide > 0) ? whiteKingSq : blackKingSq;
        int kr = oppKingSq >> 3, kc = oppKingSq & 7;
        if (std::abs(kr - r) <= 1 && std::abs(kc - c) <= 1) return true;
        return false;
    }

    [[nodiscard]] bool inCheck(int s) const noexcept {
        int kSq = (s > 0) ? whiteKingSq : blackKingSq;
        return isSquareAttacked(kSq, -s);
    }

    void generatePseudoMoves(std::vector<uint32_t>& out, bool capturesOnly = false) const {
        out.clear();
        for (int sq = 0; sq < 64; ++sq) {
            int8_t p = b[sq];
            if (p == 0 || (p > 0 ? 1 : -1) != side) continue;
            int pt = std::abs(p);
            int r = sq >> 3, c = sq & 7;

            if (pt == 1) { // Pawn
                int dir = (side > 0) ? -1 : 1;
                int startRow = (side > 0) ? 6 : 1;
                int promoRow = (side > 0) ? 0 : 7;
                int nr = r + dir;
                if (nr >= 0 && nr < 8) {
                    int fwd = nr * 8 + c;
                    if (b[fwd] == 0) {
                        if (nr == promoRow) {
                            out.push_back(packMove(sq, fwd, 5));
                            if (!capturesOnly) {
                                out.push_back(packMove(sq, fwd, 4));
                                out.push_back(packMove(sq, fwd, 3));
                                out.push_back(packMove(sq, fwd, 2));
                            }
                        } else if (!capturesOnly) {
                            out.push_back(packMove(sq, fwd));
                            if (r == startRow) {
                                int fwd2 = (r + 2 * dir) * 8 + c;
                                if (b[fwd2] == 0) out.push_back(packMove(sq, fwd2));
                            }
                        }
                    }
                    for (int dc : {-1, 1}) {
                        int nc = c + dc;
                        if (nc < 0 || nc >= 8) continue;
                        int capSq = nr * 8 + nc;
                        if (b[capSq] != 0 && (b[capSq] > 0 ? 1 : -1) == -side) {
                            if (nr == promoRow) {
                                out.push_back(packMove(sq, capSq, 5, true));
                                out.push_back(packMove(sq, capSq, 4, true));
                                out.push_back(packMove(sq, capSq, 3, true));
                                out.push_back(packMove(sq, capSq, 2, true));
                            } else {
                                out.push_back(packMove(sq, capSq, 0, true));
                            }
                        } else if (capSq == epSq) {
                            out.push_back(packMove(sq, capSq, 0, true, true));
                        }
                    }
                }
            } else if (pt == 2) { // Knight
                constexpr int kDr[8] = {-2,-2,-1,-1, 1, 1, 2, 2};
                constexpr int kDc[8] = {-1, 1,-2, 2,-2, 2,-1, 1};
                for (int i = 0; i < 8; ++i) {
                    int nr = r + kDr[i], nc = c + kDc[i];
                    if (nr < 0 || nr >= 8 || nc < 0 || nc >= 8) continue;
                    int to = nr * 8 + nc;
                    if (b[to] == 0) {
                        if (!capturesOnly) out.push_back(packMove(sq, to));
                    } else if ((b[to] > 0 ? 1 : -1) == -side) {
                        out.push_back(packMove(sq, to, 0, true));
                    }
                }
            } else if (pt == 3 || pt == 4 || pt == 5) { // Sliders
                constexpr int drs[8] = {-1, 1, 0, 0,-1,-1, 1, 1};
                constexpr int dcs[8] = { 0, 0,-1, 1,-1, 1,-1, 1};
                int start = (pt == 3) ? 4 : 0;
                int end   = (pt == 4) ? 4 : 8;
                for (int i = start; i < end; ++i) {
                    int nr = r + drs[i], nc = c + dcs[i];
                    while (nr >= 0 && nr < 8 && nc >= 0 && nc < 8) {
                        int to = nr * 8 + nc;
                        if (b[to] == 0) {
                            if (!capturesOnly) out.push_back(packMove(sq, to));
                        } else {
                            if ((b[to] > 0 ? 1 : -1) == -side) {
                                out.push_back(packMove(sq, to, 0, true));
                            }
                            break;
                        }
                        nr += drs[i]; nc += dcs[i];
                    }
                }
            } else if (pt == 6) { // King
                for (int dr = -1; dr <= 1; ++dr) {
                    for (int dc = -1; dc <= 1; ++dc) {
                        if (dr == 0 && dc == 0) continue;
                        int nr = r + dr, nc = c + dc;
                        if (nr < 0 || nr >= 8 || nc < 0 || nc >= 8) continue;
                        int to = nr * 8 + nc;
                        if (b[to] == 0) {
                            if (!capturesOnly) out.push_back(packMove(sq, to));
                        } else if ((b[to] > 0 ? 1 : -1) == -side) {
                            out.push_back(packMove(sq, to, 0, true));
                        }
                    }
                }
                if (!capturesOnly) {
                    if (side > 0 && sq == 60) {
                        if ((castle & 1U) && b[61] == 0 && b[62] == 0 && b[63] == 4 &&
                            !isSquareAttacked(60, -1) && !isSquareAttacked(61, -1) && !isSquareAttacked(62, -1))
                            out.push_back(packMove(60, 62, 0, false, false, true));
                        if ((castle & 2U) && b[59] == 0 && b[58] == 0 && b[57] == 0 && b[56] == 4 &&
                            !isSquareAttacked(60, -1) && !isSquareAttacked(59, -1) && !isSquareAttacked(58, -1))
                            out.push_back(packMove(60, 58, 0, false, false, true));
                    } else if (side < 0 && sq == 4) {
                        if ((castle & 4U) && b[5] == 0 && b[6] == 0 && b[7] == -4 &&
                            !isSquareAttacked(4, 1) && !isSquareAttacked(5, 1) && !isSquareAttacked(6, 1))
                            out.push_back(packMove(4, 6, 0, false, false, true));
                        if ((castle & 8U) && b[3] == 0 && b[2] == 0 && b[1] == 0 && b[0] == -4 &&
                            !isSquareAttacked(4, 1) && !isSquareAttacked(3, 1) && !isSquareAttacked(2, 1))
                            out.push_back(packMove(4, 2, 0, false, false, true));
                    }
                }
            }
        }
    }

    bool makeMove(uint32_t m, UndoInfo& u) noexcept {
        const auto& z = fz();
        int from = moveFrom(m), to = moveTo(m), promo = movePromo(m);
        u.prevCastle = castle;
        u.prevEpSq = epSq;
        u.prevHash = hash;

        int8_t mover = b[from];
        int ci = (mover > 0) ? 0 : 1;
        int pt = std::abs(mover);

        if (epSq >= 0) hash ^= z.epFile[epSq & 7];
        hash ^= z.castling[castle & 15U];
        hash ^= z.piece[ci][pt][from];

        if (moveIsEp(m)) {
            int capSq = (from & 56) + (to & 7);
            u.captured = b[capSq];
            int oci = (u.captured > 0) ? 0 : 1;
            hash ^= z.piece[oci][1][capSq];
            b[capSq] = 0;
        } else {
            u.captured = b[to];
            if (u.captured != 0) {
                int oci = (u.captured > 0) ? 0 : 1;
                hash ^= z.piece[oci][std::abs(u.captured)][to];
            }
        }

        int8_t placed = (promo != 0) ? static_cast<int8_t>(side * promo) : mover;
        b[to] = placed;
        b[from] = 0;
        hash ^= z.piece[ci][std::abs(placed)][to];

        if (pt == 6) {
            if (side > 0) whiteKingSq = to;
            else blackKingSq = to;
            if (moveIsCastle(m)) {
                int rFrom = (to > from) ? (from + 3) : (from - 4);
                int rTo   = (to > from) ? (from + 1) : (from - 1);
                int8_t rook = b[rFrom];
                hash ^= z.piece[ci][4][rFrom];
                hash ^= z.piece[ci][4][rTo];
                b[rTo] = rook;
                b[rFrom] = 0;
            }
        }

        // Update castling mask
        if (from == 60 || to == 60) castle &= ~3U;
        if (from == 4  || to == 4)  castle &= ~12U;
        if (from == 63 || to == 63) castle &= ~1U;
        if (from == 56 || to == 56) castle &= ~2U;
        if (from == 7  || to == 7)  castle &= ~4U;
        if (from == 0  || to == 0)  castle &= ~8U;

        if (pt == 1 && std::abs(to - from) == 16) {
            epSq = static_cast<int8_t>((from + to) / 2);
            hash ^= z.epFile[epSq & 7];
        } else {
            epSq = -1;
        }

        hash ^= z.castling[castle & 15U];
        hash ^= z.side;

        int movedSide = side;
        side = -side;

        if (inCheck(movedSide)) {
            unmakeMove(m, u);
            return false;
        }
        return true;
    }

    void unmakeMove(uint32_t m, const UndoInfo& u) noexcept {
        side = -side;
        int from = moveFrom(m), to = moveTo(m), promo = movePromo(m);
        int8_t mover = (promo != 0) ? static_cast<int8_t>(side * 1) : b[to];
        b[from] = mover;

        if (moveIsEp(m)) {
            b[to] = 0;
            int capSq = (from & 56) + (to & 7);
            b[capSq] = u.captured;
        } else {
            b[to] = u.captured;
        }

        if (std::abs(mover) == 6) {
            if (side > 0) whiteKingSq = from;
            else blackKingSq = from;
            if (moveIsCastle(m)) {
                int rFrom = (to > from) ? (from + 3) : (from - 4);
                int rTo   = (to > from) ? (from + 1) : (from - 1);
                b[rFrom] = b[rTo];
                b[rTo] = 0;
            }
        }

        castle = u.prevCastle;
        epSq = u.prevEpSq;
        hash = u.prevHash;
    }

    [[nodiscard]] int evaluateSidePov() const noexcept {
        int mg = 0, eg = 0, phase = 0;
        int wBishops = 0, bBishops = 0;
        int wPawnFiles[8]{}, bPawnFiles[8]{};

        for (int sq = 0; sq < 64; ++sq) {
            int8_t p = b[sq];
            if (p == 0) continue;
            bool isW = (p > 0);
            int pt = std::abs(p);
            int psq = isW ? sq : (sq ^ 56); // mirror vertically for Black
            int sign = isW ? 1 : -1;

            phase += PHASE_VAL[pt];
            int val = PIECE_VAL[pt];
            int mgAdd = val;
            int egAdd = val;

            switch (pt) {
                case 1:
                    mgAdd += PST_PAWN_MG[psq];
                    egAdd += PST_PAWN_EG[psq];
                    if (isW) wPawnFiles[sq & 7]++;
                    else bPawnFiles[sq & 7]++;
                    break;
                case 2:
                    mgAdd += PST_KNIGHT[psq];
                    egAdd += PST_KNIGHT[psq];
                    break;
                case 3:
                    mgAdd += PST_BISHOP[psq];
                    egAdd += PST_BISHOP[psq];
                    if (isW) ++wBishops; else ++bBishops;
                    break;
                case 4:
                    mgAdd += PST_ROOK[psq];
                    egAdd += PST_ROOK[psq];
                    break;
                case 5:
                    mgAdd += PST_QUEEN[psq];
                    egAdd += PST_QUEEN[psq];
                    break;
                case 6:
                    mgAdd += PST_KING_MG[psq];
                    egAdd += PST_KING_EG[psq];
                    break;
            }
            mg += sign * mgAdd;
            eg += sign * egAdd;
        }

        // Bishop pair bonus
        if (wBishops >= 2) { mg += 32; eg += 42; }
        if (bBishops >= 2) { mg -= 32; eg -= 42; }

        // Doubled pawns & rook open/semi-open file bonus
        for (int f = 0; f < 8; ++f) {
            if (wPawnFiles[f] > 1) { mg -= 14 * (wPawnFiles[f] - 1); eg -= 18 * (wPawnFiles[f] - 1); }
            if (bPawnFiles[f] > 1) { mg += 14 * (bPawnFiles[f] - 1); eg += 18 * (bPawnFiles[f] - 1); }
        }
        for (int sq = 0; sq < 64; ++sq) {
            int8_t p = b[sq];
            if (p == 4) {
                int f = sq & 7;
                if (wPawnFiles[f] == 0) {
                    int bonus = (bPawnFiles[f] == 0) ? 20 : 10;
                    mg += bonus; eg += bonus / 2;
                }
            } else if (p == -4) {
                int f = sq & 7;
                if (bPawnFiles[f] == 0) {
                    int bonus = (wPawnFiles[f] == 0) ? 20 : 10;
                    mg -= bonus; eg -= bonus / 2;
                }
            }
        }

        int clampedPhase = std::min(24, phase);
        int whiteScore = (mg * clampedPhase + eg * (24 - clampedPhase)) / 24;
        return side * whiteScore;
    }
};

struct SearchContext {
    FastBoard board;
    std::chrono::steady_clock::time_point deadline;
    bool timeUp = false;
    uint64_t nodes = 0;
    uint32_t killers[MAX_PLY][2]{};

    bool checkTime() noexcept {
        if ((nodes & 2047ULL) == 0ULL) {
            if (std::chrono::steady_clock::now() >= deadline) {
                timeUp = true;
            }
        }
        return timeUp;
    }

    int scoreMove(uint32_t m, uint32_t ttMove, int ply) const noexcept {
        if (m == ttMove) return 1000000;
        int score = 0;
        if (moveIsCap(m)) {
            int victim = moveIsEp(m) ? 1 : std::abs(board.b[moveTo(m)]);
            int attacker = std::abs(board.b[moveFrom(m)]);
            score += 100000 + PIECE_VAL[victim] * 10 - PIECE_VAL[attacker];
        }
        int pr = movePromo(m);
        if (pr != 0) score += 90000 + PIECE_VAL[pr];
        if (!moveIsCap(m) && ply < MAX_PLY) {
            if (m == killers[ply][0]) score += 80000;
            else if (m == killers[ply][1]) score += 70000;
        }
        return score;
    }

    int quiesce(int alpha, int beta, int ply) {
        ++nodes;
        if (checkTime()) return 0;

        int standPat = board.evaluateSidePov();
        if (ply >= MAX_PLY - 1) return standPat;
        if (standPat >= beta) return beta;
        if (standPat > alpha) alpha = standPat;

        std::vector<uint32_t> moves;
        moves.reserve(24);
        board.generatePseudoMoves(moves, true);

        std::vector<std::pair<int, uint32_t>> scored;
        scored.reserve(moves.size());
        for (uint32_t m : moves) scored.emplace_back(scoreMove(m, 0, ply), m);
        std::sort(scored.begin(), scored.end(),
                  [](const auto& a, const auto& b) { return a.first > b.first; });

        for (const auto& [sc, m] : scored) {
            (void)sc;
            UndoInfo u;
            if (!board.makeMove(m, u)) continue;
            int val = -quiesce(-beta, -alpha, ply + 1);
            board.unmakeMove(m, u);
            if (timeUp) return 0;
            if (val >= beta) return beta;
            if (val > alpha) alpha = val;
        }
        return alpha;
    }
};

} // namespace

SearchEngine::SearchEngine() : tt_(65536) {}

void SearchEngine::clearTranspositionTable() {
    std::fill(tt_.begin(), tt_.end(), TTEntry{});
}

SearchResult SearchEngine::analyze(const ChessEngine& engine,
                                   int maxDepth,
                                   int timeLimitMs,
                                   bool computeReply,
                                   bool computeSecondBest) {
    SearchResult res;
    auto legal = engine.allLegalMoves();
    if (legal.empty()) return res;

    SearchContext ctx;
    ctx.board.initFrom(engine);
    ctx.deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(std::max(15, timeLimitMs));

    const size_t ttMask = tt_.size() - 1;

    auto negamax = [&](auto& self, int depth, int alpha, int beta, int ply) -> int {
        ++ctx.nodes;
        if (ctx.checkTime()) return 0;

        bool inChk = ctx.board.inCheck(ctx.board.side);
        if (inChk && ply < MAX_PLY - 4) ++depth; // check extension
        if (depth <= 0) return ctx.quiesce(alpha, beta, ply);

        uint64_t key = ctx.board.hash;
        TTEntry& tte = tt_[key & ttMask];
        uint32_t ttMove = 0;
        if (tte.key == key && tte.flag != TTFlag::None) {
            ttMove = tte.bestMove;
            if (tte.depth >= depth && ply > 0) {
                int ttScore = tte.score;
                if (ttScore > MATE_THRESHOLD) ttScore -= ply;
                else if (ttScore < -MATE_THRESHOLD) ttScore += ply;
                if (tte.flag == TTFlag::Exact) return ttScore;
                if (tte.flag == TTFlag::Lower && ttScore >= beta) return ttScore;
                if (tte.flag == TTFlag::Upper && ttScore <= alpha) return ttScore;
            }
        }

        std::vector<uint32_t> moves;
        moves.reserve(40);
        ctx.board.generatePseudoMoves(moves, false);

        std::vector<std::pair<int, uint32_t>> scored;
        scored.reserve(moves.size());
        for (uint32_t m : moves) scored.emplace_back(ctx.scoreMove(m, ttMove, ply), m);
        std::sort(scored.begin(), scored.end(),
                  [](const auto& a, const auto& b) { return a.first > b.first; });

        int origAlpha = alpha;
        int bestScore = -INF_SCORE;
        uint32_t bestMove = 0;
        int legalCount = 0;

        for (const auto& [sc, m] : scored) {
            (void)sc;
            UndoInfo u;
            if (!ctx.board.makeMove(m, u)) continue;
            ++legalCount;

            int score = -self(self, depth - 1, -beta, -alpha, ply + 1);
            ctx.board.unmakeMove(m, u);
            if (ctx.timeUp) return 0;

            if (score > bestScore) {
                bestScore = score;
                bestMove = m;
            }
            if (score > alpha) {
                alpha = score;
                if (alpha >= beta) {
                    if (!moveIsCap(m) && ply < MAX_PLY) {
                        ctx.killers[ply][1] = ctx.killers[ply][0];
                        ctx.killers[ply][0] = m;
                    }
                    break;
                }
            }
        }

        if (legalCount == 0) {
            return inChk ? (-MATE_SCORE + ply) : 0;
        }

        int storeScore = bestScore;
        if (storeScore > MATE_THRESHOLD) storeScore += ply;
        else if (storeScore < -MATE_THRESHOLD) storeScore -= ply;

        tte.key = key;
        tte.depth = static_cast<int8_t>(depth);
        tte.score = static_cast<int16_t>(std::clamp(storeScore, -INF_SCORE, INF_SCORE));
        tte.bestMove = bestMove;
        if (bestScore <= origAlpha) tte.flag = TTFlag::Upper;
        else if (bestScore >= beta) tte.flag = TTFlag::Lower;
        else tte.flag = TTFlag::Exact;

        return bestScore;
    };

    uint32_t bestMoveOverall = 0;
    int bestScoreOverall = 0;
    int completedDepth = 0;

    int targetDepth = std::clamp(maxDepth, 1, 10);
    for (int d = 1; d <= targetDepth; ++d) {
        int score = negamax(negamax, d, -INF_SCORE, INF_SCORE, 0);
        if (ctx.timeUp && d > 1) break;
        const TTEntry& rootEntry = tt_[ctx.board.hash & ttMask];
        if (rootEntry.key == ctx.board.hash && rootEntry.bestMove != 0) {
            bestMoveOverall = rootEntry.bestMove;
            bestScoreOverall = score;
            completedDepth = d;
        }
        if (std::abs(score) > MATE_THRESHOLD) break;
    }

    if (bestMoveOverall == 0) {
        res.bestMoveUci = legal.front();
        res.scoreCpWhitePov = engine.materialBalanceCp();
        res.depthReached = 1;
        res.nodesSearched = ctx.nodes;
        res.valid = true;
        return res;
    }

    res.bestMoveUci = moveToUciString(bestMoveOverall);
    int whitePovScore = (engine.turn() == Color::White) ? bestScoreOverall : -bestScoreOverall;
    if (std::abs(whitePovScore) > MATE_THRESHOLD) {
        int pliesToMate = MATE_SCORE - std::abs(whitePovScore);
        int movesToMate = std::max(1, (pliesToMate + 1) / 2);
        res.isMate = true;
        res.mateIn = (whitePovScore > 0) ? movesToMate : -movesToMate;
        res.scoreCpWhitePov = (whitePovScore > 0) ? 10000 : -10000;
    } else {
        res.isMate = false;
        res.mateIn = 0;
        res.scoreCpWhitePov = whitePovScore;
    }
    res.depthReached = completedDepth;
    res.nodesSearched = ctx.nodes;
    res.valid = true;

    if (computeReply && !res.bestMoveUci.empty()) {
        ChessEngine afterBest = engine;
        if (afterBest.makeMove(res.bestMoveUci) && afterBest.gameStatus() == GameStatus::Ongoing) {
            SearchResult reply = analyze(afterBest, std::max(2, maxDepth - 1), std::max(45, timeLimitMs / 2), false, false);
            if (reply.valid) res.predictedReplyUci = reply.bestMoveUci;
        }
    }

    if (computeSecondBest && legal.size() >= 2) {
        // Compute second-best root move score for Chess.com-style Great (!) single-move gap detection
        int best2MoverPov = -INF_SCORE;
        bool best2Mate = false;
        int best2MateInW = 0;
        int best2CpW = 0;
        bool found2 = false;
        int subDepth = std::max(2, maxDepth - 2);
        int perMoveMs = std::max(12, timeLimitMs / static_cast<int>(std::min<size_t>(legal.size(), 10)));
        bool whiteToMove = (engine.turn() == Color::White);

        for (const auto& u : legal) {
            if (u == res.bestMoveUci) continue;
            ChessEngine child = engine;
            if (!child.makeMove(u)) continue;
            SearchResult sub = analyze(child, subDepth, perMoveMs, false, false);
            if (!sub.valid) continue;
            int moverCp = whiteToMove ? sub.scoreCpWhitePov : -sub.scoreCpWhitePov;
            if (!found2 || moverCp > best2MoverPov) {
                found2 = true;
                best2MoverPov = moverCp;
                best2CpW = sub.scoreCpWhitePov;
                best2Mate = sub.isMate;
                best2MateInW = sub.mateIn;
            }
        }
        if (found2) {
            res.hasSecondBest = true;
            res.secondBestCpWhitePov = best2CpW;
            res.secondBestIsMate = best2Mate;
            res.secondBestMateIn = best2MateInW;
        }
    }
    return res;
}

std::vector<ThreatInfo> SearchEngine::detectThreats(const ChessEngine& engine, Color victimColor) {
    std::vector<ThreatInfo> threats;
    Color attackerColor = (victimColor == Color::White) ? Color::Black : Color::White;

    auto pieceName = [](PieceType t) -> std::string {
        switch (t) {
            case PieceType::Pawn:   return "Pawn";
            case PieceType::Knight: return "Knight";
            case PieceType::Bishop: return "Bishop";
            case PieceType::Rook:   return "Rook";
            case PieceType::Queen:  return "Queen";
            case PieceType::King:   return "King";
            default:                return "Piece";
        }
    };
    auto sqName = [](int r, int c) -> std::string {
        std::string s;
        s.push_back(static_cast<char>('a' + c));
        s.push_back(static_cast<char>('8' - r));
        return s;
    };

    // Build a temporary board where attacker is to move to find exact legal captures
    ChessEngine probe = engine;
    if (probe.turn() != attackerColor) {
        std::string fen = probe.toFen();
        auto sp = fen.find(' ');
        if (sp != std::string::npos && sp + 1 < fen.size()) {
            fen[sp + 1] = (attackerColor == Color::White) ? 'w' : 'b';
            probe.loadFen(fen);
        }
    }

    auto oppMoves = probe.allLegalMoves();
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            Piece victim = engine.pieceAt(r, c);
            if (victim.empty() || victim.color != victimColor || victim.type == PieceType::King) continue;

            int victimVal = ChessEngine::pieceValueCp(victim.type);
            bool defended = engine.isSquareAttacked(r, c, victimColor);

            int bestAttackerVal = 10000;
            int arBest = -1, acBest = -1;
            PieceType atkType = PieceType::None;

            for (const auto& m : oppMoves) {
                int r1 = 0, c1 = 0, r2 = 0, c2 = 0;
                ChessEngine::parseSquare(m.substr(0, 2), r1, c1);
                ChessEngine::parseSquare(m.substr(2, 2), r2, c2);
                if (r2 == r && c2 == c) {
                    Piece atk = engine.pieceAt(r1, c1);
                    int av = ChessEngine::pieceValueCp(atk.type);
                    if (av < bestAttackerVal) {
                        bestAttackerVal = av;
                        arBest = r1; acBest = c1;
                        atkType = atk.type;
                    }
                }
            }

            if (arBest >= 0) {
                int risk = defended ? (victimVal - bestAttackerVal) : victimVal;
                if (risk >= 100) {
                    ThreatInfo info;
                    info.attackerRow = arBest;
                    info.attackerCol = acBest;
                    info.victimRow = r;
                    info.victimCol = c;
                    info.materialAtRiskCp = risk;
                    std::string sideStr = (attackerColor == Color::White) ? "White's " : "Black's ";
                    info.description = sideStr + pieceName(atkType) + " on " + sqName(arBest, acBest) +
                                       " can capture your " + pieceName(victim.type) + " on " + sqName(r, c) + "!";
                    threats.push_back(std::move(info));
                }
            }
        }
    }

    std::sort(threats.begin(), threats.end(), [](const ThreatInfo& a, const ThreatInfo& b) {
        return a.materialAtRiskCp > b.materialAtRiskCp;
    });
    return threats;
}

bool SearchEngine::isMoveUnsafe(const ChessEngine& engine, const std::string& uci) {
    if (!engine.isValidUci(uci)) return false;
    int r1 = 0, c1 = 0, r2 = 0, c2 = 0;
    ChessEngine::parseSquare(uci.substr(0, 2), r1, c1);
    ChessEngine::parseSquare(uci.substr(2, 2), r2, c2);

    Color mover = engine.turn();
    Piece captured = engine.pieceAt(r2, c2);
    int capVal = captured.empty() ? 0 : ChessEngine::pieceValueCp(captured.type);

    ChessEngine next = engine;
    if (!next.makeMove(uci)) return false;
    if (next.gameStatus() != GameStatus::Ongoing) return false;

    Piece landed = next.pieceAt(r2, c2);
    int landedVal = ChessEngine::pieceValueCp(landed.type);

    // Check if opponent can legally capture our moved piece profitably
    auto oppMoves = next.allLegalMoves();
    bool defended = next.isSquareAttacked(r2, c2, mover);
    for (const auto& om : oppMoves) {
        int or1 = 0, oc1 = 0, or2 = 0, oc2 = 0;
        ChessEngine::parseSquare(om.substr(0, 2), or1, oc1);
        ChessEngine::parseSquare(om.substr(2, 2), or2, oc2);
        if (or2 == r2 && oc2 == c2) {
            Piece atk = next.pieceAt(or1, oc1);
            int atkVal = ChessEngine::pieceValueCp(atk.type);
            int netLoss = defended ? (landedVal - atkVal - capVal) : (landedVal - capVal);
            if (netLoss >= 100) return true;
        }
    }
    return false;
}

SearchResult SearchEngine::findBotMove(const ChessEngine& engine, int level) {
    level = std::clamp(level, 1, 10);
    auto legal = engine.allLegalMoves();
    if (legal.empty()) return SearchResult{};

    // Calibrated depth & time budget by level (1..10)
    static constexpr int DEPTH_BY_LVL[10] = { 1, 2, 2, 3, 3, 4, 4, 5, 5, 6 };
    static constexpr int TIME_BY_LVL[10]  = { 40, 60, 90, 120, 160, 200, 250, 320, 400, 520 };
    static constexpr int NOISE_BY_LVL[10] = { 180, 110, 65, 35, 18, 8, 0, 0, 0, 0 };

    int depth = DEPTH_BY_LVL[level - 1];
    int timeMs = TIME_BY_LVL[level - 1];
    int noiseCp = NOISE_BY_LVL[level - 1];

    if (noiseCp == 0) {
        return analyze(engine, depth, timeMs);
    }

    // For levels 1..6, evaluate top root candidates with controlled noise so beginners have fun
    static thread_local std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<int> dist(-noiseCp, noiseCp);

    SearchResult bestRes = analyze(engine, depth, timeMs);
    if (legal.size() == 1 || bestRes.isMate) return bestRes;

    std::string chosenMove = bestRes.bestMoveUci;
    int bestNoisyScore = -INF_SCORE;
    int perMoveTime = std::max(10, timeMs / static_cast<int>(std::min<size_t>(legal.size(), 12)));

    // Score each legal move with shallow search + controlled noise
    for (const auto& u : legal) {
        ChessEngine copy = engine;
        if (!copy.makeMove(u)) continue;
        SearchResult child = analyze(copy, std::max(1, depth - 1), perMoveTime);
        int moverScore = (engine.turn() == Color::White) ? child.scoreCpWhitePov : -child.scoreCpWhitePov;
        int noisy = moverScore + dist(rng);
        if (noisy > bestNoisyScore) {
            bestNoisyScore = noisy;
            chosenMove = u;
        }
    }

    bestRes.bestMoveUci = chosenMove;
    return bestRes;
}
