#include "UIComponents.h"
#include <cstring>
#include <cmath>
#include <cstdint>

// =====================================================================
// CÀI ĐẶT THƯ VIỆN THÀNH PHẦN GIAO DIỆN (100% ĐIỀU KHIỂN BÀN PHÍM)
// - Vô hiệu hóa chuột, điều hướng không gian 2D bằng phím mũi tên & Tab
// - Kích hoạt bằng Enter / Space, tự động cuộn danh sách theo Focus
// =====================================================================

namespace UI {

using namespace Theme;

/**
 * @struct FocusNode
 * @brief Chức năng: Lưu siêu dữ liệu của một phần tử tương tác đã đăng ký trong khung hình.
 *        Nhiệm vụ: Cung cấp tọa độ 2D, ngữ cảnh vùng cuộn và loại ô nhập để tính bước nhảy Focus.
 */
struct FocusNode {
    unsigned int id;
    Rectangle rect;
    bool isTextBox;
    char* textBuf;
    float* scrollPtr;
    Rectangle clipView;
    float scrollMax;
    bool insideClip;
};

static bool g_inputEnabled = true;
static bool g_arrowNavEnabled = true;
static bool g_activateConsumed = false;
static bool g_hasClip = false;
static Rectangle g_clip = { 0, 0, 0, 0 };

static float* g_activeScrollPtr = nullptr;
static Rectangle g_activeScrollView = { 0, 0, 0, 0 };
static float g_activeScrollMax = 0.0f;

static unsigned int g_focusId = 0;
static bool g_focusSeen = false;
static bool g_focusIsTextBox = false;
static bool g_prevFocusIsTextBox = false;
static char* g_pendingTextFocus = nullptr;
static bool g_requestResetFocus = false;
static MyVector<FocusNode> g_nodes;
static MyVector<FocusNode> g_prevNodes;
static unsigned int g_frame = 0;

/**
 * @struct AnimEntry
 * @brief Chức năng: Lưu trạng thái tiến độ hoạt ảnh chuyển màu của một widget theo khóa định danh.
 *        Nhiệm vụ: Giúp nút bấm, tab và mục menu chuyển màu mượt theo thời gian khung hình.
 */
struct AnimEntry {
    unsigned int key;
    float t;
    unsigned int frame;
};
static MyVector<AnimEntry> g_anim;

/**
 * @brief Chức năng: Băm chuỗi theo thuật toán FNV-1a 32-bit với hạt giống seed.
 *        Nhiệm vụ: Tạo mã định danh ổn định cho từng thành phần giao diện Immediate Mode.
 */
static unsigned int fnvHashStr(const string& s, unsigned int seed = 2166136261u) {
    unsigned int h = seed;
    for (size_t i = 0; i < s.size(); ++i) {
        h ^= (unsigned char)s[i];
        h *= 16777619u;
    }
    return h;
}

/**
 * @brief Chức năng: Tạo mã ID duy nhất cho widget dựa trên loại, nhãn và vị trí logic.
 *        Nhiệm vụ: Giữ ID không đổi khi người dùng cuộn ScrollArea bằng cách bù độ lệch cuộn Y.
 */
static unsigned int hashWidgetId(const string& kind, const string& label, Rectangle r) {
    unsigned int h = fnvHashStr(kind);
    h = fnvHashStr(label, h);
    int qx = (int)floorf(r.x / 8.0f);
    float baseY = r.y;
    if (g_hasClip && g_activeScrollPtr != nullptr) {
        baseY = (r.y - g_activeScrollView.y) + (*g_activeScrollPtr);
    }
    int qy = (int)floorf(baseY / 8.0f);
    h ^= (unsigned int)(qx * 73856093);
    h *= 16777619u;
    h ^= (unsigned int)(qy * 19349663);
    h *= 16777619u;
    if (h == 0) h = 1;
    return h;
}

/**
 * @brief Chức năng: Tạo mã ID duy nhất cho ô nhập TextBox từ địa chỉ bộ nhớ bộ đệm buf.
 *        Nhiệm vụ: Đảm bảo ô nhập giữ vững Focus kể cả khi nội dung hoặc vị trí vẽ thay đổi.
 */
static unsigned int hashTextBoxId(const char* buf) {
    uintptr_t p = (uintptr_t)buf;
    unsigned int h = 2166136261u;
    for (size_t i = 0; i < sizeof(uintptr_t); ++i) {
        h ^= (unsigned int)((p >> (i * 8)) & 0xFFu);
        h *= 16777619u;
    }
    if (h == 0) h = 1;
    return h;
}

/**
 * @brief Chức năng: Cập nhật hệ số hoạt ảnh chuyển tiếp mượt trong đoạn [0, 1] cho widget key.
 *        Nhiệm vụ: Tăng dần về 1 khi target=true (được focus) và giảm dần về 0 khi bỏ focus.
 */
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
    float dt = GetFrameTime() * 10.0f;
    e->t += target ? dt : -dt;
    if (e->t < 0.0f) e->t = 0.0f;
    if (e->t > 1.0f) e->t = 1.0f;
    e->frame = g_frame;
    return e->t;
}

/**
 * @brief Chức năng: Vẽ khung viền sáng nhấp nháy bao quanh phần tử đang nhận Focus bàn phím.
 *        Nhiệm vụ: Giúp người dùng nhận diện rõ vị trí con trỏ điều khiển trên cả nền sáng và nền tối.
 */
static void drawFocusRing(Rectangle r, float radius, bool onDarkBg = false) {
    float pulse = 0.5f + 0.5f * sinf((float)GetTime() * 5.0f);
    Color outerCol = onDarkBg
        ? Color{ 250, 204, 21, (unsigned char)(115 + 65 * pulse) }
        : Color{ 29, 99, 220, (unsigned char)(80 + 55 * pulse) };
    Color innerCol = onDarkBg ? ACCENT : PRIMARY;

    Rectangle outer = { r.x - 3.5f, r.y - 3.5f, r.width + 7.0f, r.height + 7.0f };
    Rectangle inner = { r.x - 1.5f, r.y - 1.5f, r.width + 3.0f, r.height + 3.0f };
    RoundRectLines(outer, radius + 3.0f, 2.5f, outerCol);
    RoundRectLines(inner, radius + 1.5f, 2.2f, innerCol);
}

/**
 * @brief Chức năng: Tự động điều chỉnh độ lệch cuộn để đưa phần tử node vào vùng nhìn thấy.
 *        Nhiệm vụ: Kéo thanh cuộn lên hoặc xuống khi phím mũi tên di chuyển tới mục nằm sát mép khung.
 */
static void autoScrollToNode(const FocusNode& node) {
    if (!node.scrollPtr) return;
    float margin = S(10.0f);
    float topLimit = node.clipView.y + margin;
    float botLimit = node.clipView.y + node.clipView.height - margin;

    if (node.rect.y < topLimit) {
        *node.scrollPtr -= (topLimit - node.rect.y);
    } else if (node.rect.y + node.rect.height > botLimit) {
        *node.scrollPtr += (node.rect.y + node.rect.height - botLimit);
    }
    if (*node.scrollPtr < 0.0f) *node.scrollPtr = 0.0f;
    if (*node.scrollPtr > node.scrollMax) *node.scrollPtr = node.scrollMax;
}

/**
 * @brief Chức năng: Đăng ký một widget vào danh sách điều hướng bàn phím của khung hình hiện tại.
 *        Nhiệm vụ: Kiểm tra phạm vi cắt hình, xử lý trùng ID và trả về true nếu widget này đang giữ Focus.
 */
static bool registerFocusable(unsigned int id, Rectangle r, bool isTextBox, char* textBuf) {
    if (!g_inputEnabled) return false;

    bool inClip = true;
    if (g_hasClip) {
        inClip = (r.y + r.height > g_clip.y + 1.0f) && (r.y < g_clip.y + g_clip.height - 1.0f);
        float margin = S(200.0f);
        bool nearClip = (r.y + r.height > g_clip.y - margin) && (r.y < g_clip.y + g_clip.height + margin);
        if (!nearClip && g_focusId != id && !(g_pendingTextFocus != nullptr && textBuf == g_pendingTextFocus)) {
            return false;
        }
    }

    for (size_t i = 0; i < g_nodes.size(); ++i) {
        if (g_nodes[i].id == id) {
            id = (id * 16777619u) ^ (unsigned int)(i + 17);
            if (id == 0) id = 1;
        }
    }

    FocusNode node;
    node.id = id;
    node.rect = r;
    node.isTextBox = isTextBox;
    node.textBuf = textBuf;
    node.scrollPtr = g_hasClip ? g_activeScrollPtr : nullptr;
    node.clipView = g_activeScrollView;
    node.scrollMax = g_activeScrollMax;
    node.insideClip = inClip;
    g_nodes.push_back(node);

    if (g_pendingTextFocus != nullptr && textBuf == g_pendingTextFocus) {
        g_focusId = id;
        g_pendingTextFocus = nullptr;
    }

    if (g_focusId == id) {
        g_focusSeen = true;
        g_focusIsTextBox = isTextBox;
        return true;
    }
    return false;
}

/**
 * @brief Chức năng: Kiểm tra phím điều hướng vừa nhấn hoặc đang lặp tự động khi giữ phím.
 *        Nhiệm vụ: Cho phép giữ phím mũi tên/Tab/PgUp/PgDn để di chuyển liên tục.
 */
static bool keyStep(int key) {
    return IsKeyPressed(key) || IsKeyPressedRepeat(key);
}

/**
 * @brief Chức năng: Tìm phần tử đích gần nhất theo hướng không gian 2D (Lên/Xuống/Trái/Phải).
 *        Nhiệm vụ: Tính điểm khoảng cách có trọng số ưu tiên phần tử cùng hàng/cùng cột và tránh nhảy vào mục bị che khuất.
 */
static int findSpatialTarget(const MyVector<FocusNode>& nodes, int curIdx, int dirX, int dirY) {
    if (nodes.empty() || curIdx < 0 || curIdx >= (int)nodes.size()) return -1;
    const FocusNode& curNode = nodes[(size_t)curIdx];
    const Rectangle& cr = curNode.rect;
    float cx = cr.x + cr.width * 0.5f;
    float cy = cr.y + cr.height * 0.5f;

    int bestIdx = -1;
    float bestScore = 1e30f;

    for (int i = 0; i < (int)nodes.size(); ++i) {
        if (i == curIdx) continue;
        const FocusNode& cand = nodes[(size_t)i];
        if (cand.scrollPtr != nullptr && !cand.insideClip) {
            if (curNode.scrollPtr != cand.scrollPtr || dirY == 0) continue;
        }

        const Rectangle& tr = cand.rect;
        float tx = tr.x + tr.width * 0.5f;
        float ty = tr.y + tr.height * 0.5f;
        float dx = tx - cx;
        float dy = ty - cy;

        if (dirX > 0 && dx <= 4.0f) continue;
        if (dirX < 0 && dx >= -4.0f) continue;
        if (dirY > 0 && dy <= 4.0f) continue;
        if (dirY < 0 && dy >= -4.0f) continue;

        float score = 0.0f;
        if (dirX != 0) {
            bool overlapY = (tr.y < cr.y + cr.height) && (tr.y + tr.height > cr.y);
            score = fabsf(dx) + (overlapY ? 0.8f : 3.2f) * fabsf(dy);
        } else {
            bool overlapX = (tr.x < cr.x + cr.width) && (tr.x + tr.width > cr.x);
            score = fabsf(dy) + (overlapX ? 0.7f : 2.6f) * fabsf(dx);
        }

        if (score < bestScore) {
            bestScore = score;
            bestIdx = i;
        }
    }
    return bestIdx;
}

/**
 * @brief Chức năng: Đếm số ký tự Unicode UTF-8 trong chuỗi C.
 *        Nhiệm vụ: Xác định đúng số dấu chấm tròn cần hiển thị cho ô mật khẩu.
 */
static int utf8Count(const char* s) {
    int n = 0;
    for (const char* p = s; *p; ++p) {
        if ((((unsigned char)*p) & 0xC0) != 0x80) n++;
    }
    return n;
}

/**
 * @brief Chức năng: Xóa đúng một ký tự UTF-8 ở cuối bộ đệm ký tự buf.
 *        Nhiệm vụ: Xử lý phím Backspace an toàn với tiếng Việt có dấu (UniKey / EVKey).
 */
static void utf8PopBack(char* buf) {
    int len = (int)strlen(buf);
    if (len <= 0) return;
    len--;
    while (len > 0 && (((unsigned char)buf[len]) & 0xC0) == 0x80) len--;
    buf[len] = '\0';
}

/**
 * @brief Chức năng: Xóa đúng một ký tự UTF-8 ở đầu chuỗi s.
 *        Nhiệm vụ: Dịch hiển thị văn bản sang trái khi nội dung gõ dài hơn chiều rộng ô TextBox.
 */
static void utf8PopFront(string& s) {
    if (s.empty()) return;
    size_t i = 1;
    while (i < s.size() && (((unsigned char)s[i]) & 0xC0) == 0x80) i++;
    s.erase(0, i);
}

// =====================================================================
// VÒNG ĐỜI KHUNG HÌNH & ĐIỀU HƯỚNG BÀN PHÍM TOÀN CỤC
// =====================================================================

/**
 * @brief Chức năng: Bắt đầu xử lý khung hình UI và cập nhật tiêu điểm bàn phím theo phím bấm.
 *        Nhiệm vụ: Sao chép danh sách node của frame trước, xử lý Tab/Shift+Tab và 4 phím mũi tên.
 */
void BeginFrame() {
    g_frame++;
    g_activateConsumed = false;
    g_focusSeen = false;
    g_focusIsTextBox = false;
    g_activeScrollPtr = nullptr;
    g_prevNodes = g_nodes;
    g_nodes.clear();

    if (g_requestResetFocus) {
        g_focusId = 0;
        g_prevNodes.clear();
        g_prevFocusIsTextBox = (g_pendingTextFocus != nullptr);
        g_requestResetFocus = false;
    }

    int n = (int)g_prevNodes.size();
    if (!g_inputEnabled) {
        g_prevFocusIsTextBox = false;
    } else if (n > 0) {
        int curIdx = -1;
        for (int i = 0; i < n; ++i) {
            if (g_prevNodes[(size_t)i].id == g_focusId) {
                curIdx = i;
                break;
            }
        }
        if (curIdx < 0) {
            curIdx = 0;
            g_focusId = g_prevNodes[0].id;
        }

        int nextIdx = -1;
        bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);

        if (keyStep(KEY_TAB)) {
            bool back = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
            int step = back ? -1 : 1;
            int cand = curIdx;
            for (int tries = 0; tries < n; ++tries) {
                cand = (cand + step + n) % n;
                const FocusNode& fn = g_prevNodes[(size_t)cand];
                if (fn.scrollPtr == nullptr || fn.insideClip || fn.scrollPtr == g_prevNodes[(size_t)curIdx].scrollPtr) {
                    nextIdx = cand;
                    break;
                }
            }
        } else if (g_arrowNavEnabled && !ctrl) {
            if (keyStep(KEY_RIGHT))     nextIdx = findSpatialTarget(g_prevNodes, curIdx, 1, 0);
            else if (keyStep(KEY_LEFT)) nextIdx = findSpatialTarget(g_prevNodes, curIdx, -1, 0);
            else if (keyStep(KEY_DOWN)) nextIdx = findSpatialTarget(g_prevNodes, curIdx, 0, 1);
            else if (keyStep(KEY_UP))   nextIdx = findSpatialTarget(g_prevNodes, curIdx, 0, -1);
        }

        if (nextIdx >= 0 && nextIdx < n && nextIdx != curIdx) {
            curIdx = nextIdx;
            g_focusId = g_prevNodes[(size_t)nextIdx].id;
            autoScrollToNode(g_prevNodes[(size_t)nextIdx]);
        }
        g_prevFocusIsTextBox = g_prevNodes[(size_t)curIdx].isTextBox;
    } else {
        g_prevFocusIsTextBox = (g_pendingTextFocus != nullptr);
    }
}

/**
 * @brief Chức năng: Hoàn tất xử lý khung hình UI và thu gom bộ đệm hoạt ảnh không còn dùng.
 *        Nhiệm vụ: Tự chọn lại phần tử focus hiển thị đầu tiên nếu phần tử cũ đã biến mất.
 */
void EndFrame() {
    if ((!g_focusSeen || g_focusId == 0) && !g_nodes.empty()) {
        size_t pick = 0;
        for (size_t i = 0; i < g_nodes.size(); ++i) {
            if (g_nodes[i].insideClip) { pick = i; break; }
        }
        g_focusId = g_nodes[pick].id;
        g_focusIsTextBox = g_nodes[pick].isTextBox;
        g_prevFocusIsTextBox = g_nodes[pick].isTextBox;
    }

    if (g_frame % 60 == 0 && g_anim.size() > 0) {
        MyVector<AnimEntry> keep;
        for (auto& a : g_anim) {
            if (g_frame - a.frame < 5) keep.push_back(a);
        }
        g_anim = keep;
    }
}

/**
 * @brief Chức năng: Bật/tắt nhận bàn phím của hệ thống widget.
 *        Nhiệm vụ: Cập nhật cờ toàn cục g_inputEnabled.
 */
void SetInputEnabled(bool enabled) { g_inputEnabled = enabled; }

/**
 * @brief Chức năng: Đọc trạng thái cho phép nhận bàn phím hiện tại.
 *        Nhiệm vụ: Trả về g_inputEnabled.
 */
bool InputEnabled() { return g_inputEnabled; }

/**
 * @brief Chức năng: Bật/tắt điều hướng focus bằng phím mũi tên.
 *        Nhiệm vụ: Cập nhật cờ g_arrowNavEnabled.
 */
void SetArrowNavEnabled(bool enabled) { g_arrowNavEnabled = enabled; }

/**
 * @brief Chức năng: Kiểm tra có ô nhập TextBox nào đang được focus hay không.
 *        Nhiệm vụ: Trả về true nếu frame hiện tại hoặc frame ngay trước đang focus TextBox.
 */
bool IsAnyTextBoxFocused() { return g_focusIsTextBox || g_prevFocusIsTextBox; }

/**
 * @brief Chức năng: Yêu cầu xóa sạch và khởi tạo lại tiêu điểm bàn phím.
 *        Nhiệm vụ: Bật cờ g_requestResetFocus và đặt g_focusId về 0.
 */
void ResetFocus() {
    g_requestResetFocus = true;
    g_focusId = 0;
    g_focusIsTextBox = false;
    g_prevFocusIsTextBox = false;
    g_pendingTextFocus = nullptr;
}

/**
 * @brief Chức năng: Đánh dấu sự kiện kích hoạt Enter/Space trong frame này đã được tiêu thụ.
 *        Nhiệm vụ: Đặt g_activateConsumed = true.
 */
void ConsumeActivation() { g_activateConsumed = true; }

/**
 * @brief Chức năng: Mở vùng cắt hình hiển thị Scissor Mode.
 *        Nhiệm vụ: Lưu lại hình chữ nhật cắt g_clip và gọi BeginScissorMode của Raylib.
 */
void BeginClip(Rectangle r) {
    g_hasClip = true;
    g_clip = r;
    BeginScissorMode((int)r.x, (int)r.y, (int)r.width, (int)r.height);
}

/**
 * @brief Chức năng: Đóng vùng cắt hình hiển thị Scissor Mode.
 *        Nhiệm vụ: Gọi EndScissorMode và xóa ngữ cảnh cuộn hiện hành.
 */
void EndClip() {
    g_hasClip = false;
    g_activeScrollPtr = nullptr;
    EndScissorMode();
}

/**
 * @brief Chức năng: Tắt hoàn toàn tương tác trỏ chuột trong ứng dụng.
 *        Nhiệm vụ: Luôn trả về false theo thiết kế thuần bàn phím 100%.
 */
bool MouseIn(Rectangle r) {
    (void)r;
    return false;
}

/**
 * @brief Chức năng: Kiểm tra một thẻ danh sách có đang được focus hay không.
 *        Nhiệm vụ: So sánh mã băm của thẻ với g_focusId.
 */
bool IsItemFocused(Rectangle r, const string& tag) {
    unsigned int id = hashWidgetId("card", tag, r);
    return (g_focusId == id);
}

/**
 * @brief Chức năng: Đăng ký và xử lý sự kiện chọn trên một thẻ/vùng tương tác bằng bàn phím.
 *        Nhiệm vụ: Vẽ viền Focus Ring khi được chọn và trả về true khi nhấn Enter hoặc Space.
 */
bool Clicked(Rectangle r) {
    unsigned int id = hashWidgetId("card", "item", r);
    bool focused = registerFocusable(id, r, false, nullptr);
    if (focused) {
        drawFocusRing(r, S(9.0f), false);
        if (!g_activateConsumed && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE))) {
            g_activateConsumed = true;
            return true;
        }
    }
    return false;
}

// =====================================================================
// NÚT BẤM (FOCUS BÀN PHÍM + ENTER/SPACE)
// =====================================================================

/**
 * @brief Chức năng: Vẽ và xử lý tương tác bàn phím cho một nút bấm.
 *        Nhiệm vụ: Chọn màu theo style, xử lý trạng thái disabled/focused/pressed và trả về true khi kích hoạt.
 */
bool Button(Rectangle r, const string& label, ButtonStyle style, bool disabled, float fontSize) {
    if (fontSize <= 0.0f) fontSize = S(16.0f);
    unsigned int id = hashWidgetId("btn", label, r);
    bool focused = (!disabled) && registerFocusable(id, r, false, nullptr);
    bool pressed = focused && (IsKeyDown(KEY_ENTER) || IsKeyDown(KEY_KP_ENTER) || IsKeyDown(KEY_SPACE));
    float t = animate(id, focused);

    Color base, hov, txt, border = BLANK;
    bool darkBg = true;
    switch (style) {
        case BTN_SECONDARY: base = SURFACE; hov = SURFACE_ALT; txt = TEXT; border = BORDER; darkBg = false; break;
        case BTN_ACCENT:    base = ACCENT; hov = ACCENT_HOVER; txt = PRIMARY_DARK; darkBg = false; break;
        case BTN_SUCCESS:   base = SUCCESS; hov = Color{ 21, 128, 61, 255 }; txt = WHITE; break;
        case BTN_WARNING:   base = WARNING; hov = Color{ 180, 83, 9, 255 }; txt = WHITE; break;
        case BTN_DANGER:    base = DANGER; hov = Color{ 185, 28, 28, 255 }; txt = WHITE; break;
        case BTN_GHOST:     base = Color{ 0, 0, 0, 0 }; hov = WithAlpha(PRIMARY_SOFT, 200); txt = PRIMARY; darkBg = false; break;
        default:            base = PRIMARY; hov = PRIMARY_HOVER; txt = WHITE; break;
    }
    if (style == BTN_SECONDARY && focused) { border = PRIMARY; }

    Color bg = LerpColor(base, hov, t);
    Rectangle dr = r;
    if (pressed) { dr.y += 1.0f; bg = LerpColor(bg, BLACK, 0.08f); }
    if (disabled) { bg = BORDER_SOFT; txt = TEXT_MUTED; border = BLANK; }

    float rad = S(RADIUS);
    if (style != BTN_GHOST && !disabled && !pressed) {
        RoundRect(Rectangle{ dr.x, dr.y + S(2.0f), dr.width, dr.height }, rad, Color{ 15, 23, 42, (unsigned char)(14 + 14 * t) });
    }
    RoundRect(dr, rad, bg);
    if (border.a > 0) RoundRectLines(dr, rad, 1.5f, border);
    if (focused) drawFocusRing(dr, rad, darkBg);

    string shown = TextFit(label, r.width - S(14.0f), fontSize, BOLD);
    TextCenteredIn(shown, dr, fontSize, txt, BOLD);

    if (focused && !g_activateConsumed &&
        (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE))) {
        g_activateConsumed = true;
        return true;
    }
    return false;
}

// =====================================================================
// Ô NHẬP LIỆU & CHECKBOX (100% BÀN PHÍM + HỖ TRỢ BỘ GÕ TIẾNG VIỆT)
// =====================================================================

/**
 * @brief Chức năng: Đặt Focus bàn phím trực tiếp vào ô nhập sử dụng bộ đệm buf.
 *        Nhiệm vụ: Lưu g_pendingTextFocus và đồng bộ các cờ focus văn bản.
 */
void FocusTextBox(char* buf) {
    g_pendingTextFocus = buf;
    g_focusId = hashTextBoxId(buf);
    g_focusSeen = true;
    g_focusIsTextBox = true;
    g_prevFocusIsTextBox = true;
}

/**
 * @brief Chức năng: Xóa trạng thái Focus hiện tại của hệ thống UI.
 *        Nhiệm vụ: Đặt g_focusId = 0 và tắt các cờ focus ô nhập.
 */
void ClearFocus() {
    g_pendingTextFocus = nullptr;
    g_focusId = 0;
    g_focusIsTextBox = false;
    g_prevFocusIsTextBox = false;
}

/**
 * @brief Chức năng: Kiểm tra ô nhập ứng với bộ đệm buf có đang được Focus hay không.
 *        Nhiệm vụ: Đối chiếu mã băm địa chỉ buf với g_focusId.
 */
bool IsFocused(const char* buf) {
    return buf != nullptr && g_focusId == hashTextBoxId(buf);
}

/**
 * @brief Chức năng: Vẽ và xử lý nhập liệu cho ô TextBox (hỗ trợ tiếng Việt UniKey/EVKey, Ctrl+C/V/Backspace).
 *        Nhiệm vụ: Xử lý toàn bộ hàng đợi phím Backspace trước GetCharPressed(), hiển thị dấu chấm nếu là mật khẩu
 *        và trả về true khi người dùng nhấn Enter.
 */
bool TextBox(Rectangle r, char* buf, int bufSize, const string& placeholder,
             int flags, bool revealPassword, bool hasError, float fontSize) {
    if (fontSize <= 0.0f) fontSize = S(16.5f);
    unsigned int id = hashTextBoxId(buf);
    bool focused = registerFocusable(id, r, true, buf);
    bool numeric = (flags & TB_NUMERIC) != 0;
    bool submitted = false;

    if (focused && g_inputEnabled) {
        bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);

        int bsCount = 0;
        int k = GetKeyPressed();
        while (k != 0) {
            if (k == KEY_BACKSPACE) {
                bsCount++;
            } else if (k == KEY_ENTER || k == KEY_KP_ENTER) {
                submitted = true;
                g_activateConsumed = true;
            }
            k = GetKeyPressed();
        }

        if (ctrl && (bsCount > 0 || IsKeyPressed(KEY_BACKSPACE))) {
            buf[0] = '\0';
        } else {
            for (int b = 0; b < bsCount; ++b) utf8PopBack(buf);
            if (bsCount == 0 && IsKeyPressedRepeat(KEY_BACKSPACE)) {
                utf8PopBack(buf);
            }
        }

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
    Color border = hasError ? DANGER : (focused ? PRIMARY : BORDER);
    RoundRect(r, rad, SURFACE);
    RoundRectLines(r, rad, focused ? 2.4f : 1.4f, border);
    if (focused) drawFocusRing(r, rad, false);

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

/**
 * @brief Chức năng: Vẽ hộp kiểm Checkbox và đổi trạng thái khi nhấn Enter/Space.
 *        Nhiệm vụ: Hiển thị dấu tích xanh khi bật, khung focus khi đang chọn và trả về true khi đổi trạng thái.
 */
bool Checkbox(float x, float y, bool& checked, const string& label, float fontSize) {
    float sfs = S(fontSize);
    float boxSz = S(18.0f);
    float tw = TextWidth(label, sfs, REGULAR);
    Rectangle hit = { x, y, boxSz + S(10.0f) + tw, fmaxf(boxSz, sfs) + S(6.0f) };
    unsigned int id = hashWidgetId("chk", label, hit);
    bool focused = registerFocusable(id, hit, false, nullptr);

    if (focused) {
        Rectangle hl = { hit.x - S(6.0f), hit.y - S(2.0f), hit.width + S(12.0f), hit.height + S(4.0f) };
        RoundRect(hl, S(6.0f), PRIMARY_SOFT);
        drawFocusRing(hl, S(6.0f), false);
    }

    Rectangle box = { x, y + (hit.height - boxSz) / 2.0f, boxSz, boxSz };
    if (checked) {
        RoundRect(box, S(4.0f), PRIMARY);
        float cx = box.x + boxSz * 0.5f;
        float cy = box.y + boxSz * 0.52f;
        DrawLineEx(Vector2{ cx - S(4.5f), cy }, Vector2{ cx - S(1.2f), cy + S(3.5f) }, S(2.2f), WHITE);
        DrawLineEx(Vector2{ cx - S(1.2f), cy + S(3.5f) }, Vector2{ cx + S(5.0f), cy - S(3.5f) }, S(2.2f), WHITE);
    } else {
        RoundRect(box, S(4.0f), SURFACE);
        RoundRectLines(box, S(4.0f), 1.5f, focused ? PRIMARY : BORDER);
    }
    Text(label, x + boxSz + S(8.0f), y + (hit.height - sfs) / 2.0f - 1.0f, sfs, focused ? TEXT : TEXT_SECONDARY, focused ? BOLD : REGULAR);

    if (focused && !g_activateConsumed &&
        (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE))) {
        checked = !checked;
        g_activateConsumed = true;
        return true;
    }
    return false;
}

// =====================================================================
// CARD, BADGE, LEGEND DOT, PROGRESS BAR, SORT, TAB, SIDEBAR NAV
// =====================================================================

/**
 * @brief Chức năng: Vẽ thẻ nền bo tròn có viền nhẹ và bóng đổ tùy chọn.
 *        Nhiệm vụ: Tạo khung chứa nhất quán cho các khu vực giao diện.
 */
void Card(Rectangle r, float radius, Color bg, bool shadow) {
    float rad = S(radius);
    if (shadow) Shadow(r, rad, 1.0f);
    RoundRect(r, rad, bg);
    RoundRectLines(r, rad, 1.1f, BORDER_SOFT);
}

/**
 * @brief Chức năng: Tính chiều rộng cần thiết của một Badge dựa theo nội dung và cỡ chữ.
 *        Nhiệm vụ: Hỗ trợ tính tọa độ căn lề trước khi vẽ Badge.
 */
float BadgeWidth(const string& text, float fontSize) {
    if (fontSize <= 0.0f) fontSize = S(14.5f);
    return TextWidth(text, fontSize, BOLD) + S(22.0f);
}

/**
 * @brief Chức năng: Vẽ nhãn trạng thái bo tròn hoàn toàn ở tọa độ (x, y).
 *        Nhiệm vụ: Hiển thị trạng thái màu sắc nổi bật và trả về tổng chiều rộng kèm lề phải.
 */
float Badge(float x, float y, const string& text, Color fg, Color bg, float fontSize) {
    if (fontSize <= 0.0f) fontSize = S(14.5f);
    float w = BadgeWidth(text, fontSize);
    float h = fontSize + S(10.0f);
    Rectangle r = { x, y, w, h };
    RoundRect(r, h / 2.0f, bg);
    TextCenteredIn(text, r, fontSize, fg, BOLD);
    return w + S(8.0f);
}

/**
 * @brief Chức năng: Vẽ chấm tròn màu và chữ chú thích trên cùng một dòng.
 *        Nhiệm vụ: Minh họa chú thích mã màu trạng thái và trả về bước dịch ngang kế tiếp.
 */
float LegendDot(float x, float y, Color dotColor, const string& label, float fontSize) {
    float sfs = S(fontSize);
    float r = S(5.5f);
    DrawCircle((int)(x + r), (int)(y + sfs / 2.0f), r, dotColor);
    Text(label, x + 2.0f * r + S(6.0f), y, sfs, TEXT_SECONDARY, REGULAR);
    return 2.0f * r + S(6.0f) + TextWidth(label, sfs, REGULAR) + S(18.0f);
}

/**
 * @brief Chức năng: Vẽ thanh tiến trình theo tỷ lệ t trong đoạn [0, 1].
 *        Nhiệm vụ: Vẽ nền bg và thanh lấp đầy fill bo tròn hai đầu.
 */
void ProgressBar(Rectangle r, float t, Color fill, Color bg) {
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    RoundRect(r, r.height / 2.0f, bg);
    if (t > 0.0f) {
        float w = fmaxf(r.height, r.width * t);
        RoundRect(Rectangle{ r.x, r.y, w, r.height }, r.height / 2.0f, fill);
    }
}

/**
 * @brief Chức năng: Vẽ tam giác hai mặt tránh lỗi ẩn mặt do thứ tự đỉnh (winding order).
 *        Nhiệm vụ: Hỗ trợ vẽ mũi tên sắp xếp rõ nét ở mọi chiều.
 */
static void triangle(Vector2 a, Vector2 b, Vector2 c, Color col) {
    DrawTriangle(a, b, c, col);
    DrawTriangle(a, c, b, col);
}

/**
 * @brief Chức năng: Vẽ biểu tượng mũi tên chỉ trạng thái sắp xếp (tăng / giảm / chưa sắp xếp).
 *        Nhiệm vụ: Hiển thị tam giác hướng lên, xuống hoặc cặp tam giác mờ tại (cx, cy).
 */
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

/**
 * @brief Chức năng: Vẽ nút sắp xếp kèm biểu tượng hướng sắp xếp và xử lý kích hoạt bàn phím.
 *        Nhiệm vụ: Làm nổi bật khi đang hoạt động hoặc focus, trả về true khi nhấn Enter/Space.
 */
bool SortButton(Rectangle r, const string& label, int state) {
    unsigned int id = hashWidgetId("sort", label, r);
    bool focused = registerFocusable(id, r, false, nullptr);
    float t = animate(id, focused);
    bool active = (state != 0);
    Color bg = active ? PRIMARY_SOFT : LerpColor(SURFACE, SURFACE_ALT, t);
    Color bd = (active || focused) ? PRIMARY : BORDER;
    float rad = S(RADIUS);
    RoundRect(r, rad, bg);
    RoundRectLines(r, rad, 1.4f, bd);
    if (focused) drawFocusRing(r, rad, false);
    float fs = S(15.5f);
    float tw = TextWidth(label, fs, BOLD);
    float totalW = tw + S(20.0f);
    float x = r.x + (r.width - totalW) / 2.0f;
    Text(label, x, r.y + (r.height - fs) / 2.0f - 1.0f, fs, (active || focused) ? PRIMARY : TEXT_SECONDARY, BOLD);
    SortArrow(x + tw + S(12.0f), r.y + r.height / 2.0f, state, (active || focused) ? PRIMARY : TEXT_SECONDARY);
    if (focused && !g_activateConsumed &&
        (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE))) {
        g_activateConsumed = true;
        return true;
    }
    return false;
}

/**
 * @brief Chức năng: Vẽ nút chuyển thẻ Tab có thanh gạch dưới khi đang chọn.
 *        Nhiệm vụ: Hỗ trợ chuyển đổi nhóm hiển thị bằng bàn phím.
 */
bool TabButton(Rectangle r, const string& label, bool selected) {
    unsigned int id = hashWidgetId("tab", label, r);
    bool focused = registerFocusable(id, r, false, nullptr);
    float t = animate(id, focused || selected);
    float fs = S(16.5f);
    if (!selected && t > 0.0f) RoundRect(Rectangle{ r.x, r.y + S(5), r.width, r.height - S(10) }, S(RADIUS), WithAlpha(PRIMARY_SOFT, (unsigned char)(160 * t)));
    TextCenteredIn(TextFit(label, r.width - S(14), fs, BOLD), r, fs, selected ? PRIMARY : LerpColor(TEXT_SECONDARY, PRIMARY, t * 0.6f), BOLD);
    if (selected) RoundRect(Rectangle{ r.x + S(12), r.y + r.height - S(4), r.width - S(24), S(4) }, S(2.0f), PRIMARY);
    if (focused) drawFocusRing(r, S(RADIUS), false);
    if (focused && !g_activateConsumed &&
        (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE))) {
        g_activateConsumed = true;
        return true;
    }
    return false;
}

/**
 * @brief Chức năng: Vẽ mục điều hướng trên Sidebar nền tối.
 *        Nhiệm vụ: Tô nền xanh chủ đạo khi đang chọn, vẽ khung vàng khi focus và trả về true khi kích hoạt.
 */
bool NavItem(Rectangle r, const string& label, bool selected) {
    unsigned int id = hashWidgetId("nav", label, r);
    bool focused = registerFocusable(id, r, false, nullptr);
    float t = animate(id, focused);
    Color bg = selected ? PRIMARY : WithAlpha(SIDEBAR_HOVER, (unsigned char)(255 * t));
    RoundRect(r, S(10.0f), bg);
    if (focused) drawFocusRing(r, S(10.0f), true);
    float fs = S(16.5f);
    Text(TextFit(label, r.width - S(32), fs, BOLD), r.x + S(18), r.y + (r.height - fs) / 2.0f - 1.0f, fs,
         selected ? WHITE : LerpColor(SIDEBAR_TEXT, WHITE, t), (selected || focused) ? BOLD : REGULAR);
    if (focused && !g_activateConsumed &&
        (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE))) {
        g_activateConsumed = true;
        return true;
    }
    return false;
}

/**
 * @brief Chức năng: Xử lý cuộn dọc bằng bàn phím và vẽ thanh trượt Scrollbar cho khung nhìn view.
 *        Nhiệm vụ: Tiếp nhận PgUp/PgDn/Ctrl+Up/Ctrl+Down/Home/End, kẹp scroll vào [0, maxScroll] và lưu ngữ cảnh tự cuộn.
 */
void ScrollArea(Rectangle view, float contentHeight, float& scroll) {
    float maxScroll = contentHeight - view.height;
    if (maxScroll < 0.0f) maxScroll = 0.0f;

    if (g_inputEnabled) {
        float pageStep = fmaxf(S(140.0f), view.height * 0.65f);
        bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
        if (keyStep(KEY_PAGE_DOWN)) scroll += pageStep;
        if (keyStep(KEY_PAGE_UP))   scroll -= pageStep;
        if (ctrl && keyStep(KEY_DOWN)) scroll += S(60.0f);
        if (ctrl && keyStep(KEY_UP))   scroll -= S(60.0f);
        if (!IsAnyTextBoxFocused() && IsKeyPressed(KEY_HOME)) scroll = 0.0f;
        if (!IsAnyTextBoxFocused() && IsKeyPressed(KEY_END))  scroll = maxScroll;
    }

    if (scroll < 0.0f) scroll = 0.0f;
    if (scroll > maxScroll) scroll = maxScroll;

    g_activeScrollPtr = &scroll;
    g_activeScrollView = view;
    g_activeScrollMax = maxScroll;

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

/**
 * @brief Chức năng: Vẽ nhãn trường nhập liệu kèm ký hiệu '*' đỏ nếu bắt buộc.
 *        Nhiệm vụ: Chuẩn hóa kiểu chữ tiêu đề các ô nhập trên toàn bộ biểu mẫu.
 */
void FieldLabel(float x, float y, const string& label, bool required) {
    float fs = S(15.5f);
    Text(label, x, y, fs, TEXT, BOLD);
    if (required) {
        Text("*", x + TextWidth(label, fs, BOLD) + S(4.0f), y, fs, DANGER, BOLD);
    }
}

/**
 * @brief Chức năng: Vẽ thông báo lỗi kiểm tra hợp lệ phía dưới ô nhập liệu.
 *        Nhiệm vụ: Chỉ vẽ khi chuỗi error không rỗng với màu DANGER nổi bật.
 */
void FieldError(float x, float y, const string& error) {
    if (!error.empty()) Text(error, x, y, S(14.0f), DANGER, BOLD);
}

// =====================================================================
// THANH HƯỚNG DẪN PHÍM TẮT Ở ĐÁY MÀN HÌNH
// =====================================================================

/**
 * @brief Chức năng: Tính chiều cao thực tế của thanh hướng dẫn phím tắt ở đáy cửa sổ.
 *        Nhiệm vụ: Trả về S(28.0f).
 */
float HelpBarHeight() {
    return S(28.0f);
}

/**
 * @brief Chức năng: Vẽ thanh hướng dẫn phím tắt cố định dọc theo cạnh dưới cửa sổ.
 *        Nhiệm vụ: Hiển thị chuỗi hướng dẫn text căn giữa trên nền tối tương phản cao.
 */
void DrawHelpBar(const string& text) {
    float sw = (float)GetScreenWidth();
    float sh = (float)GetScreenHeight();
    float h = HelpBarHeight();
    float y = sh - h;
    DrawRectangle(0, (int)y, (int)sw, (int)h, Color{ 15, 23, 42, 248 });
    DrawRectangle(0, (int)y, (int)sw, 1, Color{ 51, 65, 85, 255 });
    float fs = S(12.5f);
    TextCenteredIn(TextFit(text, sw - S(28.0f), fs, REGULAR), Rectangle{ 0, y, sw, h }, fs, Color{ 203, 213, 225, 255 }, REGULAR);
}

// =====================================================================
// HỘP THOẠI (MODAL / XÁC NHẬN)
// =====================================================================

/**
 * @brief Chức năng: Phủ lớp màn tối bán trong suốt lên toàn màn hình.
 *        Nhiệm vụ: Làm nổi bật hộp thoại Modal đang mở ở lớp trên cùng.
 */
void Backdrop() {
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{ 15, 23, 42, 155 });
}

/**
 * @brief Chức năng: Vẽ khung hộp thoại Modal căn giữa màn hình kèm thanh nhấn màu và tiêu đề.
 *        Nhiệm vụ: Tính khung nội dung hợp lệ (không tràn cửa sổ) và trả về vùng vẽ bên trong.
 */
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

/**
 * @brief Chức năng: Hiển thị hộp thoại xác nhận với tiêu đề, thông điệp ngắt dòng tự động và 2 nút hành động.
 *        Nhiệm vụ: Trả về 1 nếu xác nhận, 2 nếu hủy/nhấn Esc, 0 nếu chưa chọn.
 */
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
    if (Button(Rectangle{ c.x + c.width - 2 * bw - S(12), by, bw, btnH }, cancelLabel, BTN_SECONDARY, false, S(16.0f))) res = 2;
    if (Button(Rectangle{ c.x + c.width - bw, by, bw, btnH }, okLabel, danger ? BTN_DANGER : BTN_PRIMARY, false, S(16.0f))) res = 1;
    if (res == 0 && IsKeyPressed(KEY_ESCAPE)) res = 2;
    return res;
}

// =====================================================================
// BẢNG DỮ LIỆU (HEADER ĐẬM, DÒNG XEN KẼ, CẮT TỈA VÙNG NHÌN O(k))
// =====================================================================

/**
 * @brief Chức năng: Khởi tạo bảng dữ liệu và tính kích thước/vị trí từng cột theo trọng số.
 *        Nhiệm vụ: Chuẩn bị mảng colX, colW cho tối đa 16 cột trước khi gọi Table::Begin.
 */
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

/**
 * @brief Chức năng: Thiết lập cột đang hiển thị mũi tên sắp xếp.
 *        Nhiệm vụ: Lưu sortCol và sortState để vẽ mũi tên trên tiêu đề cột trong Table::Begin.
 */
void Table::SetSortIndicator(int col, int state) {
    sortCol = col;
    sortState = state;
}

/**
 * @brief Chức năng: Vẽ khung bảng, tiêu đề cột, xử lý cuộn và tính phạm vi dòng hiển thị (Viewport Culling).
 *        Nhiệm vụ: Vẽ nền xen kẽ chỉ cho các dòng nằm trong [firstRow, lastRow] đạt độ phức tạp O(k).
 */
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

    if (rowCount > 0 && rowH > 0.0f) {
        firstRow = (int)floorf((scroll - 4.0f - rowH) / rowH) - 1;
        if (firstRow < 0) firstRow = 0;
        lastRow = (int)ceilf((scroll + body.height) / rowH) + 1;
        if (lastRow >= rowCount) lastRow = rowCount - 1;
    } else {
        firstRow = 0;
        lastRow = -1;
    }

    for (int r = firstRow; r <= lastRow; ++r) {
        float y = body.y + 4.0f + r * rowH - scroll;
        Rectangle rr = { body.x, y, body.width - S(8.0f), rowH };
        Color bg = (r % 2 == 0) ? SURFACE : SURFACE_ALT;
        DrawRectangleRec(rr, bg);
        DrawRectangle((int)(rr.x + S(12)), (int)(rr.y + rowH - 1), (int)(rr.width - S(24)), 1, BORDER_SOFT);
    }
}

/**
 * @brief Chức năng: Kiểm tra dòng thứ row có đang hiển thị trên khung nhìn bảng hay không.
 *        Nhiệm vụ: Trả về true nếu row thuộc đoạn [firstRow, lastRow].
 */
bool Table::IsRowVisible(int row) const {
    return row >= firstRow && row <= lastRow;
}

/**
 * @brief Chức năng: Tính khung tọa độ màn hình của một ô dữ liệu (row, col).
 *        Nhiệm vụ: Trừ độ lệch cuộn hiện tại để trả về vị trí vẽ chính xác của ô.
 */
Rectangle Table::CellRect(int row, int col) const {
    float s = scrollPtr ? *scrollPtr : 0.0f;
    if (col < 0) col = 0;
    if (col >= nCols) col = nCols - 1;
    return Rectangle{ colX[col], body.y + 4.0f + row * rowH - s, colW[col], rowH };
}

/**
 * @brief Chức năng: Vẽ văn bản vào một ô bảng dữ liệu (row, col).
 *        Nhiệm vụ: Bỏ qua nếu dòng ngoài khung nhìn, cắt gọn chữ vừa cột và căn lề theo cấu hình.
 */
void Table::Cell(int row, int col, const string& text, Color c, FontWeight w, float fs) {
    if (!IsRowVisible(row)) return;
    float sfs = S(fs);
    Rectangle cr = CellRect(row, col);
    string t = TextFit(text, cr.width - (cols[col].alignRight ? S(18.0f) : S(8.0f)), sfs, w);
    float ty = cr.y + (cr.height - sfs) / 2.0f - 1.0f;
    if (cols[col].alignRight) TextRightAligned(t, cr.x + cr.width - S(16.0f), ty, sfs, c, w);
    else Text(t, cr.x, ty, sfs, c, w);
}

/**
 * @brief Chức năng: Vẽ thông điệp trạng thái trống căn giữa trong thân bảng.
 *        Nhiệm vụ: Thông báo khi danh sách rỗng hoặc không tìm thấy bản ghi khớp bộ lọc.
 */
void Table::EmptyMessage(const string& msg) {
    TextCenteredIn(msg, Rectangle{ body.x, body.y, body.width, fminf(body.height, S(140.0f)) }, S(17.0f), TEXT_SECONDARY, BOLD);
}

/**
 * @brief Chức năng: Kết thúc phiên vẽ thân bảng dữ liệu.
 *        Nhiệm vụ: Đóng vùng cắt hình EndClip().
 */
void Table::End() {
    EndClip();
}

// =====================================================================
// THÔNG BÁO TOAST (HÀNG ĐỢI VÒNG MYQUEUE<TOASTITEM> - FIFO O(1))
// =====================================================================

/**
 * @brief Chức năng: Khởi tạo bộ quản lý thông báo Toast ở trạng thái nghỉ.
 *        Nhiệm vụ: Đặt active = false và cấu hình mục mặc định.
 */
ToastManager::ToastManager() : current{ "", TOAST_INFO, 3.8 }, startTime(0.0), active(false) {}

/**
 * @brief Chức năng: Yêu cầu hiển thị một thông báo nổi Toast mới.
 *        Nhiệm vụ: Hiển thị ngay nếu đang rảnh, làm mới thời gian nếu trùng nội dung, hoặc đưa vào MyQueue tối đa 4 mục.
 */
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

/**
 * @brief Chức năng: Vẽ thông báo Toast đang hoạt động ở góc dưới bên phải cửa sổ.
 *        Nhiệm vụ: Tính hiệu ứng mờ dần ở 0.4 giây cuối và tự động lấy thông báo kế tiếp từ hàng đợi FIFO.
 */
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
    float y = sh - HelpBarHeight() - h - S(12.0f) + (1.0f - a) * S(16.0f);

    Color accent = (current.type == TOAST_SUCCESS) ? SUCCESS : (current.type == TOAST_ERROR ? DANGER : PRIMARY);
    unsigned char al = (unsigned char)(255 * a);
    Rectangle r = { x, y, w, h };

    RoundRect(Rectangle{ x, y + S(3), w, h }, S(10.0f), Color{ 15, 23, 42, (unsigned char)(28 * a) });
    RoundRect(r, S(10.0f), Color{ 255, 255, 255, al });
    RoundRectLines(r, S(10.0f), 1.0f, WithAlpha(BORDER, al));
    RoundRect(Rectangle{ x, y + S(2), S(5.0f), h - S(4) }, S(2.5f), WithAlpha(accent, al));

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
