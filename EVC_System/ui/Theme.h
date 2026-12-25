#pragma once
#include "raylib.h"
#include <string>

using namespace std;

// =====================================================================
// HE THONG THIET KE DUNG CHUNG (DESIGN SYSTEM / THEME)
// - Thiet ke tren he quy chieu chuan 1280x720, tu dong co gian ty le 1:1
//   theo cua so thuc te (1280x720, 1600x900, 1920x1080, 2560x1600...)
// - Phong chu TTF ho tro day du tieng Viet (Regular / Bold) do phan giai cao
// =====================================================================

namespace Theme {

    // --- Bang mau hien dai (theo phong cach Bách Khoa Đà Nẵng) ---
    const Color PRIMARY        = { 29, 99, 220, 255 };    // Xanh duong chu dao (#1D63DC)
    const Color PRIMARY_HOVER  = { 37, 115, 245, 255 };
    const Color PRIMARY_DARK   = { 15, 23, 42, 255 };     // Xanh den dam (#0F172A)
    const Color PRIMARY_SOFT   = { 219, 234, 254, 255 };  // Xanh nhat (#DBEAFE)
    const Color ACCENT         = { 234, 179, 8, 255 };    // Vang cam (#EAB308)
    const Color ACCENT_HOVER   = { 250, 204, 21, 255 };
    const Color ACCENT_SOFT    = { 254, 243, 199, 255 };
    const Color ACCENT_TEXT    = { 180, 83, 9, 255 };

    // --- Nen & chu ---
    const Color BG             = { 244, 246, 250, 255 };  // Nen xam xanh sang (#F4F6FA)
    const Color SURFACE        = { 255, 255, 255, 255 };  // Nen card trang (#FFFFFF)
    const Color SURFACE_ALT    = { 248, 250, 252, 255 };
    const Color BORDER         = { 203, 213, 225, 255 };  // Vien xam (#CBD5E1)
    const Color BORDER_SOFT    = { 226, 232, 240, 255 };  // Vien nhat (#E2E8F0)
    const Color TEXT           = { 15, 23, 42, 255 };     // Chu chinh (#0F172A)
    const Color TEXT_SECONDARY = { 100, 116, 139, 255 };  // Chu phu (#64748B)
    const Color TEXT_MUTED     = { 148, 163, 184, 255 };  // Placeholder (#94A3B8)
    const Color TEXT_ON_DARK   = { 248, 250, 252, 255 };

    // --- Mau trang thai (Xanh la = Trong, Do/Xanh = Dang sac, Cam = Bao tri) ---
    const Color SUCCESS        = { 22, 163, 74, 255 };    // Xanh la (#16A34A)
    const Color SUCCESS_SOFT   = { 220, 252, 231, 255 };
    const Color INFO           = { 29, 99, 220, 255 };    // Xanh duong (#1D63DC)
    const Color INFO_SOFT      = { 219, 234, 254, 255 };
    const Color WARNING        = { 217, 119, 6, 255 };    // Cam (#D97706)
    const Color WARNING_SOFT   = { 254, 243, 199, 255 };
    const Color DANGER         = { 220, 38, 38, 255 };    // Do (#DC2626)
    const Color DANGER_SOFT    = { 254, 226, 226, 255 };
    const Color VIOLET_ACCENT  = { 126, 34, 206, 255 };  // Tim (#7E22CE)
    const Color VIOLET_SOFT    = { 243, 232, 255, 255 };

    // --- Sidebar ---
    const Color SIDEBAR        = { 13, 19, 33, 255 };     // Navy dam (#0D1321)
    const Color SIDEBAR_HOVER  = { 26, 37, 60, 255 };
    const Color SIDEBAR_TEXT   = { 176, 190, 210, 255 };

    // --- Kich thuoc co so (tai do phan giai chuan 1280x720, nhan voi S() khi ve) ---
    const float SP          = 8.0f;
    const float RADIUS_SM   = 8.0f;
    const float RADIUS      = 10.0f;
    const float RADIUS_LG   = 14.0f;
    const float BUTTON_H    = 46.0f;
    const float BUTTON_H_SM = 38.0f;
    const float INPUT_H     = 50.0f;
    const float ROW_H       = 52.0f;
    const float HEADER_H    = 74.0f;
    const float SIDEBAR_W   = 230.0f;

    // --- Co chu co so (tai 1280x720, tu dong nhan voi Scale() khi ve) ---
    const float FS_DISPLAY  = 38.0f;
    const float FS_TITLE    = 28.0f;
    const float FS_HEADING  = 22.0f;
    const float FS_BODY     = 18.0f;
    const float FS_CAPTION  = 16.0f;

    enum FontWeight { REGULAR = 0, BOLD = 1 };

    // --- He so co gian giao dien theo kich thuoc cua so (chuan 1280x720) ---
    float Scale();
    float S(float val);

    // --- Phong chu ---
    void LoadFonts();
    void UnloadFonts();
    bool FontsLoaded();
    Font GetFont(FontWeight w, float size);

    // --- Ve chu (size truyen vao la kich thuoc thuc te tren man hinh) ---
    float TextWidth(const string& text, float size, FontWeight w = REGULAR);
    void Text(const string& text, float x, float y, float size, Color color, FontWeight w = REGULAR);
    void TextCenteredIn(const string& text, Rectangle r, float size, Color color, FontWeight w = REGULAR);
    void TextRightAligned(const string& text, float rightX, float y, float size, Color color, FontWeight w = REGULAR);
    string TextFit(const string& text, float maxWidth, float size, FontWeight w = REGULAR);
    float TextWrapped(const string& text, float x, float y, float maxWidth, float size, Color color,
                      FontWeight w = REGULAR, float lineGap = 1.32f, bool draw = true);

    // --- Ve hinh ---
    Color WithAlpha(Color c, unsigned char a);
    Color LerpColor(Color a, Color b, float t);
    void RoundRect(Rectangle r, float radius, Color c);
    void RoundRectLines(Rectangle r, float radius, float thick, Color c);
    void Shadow(Rectangle r, float radius, float strength = 1.0f);
    // Ve card trang co thanh mau doc ben trai (giong mau tham chieu)
    void AccentCard(Rectangle r, Color leftBarColor, float radius = 12.0f);
}
