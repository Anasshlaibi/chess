#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4458)
#endif
using std::max;
using std::min;
#include <gdiplus.h>
#ifdef _MSC_VER
#pragma warning(pop)
#endif

namespace ChessMotionGfx {

struct BoardTheme {
    const wchar_t* name;
    COLORREF lightSq;
    COLORREF darkSq;
    COLORREF lastFrom;
    COLORREF lastTo;
    COLORREF selected;
    COLORREF frameOuter;
    COLORREF frameInner;
    COLORREF trimGold;
};

inline constexpr std::array<BoardTheme, 4> kThemes = {{
    { L"Classic Caramel", RGB(243, 224, 190), RGB(162, 110, 75),  RGB(232, 206, 134), RGB(246, 222, 108), RGB(210, 166, 78),  RGB(54, 34, 22),   RGB(86, 54, 34),  RGB(212, 175, 96)  },
    { L"Emerald Club",    RGB(238, 238, 210), RGB(112, 146, 82),  RGB(214, 224, 146), RGB(246, 246, 105), RGB(186, 202, 68),  RGB(34, 52, 36),   RGB(56, 84, 54),  RGB(198, 182, 116) },
    { L"Midnight Blue",   RGB(222, 229, 236), RGB(92, 122, 156),  RGB(164, 198, 226), RGB(116, 182, 240), RGB(76, 152, 224),  RGB(24, 34, 50),   RGB(44, 62, 88),  RGB(148, 184, 220) },
    { L"Obsidian Gold",   RGB(236, 234, 228), RGB(104, 106, 118), RGB(204, 196, 156), RGB(232, 214, 116), RGB(174, 154, 214), RGB(26, 26, 32),   RGB(52, 52, 62),  RGB(218, 182, 92)  }
}};

struct PieceGlide {
    bool active = false;
    char piece = '.';
    int fromRow = 0, fromCol = 0;
    int toRow = 0, toCol = 0;
    DWORD startTick = 0;
    DWORD durationMs = 165;
};

struct MoveAnim {
    PieceGlide primary;
    PieceGlide secondary; // Castling rook
    [[nodiscard]] bool anyActive() const noexcept { return primary.active || secondary.active; }
};

struct DragState {
    bool active = false;
    int fromRow = -1, fromCol = -1;
    int x = 0, y = 0;
    char piece = '.';
};

struct CaptureParticle {
    float vx = 0.0f, vy = 0.0f;
    float radius = 4.0f;
    Gdiplus::Color color{255, 255, 210, 90};
};

struct CaptureBurst {
    bool active = false;
    int row = -1, col = -1;
    DWORD startTick = 0;
    DWORD durationMs = 300;
    std::array<CaptureParticle, 14> particles{};

    void trigger(int r, int c, COLORREF accent) {
        active = true;
        row = r; col = c;
        startTick = GetTickCount();
        constexpr float kPi = 3.14159265f;
        for (size_t i = 0; i < particles.size(); ++i) {
            float angle = (static_cast<float>(i) / static_cast<float>(particles.size())) * 2.0f * kPi + 0.14f;
            float speed = (i % 2 == 0) ? 0.56f : 0.34f;
            particles[i].vx = std::cos(angle) * speed;
            particles[i].vy = std::sin(angle) * speed;
            particles[i].radius = (i % 2 == 0) ? 5.2f : 3.4f;
            particles[i].color = Gdiplus::Color(
                245, static_cast<BYTE>(GetRValue(accent)),
                static_cast<BYTE>(GetGValue(accent)), static_cast<BYTE>(GetBValue(accent)));
        }
    }
};

struct ConfettiParticle {
    float x = 0.0f, y = 0.0f;
    float vx = 0.0f, vy = 0.0f;
    float size = 6.0f;
    Gdiplus::Color color{255, 255, 215, 0};
};

struct FireworksBurst {
    bool active = false;
    DWORD startTick = 0;
    DWORD durationMs = 1700;
    std::array<ConfettiParticle, 44> particles{};

    void trigger(float cx, float cy) {
        active = true;
        startTick = GetTickCount();
        static constexpr COLORREF palette[6] = {
            RGB(250, 204, 21), RGB(56, 189, 248), RGB(74, 222, 128),
            RGB(244, 114, 182), RGB(167, 139, 250), RGB(251, 146, 60)
        };
        constexpr float kPi = 3.14159265f;
        for (size_t i = 0; i < particles.size(); ++i) {
            float ang = (static_cast<float>(i) / static_cast<float>(particles.size())) * 2.0f * kPi;
            float spd = 110.0f + static_cast<float>((i * 53) % 190);
            particles[i].x = cx;
            particles[i].y = cy;
            particles[i].vx = std::cos(ang) * spd;
            particles[i].vy = std::sin(ang) * spd - 90.0f;
            particles[i].size = 5.0f + static_cast<float>(i % 4) * 1.5f;
            COLORREF c = palette[i % 6];
            particles[i].color = Gdiplus::Color(255, GetRValue(c), GetGValue(c), GetBValue(c));
        }
    }
};

struct ToastBanner {
    bool active = false;
    std::wstring text;
    COLORREF accent = RGB(59, 130, 246);
    DWORD startTick = 0;
    DWORD durationMs = 2400;

    void show(const std::wstring& msg, COLORREF col, DWORD durMs = 2400) {
        active = true;
        text = msg;
        accent = col;
        startTick = GetTickCount();
        durationMs = durMs;
    }
};

struct GradeBadgeAnim {
    bool active = false;
    int row = -1, col = -1;
    std::wstring symbol;
    COLORREF bgColor = RGB(129, 182, 76);
    DWORD startTick = 0;
    DWORD durationMs = 230;
};

struct UserArrow {
    int r1 = 0, c1 = 0, r2 = 0, c2 = 0;
};

struct CachedGdi {
    bool initialized = false;
    HFONT coordFont = nullptr;
    HFONT titleFont = nullptr;
    HFONT badgeFont = nullptr;
    HFONT bodyFont  = nullptr;
    HFONT smallFont = nullptr;
    HFONT clockFont = nullptr;
    HBRUSH bgBrush       = nullptr;
    HBRUSH panelBrush    = nullptr;
    HBRUSH cardBrush     = nullptr;
    HBRUSH whiteBarBrush = nullptr;
    HBRUSH blackBarBrush = nullptr;

    void init(COLORREF bgWin, COLORREF bgPanel, COLORREF bgCard) {
        if (initialized) return;
        coordFont = CreateFontW(13, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        titleFont = CreateFontW(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        badgeFont = CreateFontW(14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        bodyFont  = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        smallFont = CreateFontW(12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        clockFont = CreateFontW(19, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                CLEARTYPE_QUALITY, FIXED_PITCH, L"Consolas");
        bgBrush       = CreateSolidBrush(bgWin);
        panelBrush    = CreateSolidBrush(bgPanel);
        cardBrush     = CreateSolidBrush(bgCard);
        whiteBarBrush = CreateSolidBrush(RGB(246, 248, 252));
        blackBarBrush = CreateSolidBrush(RGB(24, 30, 44));
        initialized = true;
    }

    void destroy() {
        if (!initialized) return;
        HGDIOBJ objs[] = {
            coordFont, titleFont, badgeFont, bodyFont, smallFont, clockFont,
            bgBrush, panelBrush, cardBrush, whiteBarBrush, blackBarBrush
        };
        for (HGDIOBJ o : objs) if (o) DeleteObject(o);
        *this = CachedGdi{};
    }
};

// Rich procedural acoustic WAV sound engine (zero external assets)
class SoundFx {
public:
    enum class Cue { Move, Capture, Castle, Check, Blunder, Notify, LowTime, GameOver };
    bool muted = false;

    SoundFx() {
        wavMove_     = synthWoodThock(195.0, 88.0, 85, 0.72);
        wavCapture_  = synthCaptureClack(155.0, 62.0, 125, 0.85);
        wavCastle_   = synthDoubleThock(215.0, 96.0, 165, 0.75);
        wavCheck_    = synthCheckChime(660.0, 987.77, 210, 0.65);
        wavBlunder_  = synthTone(240.0, 165.0, 190, 0.55);
        wavNotify_   = synthCheckChime(523.25, 783.99, 130, 0.48);
        wavLowTime_  = synthWoodThock(880.0, 620.0, 48, 0.50);
        wavGameOver_ = synthFanfare({523.25, 659.25, 783.99, 1046.50}, 480, 0.65);
    }

    void play(Cue c) const {
        if (muted) return;
        const std::vector<uint8_t>* buf = nullptr;
        switch (c) {
            case Cue::Move:     buf = &wavMove_; break;
            case Cue::Capture:  buf = &wavCapture_; break;
            case Cue::Castle:   buf = &wavCastle_; break;
            case Cue::Check:    buf = &wavCheck_; break;
            case Cue::Blunder:  buf = &wavBlunder_; break;
            case Cue::Notify:   buf = &wavNotify_; break;
            case Cue::LowTime:  buf = &wavLowTime_; break;
            case Cue::GameOver: buf = &wavGameOver_; break;
        }
        if (buf && !buf->empty()) {
            PlaySoundW(reinterpret_cast<LPCWSTR>(buf->data()), nullptr,
                       SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
        }
    }

private:
    std::vector<uint8_t> wavMove_, wavCapture_, wavCastle_, wavCheck_;
    std::vector<uint8_t> wavBlunder_, wavNotify_, wavLowTime_, wavGameOver_;

    static std::vector<uint8_t> buildWav(const std::vector<int16_t>& pcm, uint32_t sr) {
        uint32_t dataBytes = static_cast<uint32_t>(pcm.size() * sizeof(int16_t));
        std::vector<uint8_t> out(44 + dataBytes);
        auto put32 = [&](size_t off, uint32_t v) {
            out[off] = static_cast<uint8_t>(v & 0xFF);
            out[off + 1] = static_cast<uint8_t>((v >> 8) & 0xFF);
            out[off + 2] = static_cast<uint8_t>((v >> 16) & 0xFF);
            out[off + 3] = static_cast<uint8_t>((v >> 24) & 0xFF);
        };
        auto put16 = [&](size_t off, uint16_t v) {
            out[off] = static_cast<uint8_t>(v & 0xFF);
            out[off + 1] = static_cast<uint8_t>((v >> 8) & 0xFF);
        };
        std::copy_n("RIFF", 4, out.begin());
        put32(4, 36 + dataBytes);
        std::copy_n("WAVEfmt ", 8, out.begin() + 8);
        put32(16, 16); put16(20, 1); put16(22, 1);
        put32(24, sr); put32(28, sr * 2); put16(32, 2); put16(34, 16);
        std::copy_n("data", 4, out.begin() + 36);
        put32(40, dataBytes);
        if (dataBytes > 0) {
            const auto* src = reinterpret_cast<const uint8_t*>(pcm.data());
            std::copy(src, src + dataBytes, out.begin() + 44);
        }
        return out;
    }

    static std::vector<uint8_t> synthWoodThock(double fStart, double fEnd, int ms, double vol) {
        constexpr uint32_t sr = 22050;
        size_t n = static_cast<size_t>((sr * ms) / 1000);
        std::vector<int16_t> pcm(n);
        constexpr double kTwoPi = 6.28318530718;
        double ph1 = 0.0, ph2 = 0.0;
        for (size_t i = 0; i < n; ++i) {
            double t = static_cast<double>(i) / static_cast<double>(n);
            double env = std::min(1.0, t * 45.0) * std::exp(-t * 6.0);
            double f = fStart + (fEnd - fStart) * std::pow(t, 0.55);
            ph1 += kTwoPi * f / sr;
            ph2 += kTwoPi * (f * 2.75) / sr;
            double s = (std::sin(ph1) * 0.72 + std::sin(ph2) * 0.28 * std::exp(-t * 10.0)) * env * vol;
            pcm[i] = static_cast<int16_t>(std::clamp(s, -1.0, 1.0) * 32000.0);
        }
        return buildWav(pcm, sr);
    }

    static std::vector<uint8_t> synthCaptureClack(double fStart, double fEnd, int ms, double vol) {
        constexpr uint32_t sr = 22050;
        size_t n = static_cast<size_t>((sr * ms) / 1000);
        std::vector<int16_t> pcm(n);
        constexpr double kTwoPi = 6.28318530718;
        double ph = 0.0;
        uint32_t rng = 0x1234567U;
        for (size_t i = 0; i < n; ++i) {
            rng = rng * 1664525U + 1013904223U;
            double noise = (static_cast<double>((rng >> 16) & 0xFFFF) / 32768.0) - 1.0;
            double t = static_cast<double>(i) / static_cast<double>(n);
            double env = std::exp(-t * 5.2);
            double f = fStart + (fEnd - fStart) * t;
            ph += kTwoPi * f / sr;
            double click = noise * std::exp(-t * 28.0) * 0.45;
            double body = (std::sin(ph) * 0.75 + std::sin(ph * 2.4) * 0.25) * env;
            pcm[i] = static_cast<int16_t>(std::clamp((body + click) * vol, -1.0, 1.0) * 32000.0);
        }
        return buildWav(pcm, sr);
    }

    static std::vector<uint8_t> synthDoubleThock(double fStart, double fEnd, int ms, double vol) {
        constexpr uint32_t sr = 22050;
        size_t n = static_cast<size_t>((sr * ms) / 1000);
        std::vector<int16_t> pcm(n, 0);
        constexpr double kTwoPi = 6.28318530718;
        for (int pulse = 0; pulse < 2; ++pulse) {
            size_t off = pulse == 0 ? 0 : (n * 44) / 100;
            size_t len = n - off;
            double ph = 0.0;
            for (size_t i = 0; i < len; ++i) {
                double t = static_cast<double>(i) / static_cast<double>(len);
                double env = std::exp(-t * 7.0);
                double f = (fStart + pulse * 36.0) + (fEnd - fStart) * t;
                ph += kTwoPi * f / sr;
                int v = static_cast<int>(pcm[off + i]) + static_cast<int>(std::sin(ph) * env * vol * 31000.0);
                pcm[off + i] = static_cast<int16_t>(std::clamp(v, -32000, 32000));
            }
        }
        return buildWav(pcm, sr);
    }

    static std::vector<uint8_t> synthCheckChime(double f1, double f2, int ms, double vol) {
        constexpr uint32_t sr = 22050;
        size_t n = static_cast<size_t>((sr * ms) / 1000);
        std::vector<int16_t> pcm(n);
        constexpr double kTwoPi = 6.28318530718;
        double ph = 0.0;
        for (size_t i = 0; i < n; ++i) {
            double t = static_cast<double>(i) / static_cast<double>(n);
            double env = std::min(1.0, t * 25.0) * std::exp(-t * 3.2);
            double f = (t < 0.40) ? f1 : f2;
            ph += kTwoPi * f / sr;
            double s = (std::sin(ph) * 0.78 + std::sin(ph * 2.0) * 0.22) * env * vol;
            pcm[i] = static_cast<int16_t>(std::clamp(s, -1.0, 1.0) * 32000.0);
        }
        return buildWav(pcm, sr);
    }

    static std::vector<uint8_t> synthTone(double f1, double f2, int ms, double vol) {
        constexpr uint32_t sr = 22050;
        size_t n = static_cast<size_t>((sr * ms) / 1000);
        std::vector<int16_t> pcm(n);
        constexpr double kTwoPi = 6.28318530718;
        double ph = 0.0;
        for (size_t i = 0; i < n; ++i) {
            double t = static_cast<double>(i) / static_cast<double>(n);
            double env = std::sin(t * 3.14159265) * std::exp(-t * 2.0);
            double f = f1 + (f2 - f1) * t;
            ph += kTwoPi * f / sr;
            pcm[i] = static_cast<int16_t>(std::clamp(std::sin(ph) * env * vol, -1.0, 1.0) * 32000.0);
        }
        return buildWav(pcm, sr);
    }

    static std::vector<uint8_t> synthFanfare(std::initializer_list<double> freqs, int ms, double vol) {
        constexpr uint32_t sr = 22050;
        size_t n = static_cast<size_t>((sr * ms) / 1000);
        std::vector<int16_t> pcm(n);
        constexpr double kTwoPi = 6.28318530718;
        std::vector<double> fv(freqs.begin(), freqs.end());
        for (size_t i = 0; i < n; ++i) {
            double t = static_cast<double>(i) / static_cast<double>(n);
            double sum = 0.0;
            for (size_t k = 0; k < fv.size(); ++k) {
                double noteStart = static_cast<double>(k) * 0.14;
                if (t < noteStart) continue;
                double lt = (t - noteStart) / (1.0 - noteStart);
                double env = std::min(1.0, lt * 30.0) * std::exp(-lt * 2.8);
                sum += std::sin(kTwoPi * fv[k] * (static_cast<double>(i) / sr)) * env;
            }
            sum /= static_cast<double>(fv.size());
            pcm[i] = static_cast<int16_t>(std::clamp(sum * vol * 1.4, -1.0, 1.0) * 32000.0);
        }
        return buildWav(pcm, sr);
    }
};

inline bool isWhitePiece(char p) noexcept { return p >= 'A' && p <= 'Z'; }

inline float easeOutQuint(float t) noexcept {
    t = std::clamp(t, 0.0f, 1.0f);
    float inv = 1.0f - t;
    return 1.0f - inv * inv * inv * inv * inv;
}

inline float easeOutBack(float t) noexcept {
    t = std::clamp(t, 0.0f, 1.0f);
    constexpr float c1 = 1.70158f;
    constexpr float c3 = c1 + 1.0f;
    float u = t - 1.0f;
    return 1.0f + c3 * u * u * u + c1 * u * u;
}

inline wchar_t unicodeChessGlyph(char p) noexcept {
    switch (p) {
        case 'K': return L'\u2654';
        case 'Q': return L'\u2655';
        case 'R': return L'\u2656';
        case 'B': return L'\u2657';
        case 'N': return L'\u2658';
        case 'P': return L'\u2659';
        case 'k': return L'\u265A';
        case 'q': return L'\u265B';
        case 'r': return L'\u265C';
        case 'b': return L'\u265D';
        case 'n': return L'\u265E';
        case 'p': return L'\u265F';
        default:  return L' ';
    }
}

inline void fillRoundedRect(Gdiplus::Graphics& g, float x, float y, float w, float h, float r,
                            Gdiplus::Color fillCol, Gdiplus::Color borderCol, float borderW = 1.0f) {
    Gdiplus::GraphicsPath path;
    float d = std::min(r * 2.0f, std::min(w, h));
    path.AddArc(x, y, d, d, 180.0f, 90.0f);
    path.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
    path.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    path.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();

    Gdiplus::SolidBrush br(fillCol);
    g.FillPath(&br, &path);
    if (borderW > 0.0f) {
        Gdiplus::Pen pen(borderCol, borderW);
        g.DrawPath(&pen, &path);
    }
}

// 3D Beveled Tabletop Frame around the chessboard
inline void draw3DBoardFrame(Gdiplus::Graphics& g, float boardX, float boardY, float boardSize,
                             const BoardTheme& th) {
    float padFrame = 12.0f;
    float fx = boardX - padFrame;
    float fy = boardY - padFrame;
    float fw = boardSize + padFrame * 2.0f;
    float fh = boardSize + padFrame * 2.0f;

    // Soft elevated drop shadow beneath tabletop
    for (int i = 4; i >= 1; --i) {
        float off = static_cast<float>(i) * 3.0f;
        fillRoundedRect(g, fx + off * 0.5f, fy + off, fw, fh, 12.0f,
                        Gdiplus::Color(28, 0, 0, 0), Gdiplus::Color(0, 0, 0, 0), 0.0f);
    }

    // Outer 3D beveled mahogany/obsidian frame
    Gdiplus::LinearGradientBrush frameGrad(
        Gdiplus::PointF(fx, fy), Gdiplus::PointF(fx + fw, fy + fh),
        Gdiplus::Color(255, GetRValue(th.frameInner), GetGValue(th.frameInner), GetBValue(th.frameInner)),
        Gdiplus::Color(255, GetRValue(th.frameOuter), GetGValue(th.frameOuter), GetBValue(th.frameOuter)));
    Gdiplus::GraphicsPath fp;
    float d = 18.0f;
    fp.AddArc(fx, fy, d, d, 180.0f, 90.0f);
    fp.AddArc(fx + fw - d, fy, d, d, 270.0f, 90.0f);
    fp.AddArc(fx + fw - d, fy + fh - d, d, d, 0.0f, 90.0f);
    fp.AddArc(fx, fy + fh - d, d, d, 90.0f, 90.0f);
    fp.CloseFigure();
    g.FillPath(&frameGrad, &fp);

    // Top-left specular bevel edge
    Gdiplus::Pen rimLight(Gdiplus::Color(70, 255, 245, 225), 1.6f);
    g.DrawPath(&rimLight, &fp);

    // Inner gold/brass inlaid trim right around the playing field
    Gdiplus::Pen trimPen(Gdiplus::Color(210, GetRValue(th.trimGold), GetGValue(th.trimGold), GetBValue(th.trimGold)), 1.8f);
    g.DrawRectangle(&trimPen, boardX - 2.0f, boardY - 2.0f, boardSize + 4.0f, boardSize + 4.0f);
}

// Bold, chunky, glossy vector chess piece renderer matching the reference board artwork
inline void drawNeoPiece(Gdiplus::Graphics& g, Gdiplus::RectF rect, char p, float lift = 0.0f) {
    bool white = isWhitePiece(p);
    char kind = static_cast<char>(std::tolower(static_cast<unsigned char>(p)));

    // Reference palette: warm glossy ivory vs deep slate-charcoal with bold dark outline
    Gdiplus::Color topFill    = white ? Gdiplus::Color(255, 248, 246, 238) : Gdiplus::Color(255, 68, 74, 86);
    Gdiplus::Color midFill    = white ? Gdiplus::Color(255, 235, 231, 218) : Gdiplus::Color(255, 44, 48, 56);
    Gdiplus::Color bottomFill = white ? Gdiplus::Color(255, 206, 200, 184) : Gdiplus::Color(255, 26, 29, 36);
    Gdiplus::Color strokeCol  = white ? Gdiplus::Color(255, 38, 36, 36)    : Gdiplus::Color(255, 16, 18, 22);
    Gdiplus::Color specHi     = white ? Gdiplus::Color(225, 255, 255, 255) : Gdiplus::Color(150, 158, 168, 186);

    Gdiplus::LinearGradientBrush bodyGrad(
        Gdiplus::PointF(-36.0f, -44.0f), Gdiplus::PointF(34.0f, 38.0f), topFill, bottomFill);
    Gdiplus::Color blendCols[3] = { topFill, midFill, bottomFill };
    Gdiplus::REAL blendPos[3]   = { 0.0f, 0.55f, 1.0f };
    bodyGrad.SetInterpolationColors(blendCols, blendPos, 3);

    // Signature chunky dark outline (~7.5 units in 100x100 piece space)
    Gdiplus::Pen pen(strokeCol, 7.6f);
    pen.SetLineJoin(Gdiplus::LineJoinRound);
    pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
    Gdiplus::Pen hiPen(specHi, 3.0f);
    hiPen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);

    Gdiplus::GraphicsState st = g.Save();
    float scaleBoost = 1.0f + lift * 0.13f;
    float liftY = -lift * rect.Height * 0.12f;
    g.TranslateTransform(rect.X + rect.Width * 0.5f, rect.Y + rect.Height * 0.5f);
    Gdiplus::REAL s = rect.Width / 100.0f;
    g.ScaleTransform(s, s);

    // Soft grounded shadow beneath base
    BYTE shAlpha = static_cast<BYTE>(std::clamp(68.0f - lift * 22.0f, 22.0f, 72.0f));
    float shDx = 3.5f + lift * 7.0f;
    float shDy = 33.0f + lift * 7.0f;
    Gdiplus::SolidBrush shBr(Gdiplus::Color(shAlpha, 0, 0, 0));
    g.FillEllipse(&shBr, -34.0f + shDx, shDy, 68.0f, 11.0f + lift * 3.0f);

    g.TranslateTransform(0.0f, liftY / std::max(0.01f, s));
    g.ScaleTransform(scaleBoost, scaleBoost);

    if (kind == 'p') {
        // Plump Pawn: rounded head + subtle neck collar + wide curved skirt
        Gdiplus::GraphicsPath path;
        path.AddBezier(-31.0f, 34.0f, -31.0f, 18.0f, -22.0f, 5.0f, -14.0f, -2.0f);
        path.AddBezier(-22.0f, -9.0f, -23.0f, -28.0f, -10.0f, -36.0f, 1.0f, -36.0f);
        path.AddBezier(13.0f, -36.0f, 24.0f, -26.0f, 22.0f, -9.0f, 14.0f, -2.0f);
        path.AddBezier(22.0f, 5.0f, 31.0f, 18.0f, 31.0f, 34.0f, 31.0f, 34.0f);
        path.AddBezier(16.0f, 39.0f, -16.0f, 39.0f, -31.0f, 34.0f, -31.0f, 34.0f);
        path.CloseFigure();
        g.FillPath(&bodyGrad, &path); g.DrawPath(&pen, &path);
        // Subtle collar line & glossy top-left dot
        Gdiplus::Pen collarPen(white ? Gdiplus::Color(150, 170, 164, 150) : Gdiplus::Color(160, 140, 150, 168), 2.4f);
        g.DrawLine(&collarPen, -12.0f, -2.0f, 12.0f, -2.0f);
        g.DrawArc(&hiPen, -13.0f, -29.0f, 14.0f, 14.0f, 195.0f, 75.0f);
    } else if (kind == 'r') {
        // Chunky 3-battlement castle Rook
        Gdiplus::GraphicsPath path;
        path.AddLine(-31.0f, 34.0f, -27.0f, 23.0f);
        path.AddLine(-27.0f, 23.0f, -23.0f, -12.0f);
        path.AddLine(-23.0f, -12.0f, -29.0f, -16.0f);
        path.AddLine(-29.0f, -34.0f, -15.0f, -34.0f);
        path.AddLine(-15.0f, -24.0f, -7.0f, -24.0f);
        path.AddLine(-7.0f, -34.0f, 7.0f, -34.0f);
        path.AddLine(7.0f, -24.0f, 15.0f, -24.0f);
        path.AddLine(15.0f, -34.0f, 29.0f, -34.0f);
        path.AddLine(29.0f, -16.0f, 23.0f, -12.0f);
        path.AddLine(23.0f, -12.0f, 27.0f, 23.0f);
        path.AddLine(27.0f, 23.0f, 31.0f, 34.0f);
        path.AddBezier(16.0f, 39.0f, -16.0f, 39.0f, -31.0f, 34.0f, -31.0f, 34.0f);
        path.CloseFigure();
        g.FillPath(&bodyGrad, &path); g.DrawPath(&pen, &path);
        Gdiplus::Pen rimPen(white ? Gdiplus::Color(145, 168, 160, 144) : Gdiplus::Color(145, 130, 140, 158), 2.4f);
        g.DrawLine(&rimPen, -20.0f, -13.0f, 20.0f, -13.0f);
        g.DrawLine(&hiPen, -16.0f, -6.0f, -18.0f, 22.0f);
    } else if (kind == 'n') {
        // Bold left-facing Knight with pointed ear, crisp eye dot, sweeping mane
        Gdiplus::GraphicsPath path;
        path.AddBezier(-29.0f, 34.0f, -27.0f, 18.0f, -18.0f, 6.0f, -11.0f, 0.0f);
        path.AddBezier(-18.0f, 3.0f, -26.0f, 6.0f, -33.0f, 2.0f, -35.0f, -6.0f);
        path.AddBezier(-37.0f, -15.0f, -28.0f, -26.0f, -14.0f, -31.0f, -7.0f, -33.0f);
        path.AddLine(-7.0f, -41.0f, 5.0f, -33.0f);
        path.AddBezier(22.0f, -30.0f, 33.0f, -14.0f, 32.0f, 12.0f, 30.0f, 34.0f);
        path.AddBezier(15.0f, 39.0f, -15.0f, 39.0f, -29.0f, 34.0f, -29.0f, 34.0f);
        path.CloseFigure();
        g.FillPath(&bodyGrad, &path); g.DrawPath(&pen, &path);
        Gdiplus::SolidBrush eyeBr(white ? strokeCol : Gdiplus::Color(220, 175, 185, 202));
        g.FillEllipse(&eyeBr, -19.0f, -21.0f, 6.5f, 6.5f);
        g.DrawArc(&hiPen, -24.0f, -24.0f, 26.0f, 22.0f, 200.0f, 75.0f);
    } else if (kind == 'b') {
        // Notched-mitre Bishop with round finial ball on top
        Gdiplus::GraphicsPath path;
        path.AddBezier(-29.0f, 34.0f, -33.0f, 14.0f, -29.0f, -10.0f, -12.0f, -28.0f);
        path.AddBezier(-5.0f, -34.0f, 2.0f, -37.0f, 8.0f, -31.0f, 6.0f, -24.0f);
        path.AddBezier(0.0f, -13.0f, -6.0f, -3.0f, 0.0f, 7.0f, 8.0f, 7.0f);
        path.AddBezier(16.0f, 7.0f, 20.0f, -3.0f, 18.0f, -14.0f, 18.0f, -19.0f);
        path.AddBezier(29.0f, -4.0f, 32.0f, 16.0f, 29.0f, 34.0f, 29.0f, 34.0f);
        path.AddBezier(15.0f, 39.0f, -15.0f, 39.0f, -29.0f, 34.0f, -29.0f, 34.0f);
        path.CloseFigure();
        g.FillPath(&bodyGrad, &path); g.DrawPath(&pen, &path);
        g.FillEllipse(&bodyGrad, -6.0f, -45.0f, 13.0f, 13.0f);
        g.DrawEllipse(&pen, -6.0f, -45.0f, 13.0f, 13.0f);
        g.DrawArc(&hiPen, -20.0f, -20.0f, 20.0f, 34.0f, 165.0f, 75.0f);
    } else if (kind == 'q') {
        // 3-pointed Queen crown with 3 bold pearls
        Gdiplus::GraphicsPath path;
        path.AddBezier(-28.0f, 34.0f, -33.0f, 14.0f, -35.0f, -2.0f, -36.0f, -16.0f);
        path.AddLine(-36.0f, -16.0f, -16.0f, 4.0f);
        path.AddLine(-16.0f, 4.0f, 0.0f, -24.0f);
        path.AddLine(0.0f, -24.0f, 16.0f, 4.0f);
        path.AddLine(16.0f, 4.0f, 36.0f, -16.0f);
        path.AddBezier(35.0f, -2.0f, 33.0f, 14.0f, 28.0f, 34.0f, 28.0f, 34.0f);
        path.AddBezier(15.0f, 39.0f, -15.0f, 39.0f, -28.0f, 34.0f, -28.0f, 34.0f);
        path.CloseFigure();
        g.FillPath(&bodyGrad, &path); g.DrawPath(&pen, &path);
        const Gdiplus::REAL bx[3] = {-36.0f, 0.0f, 36.0f};
        const Gdiplus::REAL by[3] = {-20.0f, -30.0f, -20.0f};
        for (int i = 0; i < 3; ++i) {
            g.FillEllipse(&bodyGrad, bx[i] - 7.0f, by[i] - 7.0f, 14.0f, 14.0f);
            g.DrawEllipse(&pen, bx[i] - 7.0f, by[i] - 7.0f, 14.0f, 14.0f);
        }
        g.DrawArc(&hiPen, -22.0f, 6.0f, 18.0f, 22.0f, 175.0f, 75.0f);
    } else if (kind == 'k') {
        // Bold cross-topped 2-lobe regal King
        Gdiplus::GraphicsPath cross;
        Gdiplus::PointF cpts[] = {
            Gdiplus::PointF(-6.0f, -20.0f), Gdiplus::PointF(-6.0f, -30.0f), Gdiplus::PointF(-15.0f, -30.0f),
            Gdiplus::PointF(-15.0f, -40.0f), Gdiplus::PointF(-6.0f, -40.0f), Gdiplus::PointF(-6.0f, -47.0f),
            Gdiplus::PointF(6.0f, -47.0f), Gdiplus::PointF(6.0f, -40.0f), Gdiplus::PointF(15.0f, -40.0f),
            Gdiplus::PointF(15.0f, -30.0f), Gdiplus::PointF(6.0f, -30.0f), Gdiplus::PointF(6.0f, -20.0f)
        };
        cross.AddPolygon(cpts, 12);
        g.FillPath(&bodyGrad, &cross); g.DrawPath(&pen, &cross);

        Gdiplus::GraphicsPath path;
        path.AddBezier(-28.0f, 34.0f, -36.0f, 16.0f, -42.0f, 0.0f, -37.0f, -15.0f);
        path.AddBezier(-32.0f, -25.0f, -12.0f, -25.0f, 0.0f, -11.0f, 0.0f, -11.0f);
        path.AddBezier(0.0f, -11.0f, 12.0f, -25.0f, 32.0f, -25.0f, 37.0f, -15.0f);
        path.AddBezier(42.0f, 0.0f, 36.0f, 16.0f, 28.0f, 34.0f, 28.0f, 34.0f);
        path.AddBezier(15.0f, 39.0f, -15.0f, 39.0f, -28.0f, 34.0f, -28.0f, 34.0f);
        path.CloseFigure();
        g.FillPath(&bodyGrad, &path); g.DrawPath(&pen, &path);
        g.DrawArc(&hiPen, -29.0f, -15.0f, 20.0f, 26.0f, 165.0f, 80.0f);
    }
    g.Restore(st);
}

inline void drawSymbolPiece(Gdiplus::Graphics& g, Gdiplus::RectF rect, char p, float lift = 0.0f) {
    bool white = isWhitePiece(p);
    rect.Y -= lift * rect.Height * 0.10f;

    Gdiplus::SolidBrush sh(Gdiplus::Color(58, 0, 0, 0));
    g.FillEllipse(&sh, rect.X + rect.Width * 0.22f, rect.Y + rect.Height * 0.82f,
                  rect.Width * 0.58f, rect.Height * 0.13f);

    Gdiplus::FontFamily primary(L"Segoe UI Symbol");
    Gdiplus::FontFamily fallback(L"DejaVu Sans");
    const Gdiplus::FontFamily* ff =
        (primary.GetLastStatus() == Gdiplus::Ok && primary.IsAvailable()) ? &primary : &fallback;

    Gdiplus::StringFormat sf;
    sf.SetAlignment(Gdiplus::StringAlignmentCenter);
    sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    wchar_t glyph[2] = { unicodeChessGlyph(p), 0 };
    Gdiplus::GraphicsPath path;
    path.AddString(glyph, 1, ff, Gdiplus::FontStyleRegular, rect.Height * 0.84f, rect, &sf);

    if (white) {
        Gdiplus::Pen haloPen(Gdiplus::Color(235, 24, 28, 34), std::max(2.2f, rect.Width * 0.045f));
        haloPen.SetLineJoin(Gdiplus::LineJoinRound);
        g.DrawPath(&haloPen, &path);
        Gdiplus::SolidBrush fill(Gdiplus::Color(255, 252, 252, 250));
        g.FillPath(&fill, &path);
    } else {
        Gdiplus::Pen haloPen(Gdiplus::Color(190, 232, 236, 242), std::max(1.6f, rect.Width * 0.025f));
        haloPen.SetLineJoin(Gdiplus::LineJoinRound);
        g.DrawPath(&haloPen, &path);
        Gdiplus::SolidBrush fill(Gdiplus::Color(255, 28, 32, 38));
        g.FillPath(&fill, &path);
    }
}

inline void drawMoveArrow(Gdiplus::Graphics& g,
                          float x1, float y1, float x2, float y2,
                          float sqSize, Gdiplus::Color col, bool dashed = false) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1.0f) return;
    float ux = dx / len;
    float uy = dy / len;

    float headLen = std::max(15.0f, sqSize * 0.30f);
    float headHalfW = std::max(9.5f, sqSize * 0.19f);
    float shaftEndX = x2 - ux * (headLen * 0.72f);
    float shaftEndY = y2 - uy * (headLen * 0.72f);

    Gdiplus::Pen shaftPen(col, std::max(5.0f, sqSize * (dashed ? 0.095f : 0.115f)));
    shaftPen.SetStartCap(Gdiplus::LineCapRound);
    shaftPen.SetEndCap(Gdiplus::LineCapFlat);
    if (dashed) {
        Gdiplus::REAL dashPattern[2] = { 2.0f, 1.4f };
        shaftPen.SetDashPattern(dashPattern, 2);
    }
    g.DrawLine(&shaftPen, x1, y1, shaftEndX, shaftEndY);

    float px = -uy, py = ux;
    Gdiplus::PointF tri[3] = {
        Gdiplus::PointF(x2, y2),
        Gdiplus::PointF(shaftEndX + px * headHalfW, shaftEndY + py * headHalfW),
        Gdiplus::PointF(shaftEndX - px * headHalfW, shaftEndY - py * headHalfW)
    };
    Gdiplus::SolidBrush headBr(col);
    g.FillPolygon(&headBr, tri, 3);
}

inline void drawCheckPulse(Gdiplus::Graphics& g, float x, float y, float sq, DWORD nowTick,
                           Gdiplus::Color baseCol = Gdiplus::Color(255, 248, 72, 72)) {
    float phase = 0.5f + 0.5f * std::sin(static_cast<float>(nowTick) * 0.009f);
    BYTE alpha = static_cast<BYTE>(115 + phase * 120);
    Gdiplus::Pen ring(Gdiplus::Color(alpha, baseCol.GetR(), baseCol.GetG(), baseCol.GetB()),
                      std::max(3.2f, sq * 0.068f));
    float inset = 3.0f + (1.0f - phase) * 3.5f;
    g.DrawEllipse(&ring, x + inset, y + inset, sq - inset * 2.0f, sq - inset * 2.0f);
}

inline void drawCaptureBurst(Gdiplus::Graphics& g, const CaptureBurst& burst,
                             float centerX, float centerY, float sq, DWORD nowTick) {
    if (!burst.active) return;
    float raw = static_cast<float>(nowTick - burst.startTick) /
                static_cast<float>(std::max<DWORD>(1, burst.durationMs));
    if (raw >= 1.0f) return;
    float eased = easeOutQuint(raw);
    float fade = 1.0f - raw;
    for (const auto& pt : burst.particles) {
        float px = centerX + pt.vx * sq * eased;
        float py = centerY + pt.vy * sq * eased;
        float r = pt.radius * (0.45f + 0.55f * fade);
        BYTE a = static_cast<BYTE>(std::clamp(fade * 240.0f, 0.0f, 240.0f));
        Gdiplus::SolidBrush br(Gdiplus::Color(a, pt.color.GetR(), pt.color.GetG(), pt.color.GetB()));
        g.FillEllipse(&br, px - r, py - r, r * 2.0f, r * 2.0f);
    }
}

inline void drawFireworks(Gdiplus::Graphics& g, const FireworksBurst& fw, DWORD nowTick) {
    if (!fw.active) return;
    float elapsed = static_cast<float>(nowTick - fw.startTick) / 1000.0f;
    float dur = static_cast<float>(fw.durationMs) / 1000.0f;
    if (elapsed >= dur) return;
    float fade = std::clamp(1.0f - (elapsed / dur), 0.0f, 1.0f);
    constexpr float gravity = 280.0f;
    for (const auto& p : fw.particles) {
        float px = p.x + p.vx * elapsed;
        float py = p.y + p.vy * elapsed + 0.5f * gravity * elapsed * elapsed;
        BYTE a = static_cast<BYTE>(fade * 245.0f);
        Gdiplus::SolidBrush br(Gdiplus::Color(a, p.color.GetR(), p.color.GetG(), p.color.GetB()));
        g.FillEllipse(&br, px - p.size * 0.5f, py - p.size * 0.5f, p.size, p.size);
    }
}

inline void drawGradeBadgeOnSquare(Gdiplus::Graphics& g, const GradeBadgeAnim& badge,
                                   float sqX, float sqY, float sq, DWORD nowTick) {
    if (!badge.active || badge.symbol.empty()) return;
    float raw = static_cast<float>(nowTick - badge.startTick) /
                static_cast<float>(std::max<DWORD>(1, badge.durationMs));
    float scale = (raw >= 1.0f) ? 1.0f : easeOutBack(raw);

    float diam = std::max(19.0f, sq * 0.35f) * scale;
    float cx = sqX + sq - diam * 0.42f;
    float cy = sqY + diam * 0.42f;

    Gdiplus::SolidBrush sh(Gdiplus::Color(115, 0, 0, 0));
    g.FillEllipse(&sh, cx - diam * 0.5f + 1.5f, cy - diam * 0.5f + 2.0f, diam, diam);

    Gdiplus::SolidBrush fill(Gdiplus::Color(
        255, GetRValue(badge.bgColor), GetGValue(badge.bgColor), GetBValue(badge.bgColor)));
    Gdiplus::Pen rim(Gdiplus::Color(245, 255, 255, 255), 1.8f);
    g.FillEllipse(&fill, cx - diam * 0.5f, cy - diam * 0.5f, diam, diam);
    g.DrawEllipse(&rim, cx - diam * 0.5f, cy - diam * 0.5f, diam, diam);

    Gdiplus::FontFamily ff(L"Segoe UI");
    Gdiplus::Font font(&ff, std::max(8.5f, diam * 0.44f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::StringFormat sf;
    sf.SetAlignment(Gdiplus::StringAlignmentCenter);
    sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::SolidBrush txtBr(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::RectF tr(cx - diam * 0.5f, cy - diam * 0.5f, diam, diam);
    g.DrawString(badge.symbol.c_str(), -1, &font, tr, &sf, &txtBr);
}

inline void drawToastBanner(Gdiplus::Graphics& g, const ToastBanner& toast,
                            float boardX, float boardY, float boardSize, DWORD nowTick) {
    if (!toast.active || toast.text.empty()) return;
    DWORD elapsed = nowTick - toast.startTick;
    if (elapsed >= toast.durationMs) return;

    float enterT = std::min(1.0f, static_cast<float>(elapsed) / 200.0f);
    float exitT = (elapsed > toast.durationMs - 320)
        ? std::clamp(static_cast<float>(toast.durationMs - elapsed) / 320.0f, 0.0f, 1.0f)
        : 1.0f;
    float alphaF = std::min(enterT, exitT);
    float slideY = (1.0f - easeOutQuint(enterT)) * -18.0f;

    float bw = std::min(boardSize - 32.0f, 360.0f);
    float bh = 38.0f;
    float bx = boardX + (boardSize - bw) * 0.5f;
    float by = boardY + 12.0f + slideY;

    BYTE bgA = static_cast<BYTE>(alphaF * 238.0f);
    BYTE brA = static_cast<BYTE>(alphaF * 255.0f);
    fillRoundedRect(g, bx, by, bw, bh, 19.0f,
                    Gdiplus::Color(bgA, 18, 24, 36),
                    Gdiplus::Color(brA, GetRValue(toast.accent), GetGValue(toast.accent), GetBValue(toast.accent)),
                    2.0f);

    Gdiplus::FontFamily ff(L"Segoe UI Emoji");
    Gdiplus::Font font(&ff, 14.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::StringFormat sf;
    sf.SetAlignment(Gdiplus::StringAlignmentCenter);
    sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::SolidBrush txtBr(Gdiplus::Color(brA, 248, 250, 252));
    Gdiplus::RectF tr(bx + 10.0f, by, bw - 20.0f, bh);
    g.DrawString(toast.text.c_str(), -1, &font, tr, &sf, &txtBr);
}

inline void drawEvalGraph(Gdiplus::Graphics& g, float x, float y, float w, float h,
                          const std::vector<int>& evalCpHistory, int activePly) {
    fillRoundedRect(g, x, y, w, h, 8.0f,
                    Gdiplus::Color(255, 22, 29, 43), Gdiplus::Color(255, 48, 60, 82), 1.0f);

    float midY = y + h * 0.5f;
    Gdiplus::Pen midPen(Gdiplus::Color(110, 148, 163, 184), 1.0f);
    g.DrawLine(&midPen, x + 6.0f, midY, x + w - 6.0f, midY);

    if (evalCpHistory.size() < 2) return;
    size_t n = evalCpHistory.size();
    std::vector<Gdiplus::PointF> pts;
    pts.reserve(n);
    for (size_t i = 0; i < n; ++i) {
        float px = x + 6.0f + (w - 12.0f) * (static_cast<float>(i) / static_cast<float>(n - 1));
        float clamped = std::clamp(static_cast<float>(evalCpHistory[i]) / 600.0f, -1.0f, 1.0f);
        float py = midY - clamped * (h * 0.42f);
        pts.emplace_back(px, py);
    }

    // Subtle area fill under curve
    Gdiplus::GraphicsPath area;
    area.AddLine(pts.front().X, midY, pts.front().X, pts.front().Y);
    area.AddLines(pts.data(), static_cast<INT>(pts.size()));
    area.AddLine(pts.back().X, pts.back().Y, pts.back().X, midY);
    area.CloseFigure();
    Gdiplus::SolidBrush fillBr(Gdiplus::Color(55, 56, 189, 248));
    g.FillPath(&fillBr, &area);

    Gdiplus::Pen linePen(Gdiplus::Color(235, 56, 189, 248), 2.0f);
    linePen.SetLineJoin(Gdiplus::LineJoinRound);
    g.DrawLines(&linePen, pts.data(), static_cast<INT>(pts.size()));

    int idx = (activePly >= 0 && activePly < static_cast<int>(n)) ? activePly : static_cast<int>(n) - 1;
    Gdiplus::SolidBrush dotBr(Gdiplus::Color(255, 250, 204, 21));
    g.FillEllipse(&dotBr, pts[static_cast<size_t>(idx)].X - 3.5f,
                  pts[static_cast<size_t>(idx)].Y - 3.5f, 7.0f, 7.0f);
}

} // namespace ChessMotionGfx
