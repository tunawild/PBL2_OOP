#include "Theme.h"
#include "Models.h"
#include <cmath>

// =====================================================================
// CAI DAT HE THONG THIET KE (THEME)
// =====================================================================

namespace Theme {

static Font g_fonts[2][2];
static bool g_loaded[2][2] = { { false, false }, { false, false } };
static const int ATLAS_SMALL = 64;
static const int ATLAS_LARGE = 128;

float Scale() {
    float sw = (float)GetScreenWidth();
    float sh = (float)GetScreenHeight();
    // Chuan thiet ke 1100x630 -> khop 100% ty le bo cuc va co chu to ro cua mau tham chieu
    // tren moi do phan giai va muc DPI scaling cua Windows
    float sx = sw / 1100.0f;
    float sy = sh / 630.0f;
    float s = fminf(sx, sy);
    if (s < 0.85f) s = 0.85f;
    if (s > 2.60f) s = 2.60f;
    return s;
}

float S(float val) {
    return floorf(val * Scale() + 0.5f);
}

static MyVector<int> getVietnameseCodepoints() {
    MyVector<int> cp;
    for (int i = 32; i <= 126; i++) cp.push_back(i);
    for (int i = 160; i <= 255; i++) cp.push_back(i);
    for (int i = 0x0100; i <= 0x024F; i++) cp.push_back(i);
    for (int i = 0x0300; i <= 0x0323; i++) cp.push_back(i);
    for (int i = 0x1EA0; i <= 0x1EF9; i++) cp.push_back(i);
    const int extra[] = { 0x2010, 0x2013, 0x2014, 0x2018, 0x2019, 0x201C, 0x201D,
                          0x2022, 0x2026, 0x20AB, 0x2212, 0x2190, 0x2192, 0x2191, 0x2193, 0x2713 };
    for (int e : extra) cp.push_back(e);
    return cp;
}

static bool tryLoad(Font& out, const char* path, int size, MyVector<int>& cps) {
    if (!FileExists(path)) return false;
    out = LoadFontEx(path, size, cps.begin(), (int)cps.size());
    if (out.texture.id == 0) return false;
    GenTextureMipmaps(&out.texture);
    SetTextureFilter(out.texture, TEXTURE_FILTER_BILINEAR);
    return true;
}

void LoadFonts() {
    MyVector<int> cps = getVietnameseCodepoints();
    const char* regularPaths[] = { "assets/fonts/BeVietnamPro-Regular.ttf", "C:\\Windows\\Fonts\\segoeui.ttf", "C:\\Windows\\Fonts\\arial.ttf" };
    const char* boldPaths[]    = { "assets/fonts/BeVietnamPro-Bold.ttf", "C:\\Windows\\Fonts\\segoeuib.ttf", "C:\\Windows\\Fonts\\arialbd.ttf" };
    const int sizes[2] = { ATLAS_SMALL, ATLAS_LARGE };

    for (int s = 0; s < 2; ++s) {
        for (const char* p : regularPaths) {
            if (tryLoad(g_fonts[REGULAR][s], p, sizes[s], cps)) { g_loaded[REGULAR][s] = true; break; }
        }
        for (const char* p : boldPaths) {
            if (tryLoad(g_fonts[BOLD][s], p, sizes[s], cps)) { g_loaded[BOLD][s] = true; break; }
        }
    }
}

void UnloadFonts() {
    for (int w = 0; w < 2; ++w) {
        for (int s = 0; s < 2; ++s) {
            if (g_loaded[w][s]) {
                UnloadFont(g_fonts[w][s]);
                g_loaded[w][s] = false;
            }
        }
    }
}

bool FontsLoaded() {
    return g_loaded[REGULAR][0];
}

Font GetFont(FontWeight w, float size) {
    int s = (size <= 48.0f) ? 0 : 1;
    if (g_loaded[w][s]) return g_fonts[w][s];
    if (g_loaded[w][1 - s]) return g_fonts[w][1 - s];
    if (g_loaded[REGULAR][s]) return g_fonts[REGULAR][s];
    return GetFontDefault();
}

static float spacingFor(float size) {
    return (size >= 36.0f) ? 0.5f : 0.25f;
}

float TextWidth(const string& text, float size, FontWeight w) {
    if (text.empty()) return 0.0f;
    return MeasureTextEx(GetFont(w, size), text.c_str(), size, spacingFor(size)).x;
}

void Text(const string& text, float x, float y, float size, Color color, FontWeight w) {
    if (text.empty()) return;
    DrawTextEx(GetFont(w, size), text.c_str(), Vector2{ floorf(x), floorf(y) }, size, spacingFor(size), color);
}

void TextCenteredIn(const string& text, Rectangle r, float size, Color color, FontWeight w) {
    float tw = TextWidth(text, size, w);
    Text(text, r.x + (r.width - tw) / 2.0f, r.y + (r.height - size) / 2.0f - 1.0f, size, color, w);
}

void TextRightAligned(const string& text, float rightX, float y, float size, Color color, FontWeight w) {
    Text(text, rightX - TextWidth(text, size, w), y, size, color, w);
}

static void popUtf8(string& s) {
    if (s.empty()) return;
    size_t i = s.size() - 1;
    while (i > 0 && (((unsigned char)s[i]) & 0xC0) == 0x80) --i;
    s.erase(i);
}

string TextFit(const string& text, float maxWidth, float size, FontWeight w) {
    if (maxWidth <= 0.0f) return "";
    if (TextWidth(text, size, w) <= maxWidth) return text;
    string s = text;
    const string ell = "\xE2\x80\xA6";
    while (!s.empty() && TextWidth(s + ell, size, w) > maxWidth) popUtf8(s);
    return s + ell;
}

float TextWrapped(const string& text, float x, float y, float maxWidth, float size, Color color,
                  FontWeight w, float lineGap, bool draw) {
    float lineH = size * lineGap;
    float cy = y;
    size_t start = 0;
    while (start <= text.size()) {
        size_t nl = text.find('\n', start);
        string para = text.substr(start, (nl == string::npos) ? string::npos : nl - start);
        string line;
        size_t p = 0;
        while (p <= para.size()) {
            size_t sp = para.find(' ', p);
            string word = para.substr(p, (sp == string::npos) ? string::npos : sp - p);
            string cand = line.empty() ? word : line + " " + word;
            if (!line.empty() && TextWidth(cand, size, w) > maxWidth) {
                if (draw) Text(line, x, cy, size, color, w);
                cy += lineH;
                line = word;
            } else {
                line = cand;
            }
            if (sp == string::npos) break;
            p = sp + 1;
        }
        if (draw) Text(line, x, cy, size, color, w);
        cy += lineH;
        if (nl == string::npos) break;
        start = nl + 1;
    }
    return cy - y;
}

Color WithAlpha(Color c, unsigned char a) {
    c.a = a;
    return c;
}

Color LerpColor(Color a, Color b, float t) {
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    Color r;
    r.r = (unsigned char)(a.r + (b.r - a.r) * t);
    r.g = (unsigned char)(a.g + (b.g - a.g) * t);
    r.b = (unsigned char)(a.b + (b.b - a.b) * t);
    r.a = (unsigned char)(a.a + (b.a - a.a) * t);
    return r;
}

static float roundness(Rectangle r, float radius) {
    float m = fminf(r.width, r.height);
    if (m <= 0.0f) return 0.0f;
    float v = (2.0f * radius) / m;
    return (v > 1.0f) ? 1.0f : v;
}

void RoundRect(Rectangle r, float radius, Color c) {
    DrawRectangleRounded(r, roundness(r, radius), 12, c);
}

void RoundRectLines(Rectangle r, float radius, float thick, Color c) {
    DrawRectangleRoundedLinesEx(r, roundness(r, radius), 12, thick, c);
}

void Shadow(Rectangle r, float radius, float strength) {
    for (int i = 5; i >= 1; --i) {
        float g = (float)i * S(2.2f);
        Rectangle s = { r.x - g * 0.4f, r.y + S(2.0f) + (float)i * S(1.1f), r.width + g * 0.8f, r.height + g * 0.4f };
        unsigned char a = (unsigned char)fminf(255.0f, (5.0f + (5 - i) * 4.0f) * strength);
        RoundRect(s, radius + g * 0.4f, Color{ 15, 23, 42, a });
    }
}

void AccentCard(Rectangle r, Color leftBarColor, float radius) {
    float rad = S(radius);
    Shadow(r, rad, 1.0f);
    RoundRect(r, rad, SURFACE);
    RoundRectLines(r, rad, 1.2f, BORDER_SOFT);
    // Thanh mau doc ben trai (bo goc ben trai)
    float barW = S(6.0f);
    RoundRect(Rectangle{ r.x, r.y + S(4.0f), barW, r.height - S(8.0f) }, barW / 2.0f, leftBarColor);
}

}
