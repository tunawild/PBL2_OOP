#include "Theme.h"
#include "DataStructures.h"
#include <cmath>

// =====================================================================
// CÀI ĐẶT HỆ THỐNG THIẾT KẾ GIAO DIỆN (THEME)
// =====================================================================

namespace Theme {

static Font g_fonts[2][2];
static bool g_loaded[2][2] = { { false, false }, { false, false } };
static const int ATLAS_SMALL = 64;
static const int ATLAS_LARGE = 128;

/**
 * @brief Chức năng: Tính hệ số phóng to/thu nhỏ của giao diện theo kích thước cửa sổ hiện tại.
 *        Nhiệm vụ: Giữ bố cục đồng nhất trên mọi màn hình (1280x720, 1920x1080, 2K...) trong biên [0.85, 2.60].
 */
float Scale() {
    float sw = (float)GetScreenWidth();
    float sh = (float)GetScreenHeight();
    float sx = sw / 1100.0f;
    float sy = sh / 630.0f;
    float s = fminf(sx, sy);
    if (s < 0.85f) s = 0.85f;
    if (s > 2.60f) s = 2.60f;
    return s;
}

/**
 * @brief Chức năng: Chuyển đổi giá trị kích thước chuẩn sang pixel thực tế trên màn hình.
 *        Nhiệm vụ: Nhân val với hệ số Scale() và làm tròn số nguyên để vẽ sắc nét.
 */
float S(float val) {
    return floorf(val * Scale() + 0.5f);
}

/**
 * @brief Chức năng: Tạo danh sách toàn bộ mã ký tự Unicode cần thiết cho tiếng Việt và biểu tượng UI.
 *        Nhiệm vụ: Cung cấp tập codepoint cho Raylib LoadFontEx nạp đủ dấu tiếng Việt, mũi tên và ký tự đặc biệt.
 */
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

/**
 * @brief Chức năng: Thử nạp một tệp phông TTF tại đường dẫn path với kích thước atlas size.
 *        Nhiệm vụ: Kiểm tra tệp tồn tại, tạo mipmap và bật bộ lọc bilinear để chữ hiển thị mượt.
 */
static bool tryLoad(Font& out, const char* path, int size, MyVector<int>& cps) {
    if (!FileExists(path)) return false;
    out = LoadFontEx(path, size, cps.begin(), (int)cps.size());
    if (out.texture.id == 0) return false;
    GenTextureMipmaps(&out.texture);
    SetTextureFilter(out.texture, TEXTURE_FILTER_BILINEAR);
    return true;
}

/**
 * @brief Chức năng: Nạp bộ phông chữ tiếng Việt dự phòng theo thứ tự ưu tiên (BeVietnamPro -> Segoe UI -> Arial).
 *        Nhiệm vụ: Đảm bảo ứng dụng luôn có font tiếng Việt chất lượng cao ở cả 2 cỡ atlas Regular và Bold.
 */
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

/**
 * @brief Chức năng: Giải phóng toàn bộ phông chữ đã nạp khỏi bộ nhớ GPU.
 *        Nhiệm vụ: Tránh rò rỉ tài nguyên đồ họa khi đóng cửa sổ ứng dụng.
 */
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

/**
 * @brief Chức năng: Kiểm tra bộ phông chữ đã sẵn sàng hay chưa.
 *        Nhiệm vụ: Trả về cờ g_loaded[REGULAR][0].
 */
bool FontsLoaded() {
    return g_loaded[REGULAR][0];
}

/**
 * @brief Chức năng: Lấy phông chữ phù hợp với độ đậm w và kích thước size.
 *        Nhiệm vụ: Chọn atlas tương ứng và tự động dự phòng về font mặc định nếu chưa tải được.
 */
Font GetFont(FontWeight w, float size) {
    int s = (size <= 48.0f) ? 0 : 1;
    if (g_loaded[w][s]) return g_fonts[w][s];
    if (g_loaded[w][1 - s]) return g_fonts[w][1 - s];
    if (g_loaded[REGULAR][s]) return g_fonts[REGULAR][s];
    return GetFontDefault();
}

/**
 * @brief Chức năng: Tính khoảng cách giữa các ký tự dựa trên cỡ chữ.
 *        Nhiệm vụ: Trả về spacing tối ưu (0.5f cho tiêu đề lớn, 0.25f cho văn bản thường).
 */
static float spacingFor(float size) {
    return (size >= 36.0f) ? 0.5f : 0.25f;
}

/**
 * @brief Chức năng: Đo bề rộng của chuỗi văn bản theo cỡ chữ và độ đậm.
 *        Nhiệm vụ: Gọi MeasureTextEx và trả về chiều rộng theo pixel.
 */
float TextWidth(const string& text, float size, FontWeight w) {
    if (text.empty()) return 0.0f;
    return MeasureTextEx(GetFont(w, size), text.c_str(), size, spacingFor(size)).x;
}

/**
 * @brief Chức năng: Vẽ văn bản tiếng Việt tại tọa độ (x, y).
 *        Nhiệm vụ: Làm tròn tọa độ pixel và gọi DrawTextEx của Raylib.
 */
void Text(const string& text, float x, float y, float size, Color color, FontWeight w) {
    if (text.empty()) return;
    DrawTextEx(GetFont(w, size), text.c_str(), Vector2{ floorf(x), floorf(y) }, size, spacingFor(size), color);
}

/**
 * @brief Chức năng: Vẽ văn bản căn giữa tuyệt đối bên trong hình chữ nhật r.
 *        Nhiệm vụ: Tính tọa độ trung tâm theo chiều ngang/dọc và gọi Theme::Text.
 */
void TextCenteredIn(const string& text, Rectangle r, float size, Color color, FontWeight w) {
    float tw = TextWidth(text, size, w);
    Text(text, r.x + (r.width - tw) / 2.0f, r.y + (r.height - size) / 2.0f - 1.0f, size, color, w);
}

/**
 * @brief Chức năng: Vẽ văn bản căn lề phải tại hoành độ rightX.
 *        Nhiệm vụ: Trừ bề rộng văn bản khỏi rightX rồi vẽ bằng Theme::Text.
 */
void TextRightAligned(const string& text, float rightX, float y, float size, Color color, FontWeight w) {
    Text(text, rightX - TextWidth(text, size, w), y, size, color, w);
}

/**
 * @brief Chức năng: Xóa đúng một ký tự UTF-8 đầy đủ ở cuối chuỗi.
 *        Nhiệm vụ: Lùi qua các byte tiếp nối (10xxxxxx) để tránh làm hỏng chuỗi tiếng Việt khi cắt gọn.
 */
static void popUtf8(string& s) {
    if (s.empty()) return;
    size_t i = s.size() - 1;
    while (i > 0 && (((unsigned char)s[i]) & 0xC0) == 0x80) --i;
    s.erase(i);
}

/**
 * @brief Chức năng: Rút gọn chuỗi sao cho vừa khít chiều rộng maxWidth.
 *        Nhiệm vụ: Cắt bớt ký tự UTF-8 ở cuối và nối thêm dấu ba chấm "…" nếu văn bản tràn khung.
 */
string TextFit(const string& text, float maxWidth, float size, FontWeight w) {
    if (maxWidth <= 0.0f) return "";
    if (TextWidth(text, size, w) <= maxWidth) return text;
    string s = text;
    const string ell = "\xE2\x80\xA6";
    while (!s.empty() && TextWidth(s + ell, size, w) > maxWidth) popUtf8(s);
    return s + ell;
}

/**
 * @brief Chức năng: Ngắt dòng tự động theo từ cho đoạn văn bản nhiều dòng và tùy chọn vẽ lên màn hình.
 *        Nhiệm vụ: Tính chiều cao thực tế cần dùng (khi draw=false) hoặc vẽ từng dòng (khi draw=true).
 */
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

/**
 * @brief Chức năng: Gán lại kênh độ mờ alpha cho một màu Color.
 *        Nhiệm vụ: Trả về bản sao của màu c với c.a = a.
 */
Color WithAlpha(Color c, unsigned char a) {
    c.a = a;
    return c;
}

/**
 * @brief Chức năng: Pha trộn tuyến tính giữa hai màu a và b theo tỷ lệ t.
 *        Nhiệm vụ: Kẹp t vào [0, 1] và nội suy từng kênh R, G, B, A.
 */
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

/**
 * @brief Chức năng: Tính tham số roundness chuẩn hóa của Raylib từ bán kính pixel radius.
 *        Nhiệm vụ: Chuyển đổi radius pixel sang tỷ lệ [0, 1] dựa trên cạnh ngắn hơn của hình chữ nhật r.
 */
static float roundness(Rectangle r, float radius) {
    float m = fminf(r.width, r.height);
    if (m <= 0.0f) return 0.0f;
    float v = (2.0f * radius) / m;
    return (v > 1.0f) ? 1.0f : v;
}

/**
 * @brief Chức năng: Vẽ hình chữ nhật bo góc tô đặc.
 *        Nhiệm vụ: Gọi DrawRectangleRounded với 12 phân đoạn góc mượt.
 */
void RoundRect(Rectangle r, float radius, Color c) {
    DrawRectangleRounded(r, roundness(r, radius), 12, c);
}

/**
 * @brief Chức năng: Vẽ đường viền hình chữ nhật bo góc.
 *        Nhiệm vụ: Gọi DrawRectangleRoundedLinesEx với độ dày thick.
 */
void RoundRectLines(Rectangle r, float radius, float thick, Color c) {
    DrawRectangleRoundedLinesEx(r, roundness(r, radius), 12, thick, c);
}

/**
 * @brief Chức năng: Vẽ bóng đổ 5 lớp mềm phía dưới khung chữ nhật r.
 *        Nhiệm vụ: Tạo cảm giác nổi khối cho thẻ giao diện và hộp thoại.
 */
void Shadow(Rectangle r, float radius, float strength) {
    for (int i = 5; i >= 1; --i) {
        float g = (float)i * S(2.2f);
        Rectangle s = { r.x - g * 0.4f, r.y + S(2.0f) + (float)i * S(1.1f), r.width + g * 0.8f, r.height + g * 0.4f };
        unsigned char a = (unsigned char)fminf(255.0f, (5.0f + (5 - i) * 4.0f) * strength);
        RoundRect(s, radius + g * 0.4f, Color{ 15, 23, 42, a });
    }
}

/**
 * @brief Chức năng: Vẽ thẻ nội dung màu trắng kèm thanh màu đánh dấu trạng thái ở cạnh trái.
 *        Nhiệm vụ: Kết hợp bóng đổ, nền trắng, viền nhạt và thanh đứng màu leftBarColor.
 */
void AccentCard(Rectangle r, Color leftBarColor, float radius) {
    float rad = S(radius);
    Shadow(r, rad, 1.0f);
    RoundRect(r, rad, SURFACE);
    RoundRectLines(r, rad, 1.2f, BORDER_SOFT);
    float barW = S(6.0f);
    RoundRect(Rectangle{ r.x, r.y + S(4.0f), barW, r.height - S(8.0f) }, barW / 2.0f, leftBarColor);
}

}
