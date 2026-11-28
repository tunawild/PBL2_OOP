#include "UIComponents.h"
#include "Models.h"
#include <cstring>
#include <cmath>

// =====================================================================
// CAI DAT THU VIEN THANH PHAN GIAO DIEN (UI COMPONENTS)
// =====================================================================

namespace UI {

using namespace Theme;

static bool g_inputEnabled = true;
static bool g_clickConsumed = false;
static bool g_clickOnTextBox = false;
static bool g_hasClip = false;
static Rectangle g_clip = { 0, 0, 0, 0 };
static char* g_focus = nullptr;
static bool g_focusSeen = false;
static MyVector<char*> g_order;
static MyVector<char*> g_prevOrder;
static int g_cursor = MOUSE_CURSOR_DEFAULT;
static int g_lastCursor = -1;
static unsigned int g_frame = 0;

struct AnimEntry {
    unsigned int key;
    float t;
    unsigned int frame;
};
static MyVector<AnimEntry> g_anim;

static unsigned int hashKey(const string& label, Rectangle r) {
    unsigned int h = 2166136261u;
    for (char c : label) { h ^= (unsigned char)c; h *= 16777619u; }
    int v[4] = { (int)r.x, (int)r.y, (int)r.width, (int)r.height };
    for (int i = 0; i < 4; ++i) { h ^= (unsigned int)v[i]; h *= 16777619u; }
    return h;
}

static float animate(unsigned int key, bool target) {
    AnimEntry* e = nullptr;
    for (auto& a : g_anim) {
        if (a.key == key) { e = &a; break; }
    }
    if (!e) {
        AnimEntry n = { key, 0.0f, g_frame };
        g_anim.push_back(n);
        e = &g_anim[g_anim.size() - 1];
    }
    float dt = GetFrameTime() * 9.0f;
    e->t += target ? dt : -dt;
    if (e->t < 0.0f) e->t = 0.0f;
    if (e->t > 1.0f) e->t = 1.0f;
    e->frame = g_frame;
    return e->t;
}

static int utf8Count(const char* s) {
    int n = 0;
    for (const char* p = s; *p; ++p) {
        if ((((unsigned char)*p) & 0xC0) != 0x80) n++;
    }
    return n;
}

static void utf8PopBack(char* buf) {
    int len = (int)strlen(buf);
    if (len <= 0) return;
    len--;
    while (len > 0 && (((unsigned char)buf[len]) & 0xC0) == 0x80) len--;
    buf[len] = '\0';
}

static void utf8PopFront(string& s) {
    if (s.empty()) return;
    size_t i = 1;
    while (i < s.size() && (((unsigned char)s[i]) & 0xC0) == 0x80) i++;
    s.erase(0, i);
}

// =====================================================================
// VONG DOI KHUNG HINH
// =====================================================================

void BeginFrame() {
    g_frame++;
    g_clickConsumed = false;
    g_clickOnTextBox = false;
    g_cursor = MOUSE_CURSOR_DEFAULT;
    g_focusSeen = false;
    g_prevOrder = g_order;
    g_order.clear();

    if (IsKeyPressed(KEY_TAB) && g_prevOrder.size() > 0) {
        bool back = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
        int n = (int)g_prevOrder.size();
        int idx = -1;
        for (int i = 0; i < n; ++i) {
            if (g_prevOrder[i] == g_focus) { idx = i; break; }
        }
        if (idx < 0) idx = back ? 0 : n - 1;
        idx = back ? (idx - 1 + n) % n : (idx + 1) % n;
        g_focus = g_prevOrder[idx];
    }
}

void EndFrame() {
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !g_clickOnTextBox) g_focus = nullptr;
    if (g_focus && !g_focusSeen) g_focus = nullptr;

    if (g_cursor != g_lastCursor) {
        SetMouseCursor(g_cursor);
        g_lastCursor = g_cursor;
    }

    if (g_frame % 60 == 0 && g_anim.size() > 0) {
        MyVector<AnimEntry> keep;
        for (auto& a : g_anim) {
            if (g_frame - a.frame < 5) keep.push_back(a);
        }
        g_anim = keep;
    }
}

void SetInputEnabled(bool enabled) { g_inputEnabled = enabled; }
bool InputEnabled() { return g_inputEnabled; }

void BeginClip(Rectangle r) {
    g_hasClip = true;
    g_clip = r;
    BeginScissorMode((int)r.x, (int)r.y, (int)r.width, (int)r.height);
}

void EndClip() {
    g_hasClip = false;
    EndScissorMode();
}

bool MouseIn(Rectangle r) {
    if (!g_inputEnabled) return false;
    Vector2 m = GetMousePosition();
    if (!CheckCollisionPointRec(m, r)) return false;
    if (g_hasClip && !CheckCollisionPointRec(m, g_clip)) return false;
    return true;
}

bool Clicked(Rectangle r) {
    if (g_clickConsumed || !IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || !MouseIn(r)) return false;
    g_clickConsumed = true;
    return true;
}

// =====================================================================
// NUT BAM (HOVER / PRESSED / DISABLED)
// =====================================================================

bool Button(Rectangle r, const string& label, ButtonStyle style, bool disabled, float fontSize) {
    if (fontSize <= 0.0f) fontSize = S(16.0f);
    bool hover = !disabled && MouseIn(r);
    bool down = hover && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    float t = animate(hashKey(label, r), hover);
    if (hover) g_cursor = MOUSE_CURSOR_POINTING_HAND;

    Color base, hov, txt, border = BLANK;
    switch (style) {
        case BTN_SECONDARY: base = SURFACE; hov = SURFACE_ALT; txt = TEXT; border = BORDER; break;
        case BTN_ACCENT:    base = ACCENT; hov = ACCENT_HOVER; txt = PRIMARY_DARK; break;
        case BTN_SUCCESS:   base = SUCCESS; hov = Color{ 21, 128, 61, 255 }; txt = WHITE; break;
        case BTN_WARNING:   base = WARNING; hov = Color{ 180, 83, 9, 255 }; txt = WHITE; break;
        case BTN_DANGER:    base = DANGER; hov = Color{ 185, 28, 28, 255 }; txt = WHITE; break;
        case BTN_GHOST:     base = Color{ 0, 0, 0, 0 }; hov = WithAlpha(PRIMARY_SOFT, 200); txt = PRIMARY; break;
        default:            base = PRIMARY; hov = PRIMARY_HOVER; txt = WHITE; break;
    }
    if (style == BTN_SECONDARY && hover) { border = PRIMARY; }

    Color bg = LerpColor(base, hov, t);
    Rectangle dr = r;
    if (down) { dr.y += 1.0f; bg = LerpColor(bg, BLACK, 0.08f); }
    if (disabled) { bg = BORDER_SOFT; txt = TEXT_MUTED; border = BLANK; }

    float rad = S(RADIUS);
    if (style != BTN_GHOST && !disabled && !down) {
        RoundRect(Rectangle{ dr.x, dr.y + S(2.0f), dr.width, dr.height }, rad, Color{ 15, 23, 42, (unsigned char)(14 + 12 * t) });
    }
    RoundRect(dr, rad, bg);
    if (border.a > 0) RoundRectLines(dr, rad, 1.5f, border);

    string shown = TextFit(label, r.width - S(14.0f), fontSize, BOLD);
    TextCenteredIn(shown, dr, fontSize, txt, BOLD);

    if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !g_clickConsumed) {
        g_clickConsumed = true;
        return true;
    }
    return false;
}

// =====================================================================
// O NHAP LIEU & CHECKBOX
// =====================================================================

void FocusTextBox(char* buf) { g_focus = buf; g_focusSeen = true; }
void ClearFocus() { g_focus = nullptr; }
bool IsFocused(const char* buf) { return g_focus == buf; }

bool TextBox(Rectangle r, char* buf, int bufSize, const string& placeholder,
             int flags, bool revealPassword, bool hasError, float fontSize) {
    if (fontSize <= 0.0f) fontSize = S(16.5f);
    bool hover = MouseIn(r);
    if (hover) g_cursor = MOUSE_CURSOR_IBEAM;
    if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !g_clickConsumed) {
        g_focus = buf;
        g_clickConsumed = true;
        g_clickOnTextBox = true;
    }
    if (g_inputEnabled) g_order.push_back(buf);

    bool focused = (g_focus == buf);
    if (focused) g_focusSeen = true;
    bool numeric = (flags & TB_NUMERIC) != 0;
    bool submitted = false;

    if (focused && g_inputEnabled) {
        bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);

        // 1. Xu ly toan bo hang doi phim Backspace / Enter TRUOC khi doc GetCharPressed()
        //    De tuong thich 100% voi bo go tieng Viet (UniKey / EVKey gui nhieu VK_BACK + Unicode cung frame)
        int bsCount = 0;
        int k = GetKeyPressed();
        while (k != 0) {
            if (k == KEY_BACKSPACE) {
                bsCount++;
            } else if (k == KEY_ENTER || k == KEY_KP_ENTER) {
                submitted = true;
            }
            k = GetKeyPressed();
        }

        if (ctrl && (bsCount > 0 || IsKeyPressed(KEY_BACKSPACE))) {
            buf[0] = '\0'; // Ctrl + Backspace: xoa nhanh toan bo o nhap
        } else {
            for (int b = 0; b < bsCount; ++b) utf8PopBack(buf);
            if (bsCount == 0 && IsKeyPressedRepeat(KEY_BACKSPACE)) {
                utf8PopBack(buf);
            }
        }

        // 2. Nhan toan bo ky tu Unicode tu GetCharPressed() (ho tro go tieng Viet co dau day du)
        int len = (int)strlen(buf);
        int cp = GetCharPressed();
        while (cp > 0) {
            if (!ctrl) {
                bool ok = (cp >= 32 && cp != 127);
                if (numeric) ok = (cp >= '0' && cp <= '9') || cp == '.';
                if (ok) {
                    int sz = 0;
                    const char* u = CodepointToUTF8(cp, &sz);
                    if (sz > 0 && len + sz < bufSize) {
                        memcpy(buf + len, u, (size_t)sz);
                        len += sz;
                        buf[len] = '\0';
                    }
                }
            }
            cp = GetCharPressed();
        }

        // 3. Ho tro Ctrl+C (sao chep) & Ctrl+V (dan chuoi UTF-8)
        if (ctrl && IsKeyPressed(KEY_C) && !(flags & TB_PASSWORD)) {
            SetClipboardText(buf);
        }

        if (ctrl && IsKeyPressed(KEY_V)) {
            const char* clip = GetClipboardText();
            if (clip) {
                len = (int)strlen(buf);
                for (const char* p = clip; *p && len + 1 < bufSize; ++p) {
                    char c = *p;
                    if (c == '\n' || c == '\r' || c == '\t') continue;
                    if (numeric && !((c >= '0' && c <= '9') || c == '.')) continue;
                    buf[len++] = c;
                }
                buf[len] = '\0';
                while (len > 0 && (((unsigned char)buf[len - 1]) & 0x80) && !(((unsigned char)buf[len - 1]) & 0x40)) {
                    int lead = len - 1;
                    while (lead > 0 && (((unsigned char)buf[lead]) & 0xC0) == 0x80) lead--;
                    unsigned char b = (unsigned char)buf[lead];
                    int need = (b >= 0xF0) ? 4 : (b >= 0xE0) ? 3 : (b >= 0xC0) ? 2 : 1;
                    if (len - lead >= need) break;
                    buf[lead] = '\0';
                    len = lead;
                }
            }
        }
    }

    float rad = S(RADIUS);
    Color border = hasError ? DANGER : (focused ? PRIMARY : (hover ? TEXT_SECONDARY : BORDER));
    RoundRect(r, rad, SURFACE);
    RoundRectLines(r, rad, focused ? 2.2f : 1.4f, border);

    float padX = S(14.0f);
    float maxW = r.width - 2.0f * padX - 4.0f;
    float ty = r.y + (r.height - fontSize) / 2.0f - 1.0f;

    string shown;
    if ((flags & TB_PASSWORD) && !revealPassword) {
        int n = utf8Count(buf);
        for (int i = 0; i < n; ++i) shown += "\xE2\x80\xA2";
    } else {
        shown = buf;
    }

    if (shown.empty()) {
        Text(TextFit(placeholder, maxW, fontSize), r.x + padX, ty, fontSize, TEXT_MUTED);
    } else {
        while (!shown.empty() && TextWidth(shown, fontSize) > maxW) utf8PopFront(shown);
        Text(shown, r.x + padX, ty, fontSize, TEXT);
    }

    if (focused && g_inputEnabled && fmod(GetTime(), 1.0) < 0.55) {
        float cx = r.x + padX + TextWidth(shown, fontSize) + 1.5f;
        float ch = fontSize * 1.15f;
        DrawRectangle((int)cx, (int)(r.y + (r.height - ch) / 2.0f), 2, (int)ch, TEXT);
    }
    return submitted;
}

bool Checkbox(float x, float y, bool& checked, const string& label, float fontSize) {
    float sfs = S(fontSize);
    float boxSz = S(18.0f);
    float tw = TextWidth(label, sfs, REGULAR);
    Rectangle hit = { x, y, boxSz + S(8.0f) + tw, fmaxf(boxSz, sfs) + S(4.0f) };
    bool hover = MouseIn(hit);
    if (hover) g_cursor = MOUSE_CURSOR_POINTING_HAND;

    Rectangle box = { x, y + (hit.height - boxSz) / 2.0f, boxSz, boxSz };
    if (checked) {
        RoundRect(box, S(4.0f), PRIMARY);
        float cx = box.x + boxSz * 0.5f;
        float cy = box.y + boxSz * 0.52f;
        DrawLineEx(Vector2{ cx - S(4.5f), cy }, Vector2{ cx - S(1.2f), cy + S(3.5f) }, S(2.2f), WHITE);
        DrawLineEx(Vector2{ cx - S(1.2f), cy + S(3.5f) }, Vector2{ cx + S(5.0f), cy - S(3.5f) }, S(2.2f), WHITE);
    } else {
        RoundRect(box, S(4.0f), SURFACE);
        RoundRectLines(box, S(4.0f), 1.4f, hover ? PRIMARY : BORDER);
    }
    Text(label, x + boxSz + S(8.0f), y + (hit.height - sfs) / 2.0f - 1.0f, sfs, TEXT_SECONDARY, REGULAR);

    if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !g_clickConsumed) {
        checked = !checked;
        g_clickConsumed = true;
        return true;
    }
    return false;
}

// =====================================================================
// CARD, BADGE, LEGEND DOT, PROGRESS BAR, SORT, TAB, SIDEBAR NAV
// =====================================================================

void Card(Rectangle r, float radius, Color bg, bool shadow) {
    float rad = S(radius);
    if (shadow) Shadow(r, rad, 1.0f);
    RoundRect(r, rad, bg);
    RoundRectLines(r, rad, 1.1f, BORDER_SOFT);
}

float BadgeWidth(const string& text, float fontSize) {
    if (fontSize <= 0.0f) fontSize = S(14.5f);
    return TextWidth(text, fontSize, BOLD) + S(22.0f);
}

float Badge(float x, float y, const string& text, Color fg, Color bg, float fontSize) {
    if (fontSize <= 0.0f) fontSize = S(14.5f);
    float w = BadgeWidth(text, fontSize);
    float h = fontSize + S(10.0f);
    Rectangle r = { x, y, w, h };
    RoundRect(r, h / 2.0f, bg);
    TextCenteredIn(text, r, fontSize, fg, BOLD);
    return w + S(8.0f);
}

float LegendDot(float x, float y, Color dotColor, const string& label, float fontSize) {
    float sfs = S(fontSize);
    float r = S(5.5f);
    DrawCircle((int)(x + r), (int)(y + sfs / 2.0f), r, dotColor);
    Text(label, x + 2.0f * r + S(6.0f), y, sfs, TEXT_SECONDARY, REGULAR);
    return 2.0f * r + S(6.0f) + TextWidth(label, sfs, REGULAR) + S(18.0f);
}

void ProgressBar(Rectangle r, float t, Color fill, Color bg) {
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    RoundRect(r, r.height / 2.0f, bg);
    if (t > 0.0f) {
        float w = fmaxf(r.height, r.width * t);
        RoundRect(Rectangle{ r.x, r.y, w, r.height }, r.height / 2.0f, fill);
    }
}

static void triangle(Vector2 a, Vector2 b, Vector2 c, Color col) {
    DrawTriangle(a, b, c, col);
    DrawTriangle(a, c, b, col);
}

void SortArrow(float cx, float cy, int state, Color c) {
    float k = Scale();
    if (state > 0) {
        triangle(Vector2{ cx, cy - 4.5f * k }, Vector2{ cx - 5.5f * k, cy + 3.5f * k }, Vector2{ cx + 5.5f * k, cy + 3.5f * k }, c);
    } else if (state < 0) {
        triangle(Vector2{ cx - 5.5f * k, cy - 3.5f * k }, Vector2{ cx, cy + 4.5f * k }, Vector2{ cx + 5.5f * k, cy - 3.5f * k }, c);
    } else {
        Color m = WithAlpha(c, 95);
        triangle(Vector2{ cx, cy - 7.5f * k }, Vector2{ cx - 4.5f * k, cy - 1.5f * k }, Vector2{ cx + 4.5f * k, cy - 1.5f * k }, m);
        triangle(Vector2{ cx - 4.5f * k, cy + 1.5f * k }, Vector2{ cx, cy + 7.5f * k }, Vector2{ cx + 4.5f * k, cy + 1.5f * k }, m);
    }
}

bool SortButton(Rectangle r, const string& label, int state) {
    bool hover = MouseIn(r);
    float t = animate(hashKey("sort" + label, r), hover);
    if (hover) g_cursor = MOUSE_CURSOR_POINTING_HAND;
    bool active = (state != 0);
    Color bg = active ? PRIMARY_SOFT : LerpColor(SURFACE, SURFACE_ALT, t);
    Color bd = active ? PRIMARY : LerpColor(BORDER, PRIMARY, t);
    float rad = S(RADIUS);
    RoundRect(r, rad, bg);
    RoundRectLines(r, rad, 1.4f, bd);
    float fs = S(15.5f);
    float tw = TextWidth(label, fs, BOLD);
    float totalW = tw + S(20.0f);
    float x = r.x + (r.width - totalW) / 2.0f;
    Text(label, x, r.y + (r.height - fs) / 2.0f - 1.0f, fs, active ? PRIMARY : TEXT_SECONDARY, BOLD);
    SortArrow(x + tw + S(12.0f), r.y + r.height / 2.0f, state, active ? PRIMARY : TEXT_SECONDARY);
    if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !g_clickConsumed) {
        g_clickConsumed = true;
        return true;
    }
    return false;
}

bool TabButton(Rectangle r, const string& label, bool selected) {
    bool hover = MouseIn(r);
    float t = animate(hashKey("tab" + label, r), hover || selected);
    if (hover) g_cursor = MOUSE_CURSOR_POINTING_HAND;
    float fs = S(16.5f);
    if (!selected && t > 0.0f) RoundRect(Rectangle{ r.x, r.y + S(5), r.width, r.height - S(10) }, S(RADIUS), WithAlpha(PRIMARY_SOFT, (unsigned char)(160 * t)));
    TextCenteredIn(TextFit(label, r.width - S(14), fs, BOLD), r, fs, selected ? PRIMARY : LerpColor(TEXT_SECONDARY, PRIMARY, t * 0.6f), BOLD);
    if (selected) RoundRect(Rectangle{ r.x + S(12), r.y + r.height - S(4), r.width - S(24), S(4) }, S(2.0f), PRIMARY);
    if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !g_clickConsumed) {
        g_clickConsumed = true;
        return true;
    }
    return false;
}

bool NavItem(Rectangle r, const string& label, bool selected) {
    bool hover = MouseIn(r);
    float t = animate(hashKey("nav" + label, r), hover);
    if (hover) g_cursor = MOUSE_CURSOR_POINTING_HAND;
    // Khi duoc chon: pill xanh duong ruc ro giong mau tham chieu
    Color bg = selected ? PRIMARY : WithAlpha(SIDEBAR_HOVER, (unsigned char)(255 * t));
    RoundRect(r, S(10.0f), bg);
    float fs = S(16.5f);
    Text(TextFit(label, r.width - S(32), fs, BOLD), r.x + S(18), r.y + (r.height - fs) / 2.0f - 1.0f, fs,
         selected ? WHITE : LerpColor(SIDEBAR_TEXT, WHITE, t), selected ? BOLD : REGULAR);
    if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !g_clickConsumed) {
        g_clickConsumed = true;
        return true;
    }
    return false;
}

void ScrollArea(Rectangle view, float contentHeight, float& scroll) {
    float maxScroll = contentHeight - view.height;
    if (maxScroll < 0.0f) maxScroll = 0.0f;
    if (MouseIn(view)) {
        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f) scroll -= wheel * S(52.0f);
    }
    if (scroll < 0.0f) scroll = 0.0f;
    if (scroll > maxScroll) scroll = maxScroll;

    if (maxScroll > 0.0f) {
        float bw = S(6.0f);
        float barX = view.x + view.width - bw - S(3.0f);
        RoundRect(Rectangle{ barX, view.y + 4.0f, bw, view.height - 8.0f }, bw / 2.0f, BORDER_SOFT);
        float trackH = view.height - 8.0f;
        float thumbH = fmaxf(S(36.0f), (view.height / contentHeight) * trackH);
        float thumbY = view.y + 4.0f + (scroll / maxScroll) * (trackH - thumbH);
        RoundRect(Rectangle{ barX, thumbY, bw, thumbH }, bw / 2.0f, Color{ 100, 116, 139, 220 });
    }
}

void FieldLabel(float x, float y, const string& label, bool required) {
    float fs = S(15.5f);
    Text(label, x, y, fs, TEXT, BOLD);
    if (required) {
        Text("*", x + TextWidth(label, fs, BOLD) + S(4.0f), y, fs, DANGER, BOLD);
    }
}

void FieldError(float x, float y, const string& error) {
    if (!error.empty()) Text(error, x, y, S(14.0f), DANGER, BOLD);
}

// =====================================================================
// HOP THOAI (MODAL / XAC NHAN)
// =====================================================================

void Backdrop() {
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{ 15, 23, 42, 155 });
}

Rectangle ModalPanel(const string& title, float w, float h, Color accent) {
    float sw = (float)GetScreenWidth();
    float sh = (float)GetScreenHeight();
    if (w > sw - 40.0f) w = sw - 40.0f;
    if (h > sh - 40.0f) h = sh - 40.0f;
    Rectangle r = { floorf((sw - w) / 2.0f), floorf((sh - h) / 2.0f), w, h };
    Backdrop();
    Shadow(r, S(RADIUS_LG), 2.0f);
    RoundRect(r, S(RADIUS_LG), SURFACE);
    RoundRect(Rectangle{ r.x + S(24), r.y, r.width - S(48), S(5) }, S(2.5f), accent);
    float tfs = S(21.0f);
    Text(TextFit(title, r.width - S(56), tfs, BOLD), r.x + S(28), r.y + S(22), tfs, TEXT, BOLD);
    float headH = S(64.0f);
    DrawRectangle((int)(r.x + S(28)), (int)(r.y + headH), (int)(r.width - S(56)), 1, BORDER_SOFT);
    return Rectangle{ r.x + S(28), r.y + headH + S(16), r.width - S(56), r.height - headH - S(38) };
}

int Dialog(const string& title, const string& message, const string& okLabel,
           const string& cancelLabel, bool danger) {
    float w = S(500.0f);
    float msgW = w - S(56.0f);
    float mfs = S(16.5f);
    float msgH = TextWrapped(message, 0, 0, msgW, mfs, TEXT, REGULAR, 1.38f, false);
    float btnH = S(44.0f);
    float h = S(84.0f) + msgH + S(24.0f) + btnH + S(28.0f);
    Rectangle c = ModalPanel(title, w, h, danger ? DANGER : PRIMARY);
    TextWrapped(message, c.x, c.y, msgW, mfs, TEXT_SECONDARY, REGULAR, 1.38f, true);

    float by = c.y + c.height - btnH;
    float bw = S(145.0f);
    int res = 0;
    if (Button(Rectangle{ c.x + c.width - bw, by, bw, btnH }, okLabel, danger ? BTN_DANGER : BTN_PRIMARY, false, S(16.0f))) res = 1;
    if (Button(Rectangle{ c.x + c.width - 2 * bw - S(12), by, bw, btnH }, cancelLabel, BTN_SECONDARY, false, S(16.0f))) res = 2;
    if (res == 0 && IsKeyPressed(KEY_ESCAPE)) res = 2;
    if (res == 0 && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER))) res = 1;
    return res;
}

// =====================================================================
// BANG DU LIEU (HEADER DAM, DONG XEN KE, HOVER, CUON CHUOT)
// =====================================================================

Table::Table(Rectangle a, const TableColumn* c, int n, float rh)
    : area(a), cols(c), nCols(n > 16 ? 16 : n), rowH(rh), headerH(S(48.0f)),
      sortCol(-1), sortState(0), rowCount(0), firstRow(0), lastRow(-1),
      scrollPtr(nullptr), body{ 0, 0, 0, 0 }
{
    float pad = S(16.0f);
    float usable = area.width - 2.0f * pad - S(8.0f);
    float total = 0.0f;
    for (int i = 0; i < nCols; ++i) total += cols[i].weight;
    if (total <= 0.0f) total = 1.0f;
    float x = area.x + pad;
    for (int i = 0; i < nCols; ++i) {
        colW[i] = usable * cols[i].weight / total;
        colX[i] = x;
        x += colW[i];
    }
}

void Table::SetSortIndicator(int col, int state) {
    sortCol = col;
    sortState = state;
}

void Table::Begin(int rows, float& scroll) {
    rowCount = rows;
    scrollPtr = &scroll;
    Card(area, RADIUS_LG, SURFACE, true);

    Rectangle hr = { area.x, area.y, area.width, headerH };
    RoundRect(hr, S(RADIUS_LG), Color{ 241, 245, 249, 255 });
    DrawRectangle((int)hr.x, (int)(hr.y + headerH / 2), (int)hr.width, (int)(headerH / 2), Color{ 241, 245, 249, 255 });
    DrawRectangle((int)hr.x, (int)(hr.y + headerH - 1), (int)hr.width, 1, BORDER);
    float hfs = S(15.0f);
    for (int i = 0; i < nCols; ++i) {
        float reserve = (i == sortCol) ? S(20.0f) : S(6.0f);
        string t = TextFit(cols[i].title, colW[i] - reserve, hfs, BOLD);
        float tw = TextWidth(t, hfs, BOLD);
        float ty = hr.y + (headerH - hfs) / 2.0f - 1.0f;
        float tx = cols[i].alignRight ? colX[i] + colW[i] - S(16.0f) - tw : colX[i];
        Text(t, tx, ty, hfs, TEXT, BOLD);
        if (i == sortCol) SortArrow(cols[i].alignRight ? tx - S(10.0f) : tx + tw + S(10.0f), hr.y + headerH / 2.0f, sortState, PRIMARY);
    }

    body = Rectangle{ area.x + 1, area.y + headerH, area.width - 2, area.height - headerH - 6.0f };
    ScrollArea(body, (float)rowCount * rowH + 8.0f, scroll);
    BeginClip(Rectangle{ body.x, body.y, body.width - S(8.0f), body.height });

    // O(k) Viewport Culling: Tinh truc tiep khoang dong [firstRow, lastRow] nam trong khung nhin
    if (rowCount > 0 && rowH > 0.0f) {
        firstRow = (int)floorf((scroll - 4.0f - rowH) / rowH);
        if (firstRow < 0) firstRow = 0;
        lastRow = (int)ceilf((scroll + body.height) / rowH);
        if (lastRow >= rowCount) lastRow = rowCount - 1;
    } else {
        firstRow = 0;
        lastRow = -1;
    }

    Vector2 m = GetMousePosition();
    for (int r = firstRow; r <= lastRow; ++r) {
        float y = body.y + 4.0f + r * rowH - scroll;
        Rectangle rr = { body.x, y, body.width - S(8.0f), rowH };
        Color bg = (r % 2 == 0) ? SURFACE : SURFACE_ALT;
        if (InputEnabled() && CheckCollisionPointRec(m, rr) && CheckCollisionPointRec(m, body)) bg = Color{ 235, 244, 255, 255 };
        DrawRectangleRec(rr, bg);
        DrawRectangle((int)(rr.x + S(12)), (int)(rr.y + rowH - 1), (int)(rr.width - S(24)), 1, BORDER_SOFT);
    }
}

bool Table::IsRowVisible(int row) const {
    return row >= firstRow && row <= lastRow;
}

Rectangle Table::CellRect(int row, int col) const {
    float s = scrollPtr ? *scrollPtr : 0.0f;
    if (col < 0) col = 0;
    if (col >= nCols) col = nCols - 1;
    return Rectangle{ colX[col], body.y + 4.0f + row * rowH - s, colW[col], rowH };
}

void Table::Cell(int row, int col, const string& text, Color c, FontWeight w, float fs) {
    if (!IsRowVisible(row)) return;
    float sfs = S(fs);
    Rectangle cr = CellRect(row, col);
    string t = TextFit(text, cr.width - (cols[col].alignRight ? S(18.0f) : S(8.0f)), sfs, w);
    float ty = cr.y + (cr.height - sfs) / 2.0f - 1.0f;
    if (cols[col].alignRight) TextRightAligned(t, cr.x + cr.width - S(16.0f), ty, sfs, c, w);
    else Text(t, cr.x, ty, sfs, c, w);
}

void Table::EmptyMessage(const string& msg) {
    TextCenteredIn(msg, Rectangle{ body.x, body.y, body.width, fminf(body.height, S(140.0f)) }, S(17.0f), TEXT_SECONDARY, BOLD);
}

void Table::End() {
    EndClip();
}

// =====================================================================
// THONG BAO TOAST (THE TRANG, THANH MAU BEN TRAI + ICON TRON, GIONG HINH MAU)
// =====================================================================

ToastManager::ToastManager() : current{ "", TOAST_INFO, 3.8 }, startTime(0.0), active(false) {}

void ToastManager::Show(const string& msg, ToastType t, double dur) {
    ToastItem item = { msg, t, dur };
    if (!active && queue.empty()) {
        current = item;
        startTime = GetTime();
        active = true;
    } else {
        if (active && current.message == msg && current.type == t) {
            startTime = GetTime();
            current.duration = dur;
        } else if (queue.size() < 4) {
            queue.enqueue(item);
        }
    }
}

void ToastManager::Draw() {
    if (!active) {
        if (queue.dequeue(current)) {
            startTime = GetTime();
            active = true;
        } else {
            return;
        }
    }
    double el = GetTime() - startTime;
    if (el > current.duration) {
        if (queue.dequeue(current)) {
            startTime = GetTime();
            el = 0.0;
        } else {
            active = false;
            return;
        }
    }
    float a = 1.0f;
    if (el > current.duration - 0.40) a = (float)((current.duration - el) / 0.40);

    float sw = (float)GetScreenWidth();
    float sh = (float)GetScreenHeight();
    float fs = S(15.5f);
    float maxTextW = fminf(S(460.0f), sw - S(140.0f));
    string shown = TextFit(current.message, maxTextW, fs, BOLD);
    float w = fmaxf(S(290.0f), TextWidth(shown, fs, BOLD) + S(82.0f));
    float h = S(58.0f);
    float x = sw - w - S(24.0f);
    float y = sh - h - S(18.0f) + (1.0f - a) * S(16.0f);

    Color accent = (current.type == TOAST_SUCCESS) ? SUCCESS : (current.type == TOAST_ERROR ? DANGER : PRIMARY);
    unsigned char al = (unsigned char)(255 * a);
    Rectangle r = { x, y, w, h };

    // Bong do nhe + The trang + Thanh mau doc ben trai (giong mau tham chieu)
    RoundRect(Rectangle{ x, y + S(3), w, h }, S(10.0f), Color{ 15, 23, 42, (unsigned char)(28 * a) });
    RoundRect(r, S(10.0f), Color{ 255, 255, 255, al });
    RoundRectLines(r, S(10.0f), 1.0f, WithAlpha(BORDER, al));
    RoundRect(Rectangle{ x, y + S(2), S(5.0f), h - S(4) }, S(2.5f), WithAlpha(accent, al));

    // Vong tron mau + bieu tuong trang ben trong
    float cx = x + S(28.0f), cy = y + h / 2.0f;
    DrawCircle((int)cx, (int)cy, S(13.0f), WithAlpha(accent, al));
    Color whiteAl = Color{ 255, 255, 255, al };
    if (current.type == TOAST_SUCCESS) {
        DrawLineEx(Vector2{ cx - S(5.0f), cy }, Vector2{ cx - S(1.5f), cy + S(4.0f) }, S(2.4f), whiteAl);
        DrawLineEx(Vector2{ cx - S(1.5f), cy + S(4.0f) }, Vector2{ cx + S(5.5f), cy - S(4.0f) }, S(2.4f), whiteAl);
    } else {
        TextCenteredIn(current.type == TOAST_ERROR ? "!" : "i", Rectangle{ cx - S(13), cy - S(13), S(26), S(26) }, S(16.0f), whiteAl, BOLD);
    }
    Text(shown, x + S(50.0f), y + (h - fs) / 2.0f - 1.0f, fs, WithAlpha(TEXT, al), BOLD);
}

}
