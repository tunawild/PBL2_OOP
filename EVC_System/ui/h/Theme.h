#pragma once
#include "raylib.h"
#include <string>

using namespace std;

// =====================================================================
// TẦNG GIAO DIỆN (PRESENTATION / UI LAYER) - HỆ THỐNG THIẾT KẾ (THEME)
// - Hệ quy chiếu chuẩn tự động co giãn tỷ lệ 1:1 theo kích thước cửa sổ
// - Phông chữ TTF hỗ trợ đầy đủ tiếng Việt có dấu (Regular / Bold)
// =====================================================================

/**
 * @namespace Theme
 * @brief Chức năng: Định nghĩa bảng màu, kích thước chuẩn, cỡ chữ và các hàm đồ họa cơ sở.
 *        Nhiệm vụ: Đảm bảo toàn bộ giao diện ứng dụng thống nhất phong cách trực quan,
 *        tự co giãn theo độ phân giải màn hình và hỗ trợ hiển thị tiếng Việt sắc nét.
 */
namespace Theme {

    // --- Bảng màu thương hiệu chủ đạo ---
    const Color PRIMARY        = { 29, 99, 220, 255 };    // Xanh dương chủ đạo (#1D63DC)
    const Color PRIMARY_HOVER  = { 37, 115, 245, 255 };
    const Color PRIMARY_DARK   = { 15, 23, 42, 255 };     // Xanh đen đậm (#0F172A)
    const Color PRIMARY_SOFT   = { 219, 234, 254, 255 };  // Xanh nhạt (#DBEAFE)
    const Color ACCENT         = { 234, 179, 8, 255 };    // Vàng cam (#EAB308)
    const Color ACCENT_HOVER   = { 250, 204, 21, 255 };
    const Color ACCENT_SOFT    = { 254, 243, 199, 255 };
    const Color ACCENT_TEXT    = { 180, 83, 9, 255 };

    // --- Màu nền, bề mặt thẻ và văn bản ---
    const Color BG             = { 244, 246, 250, 255 };  // Nền xám xanh sáng (#F4F6FA)
    const Color SURFACE        = { 255, 255, 255, 255 };  // Nền thẻ trắng (#FFFFFF)
    const Color SURFACE_ALT    = { 248, 250, 252, 255 };
    const Color BORDER         = { 203, 213, 225, 255 };  // Viền xám (#CBD5E1)
    const Color BORDER_SOFT    = { 226, 232, 240, 255 };  // Viền nhạt (#E2E8F0)
    const Color TEXT           = { 15, 23, 42, 255 };     // Chữ chính (#0F172A)
    const Color TEXT_SECONDARY = { 100, 116, 139, 255 };  // Chữ phụ (#64748B)
    const Color TEXT_MUTED     = { 148, 163, 184, 255 };  // Chữ gợi ý (#94A3B8)
    const Color TEXT_ON_DARK   = { 248, 250, 252, 255 };

    // --- Màu ngữ nghĩa trạng thái ---
    const Color SUCCESS        = { 22, 163, 74, 255 };    // Xanh lá (#16A34A)
    const Color SUCCESS_SOFT   = { 220, 252, 231, 255 };
    const Color INFO           = { 29, 99, 220, 255 };    // Xanh dương (#1D63DC)
    const Color INFO_SOFT      = { 219, 234, 254, 255 };
    const Color WARNING        = { 217, 119, 6, 255 };    // Cam (#D97706)
    const Color WARNING_SOFT   = { 254, 243, 199, 255 };
    const Color DANGER         = { 220, 38, 38, 255 };    // Đỏ (#DC2626)
    const Color DANGER_SOFT    = { 254, 226, 226, 255 };
    const Color VIOLET_ACCENT  = { 126, 34, 206, 255 };  // Tím (#7E22CE)
    const Color VIOLET_SOFT    = { 243, 232, 255, 255 };

    // --- Màu thanh điều hướng bên trái (Sidebar) ---
    const Color SIDEBAR        = { 13, 19, 33, 255 };     // Navy đậm (#0D1321)
    const Color SIDEBAR_HOVER  = { 26, 37, 60, 255 };
    const Color SIDEBAR_TEXT   = { 176, 190, 210, 255 };

    // --- Kích thước cơ sở (nhân với S() khi vẽ) ---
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

    // --- Cỡ chữ cơ sở ---
    const float FS_DISPLAY  = 38.0f;
    const float FS_TITLE    = 28.0f;
    const float FS_HEADING  = 22.0f;
    const float FS_BODY     = 18.0f;
    const float FS_CAPTION  = 16.0f;

    /**
     * @enum FontWeight
     * @brief Chức năng: Phân biệt kiểu nét chữ thường và in đậm.
     *        Nhiệm vụ: Chọn đúng bộ phông chữ (Regular / Bold) khi đo và vẽ văn bản.
     */
    enum FontWeight { REGULAR = 0, BOLD = 1 };

    /**
     * @brief Chức năng: Tính hệ số tỷ lệ co giãn giao diện theo kích thước cửa sổ thực tế.
     *        Nhiệm vụ: So sánh độ phân giải hiện tại với chuẩn thiết kế 1100x630 và kẹp trong [0.85, 2.60].
     */
    float Scale();

    /**
     * @brief Chức năng: Quy đổi một kích thước thiết kế gốc sang pixel thực tế trên màn hình.
     *        Nhiệm vụ: Nhân giá trị val với Scale() và làm tròn về số nguyên gần nhất.
     */
    float S(float val);

    /**
     * @brief Chức năng: Nạp bộ phông chữ TTF hỗ trợ đầy đủ bảng mã tiếng Việt.
     *        Nhiệm vụ: Tải hai cỡ atlas (64px và 128px) cho cả nét Regular và Bold cùng lọc bilinear.
     */
    void LoadFonts();

    /**
     * @brief Chức năng: Giải phóng toàn bộ tài nguyên phông chữ trên GPU.
     *        Nhiệm vụ: Gọi UnloadFont cho tất cả font đã nạp khi đóng ứng dụng.
     */
    void UnloadFonts();

    /**
     * @brief Chức năng: Kiểm tra phông chữ tiếng Việt đã được nạp thành công chưa.
     *        Nhiệm vụ: Trả về true nếu phông chữ Regular cơ sở đã sẵn sàng.
     */
    bool FontsLoaded();

    /**
     * @brief Chức năng: Chọn đối tượng Font Raylib phù hợp nhất với độ đậm và cỡ chữ.
     *        Nhiệm vụ: Chọn atlas nhỏ cho chữ <= 48px và atlas lớn cho chữ > 48px để chống mờ chữ.
     */
    Font GetFont(FontWeight w, float size);

    /**
     * @brief Chức năng: Đo bề rộng hiển thị thực tế của một chuỗi văn bản (pixel).
     *        Nhiệm vụ: Hỗ trợ căn lề giữa, căn phải và cắt gọn chuỗi bằng dấu ba chấm.
     */
    float TextWidth(const string& text, float size, FontWeight w = REGULAR);

    /**
     * @brief Chức năng: Vẽ chuỗi văn bản tiếng Việt tại tọa độ (x, y).
     *        Nhiệm vụ: Gọi DrawTextEx với phông chữ chuẩn và tọa độ đã làm tròn pixel.
     */
    void Text(const string& text, float x, float y, float size, Color color, FontWeight w = REGULAR);

    /**
     * @brief Chức năng: Vẽ chuỗi văn bản căn giữa theo cả chiều ngang và chiều dọc trong khung r.
     *        Nhiệm vụ: Dùng cho nhãn nút bấm, badge, tiêu đề thanh công cụ và thông báo trống.
     */
    void TextCenteredIn(const string& text, Rectangle r, float size, Color color, FontWeight w = REGULAR);

    /**
     * @brief Chức năng: Vẽ chuỗi văn bản căn lề phải kết thúc tại hoành độ rightX.
     *        Nhiệm vụ: Hiển thị cột số tiền, điện năng và thời gian thẳng hàng đẹp mắt.
     */
    void TextRightAligned(const string& text, float rightX, float y, float size, Color color, FontWeight w = REGULAR);

    /**
     * @brief Chức năng: Cắt gọn chuỗi UTF-8 sao cho bề rộng không vượt quá maxWidth.
     *        Nhiệm vụ: Xóa dần từng ký tự UTF-8 cuối cùng và thêm ký tự "…" nếu chuỗi quá dài.
     */
    string TextFit(const string& text, float maxWidth, float size, FontWeight w = REGULAR);

    /**
     * @brief Chức năng: Đo hoặc vẽ văn bản tự động xuống dòng trong bề rộng maxWidth.
     *        Nhiệm vụ: Hỗ trợ hiển thị nội dung thông báo dài trong hộp thoại xác nhận và trả về tổng chiều cao.
     */
    float TextWrapped(const string& text, float x, float y, float maxWidth, float size, Color color,
                      FontWeight w = REGULAR, float lineGap = 1.32f, bool draw = true);

    /**
     * @brief Chức năng: Tạo màu mới từ màu c với độ trong suốt alpha chỉ định.
     *        Nhiệm vụ: Hỗ trợ hiệu ứng nền mờ, hào quang focus và hiệu ứng mờ dần Toast.
     */
    Color WithAlpha(Color c, unsigned char a);

    /**
     * @brief Chức năng: Nội suy tuyến tính giữa hai màu a và b theo hệ số t thuộc [0, 1].
     *        Nhiệm vụ: Tạo chuyển màu mượt mà khi di chuyển focus qua nút và mục menu.
     */
    Color LerpColor(Color a, Color b, float t);

    /**
     * @brief Chức năng: Vẽ hình chữ nhật bo tròn góc tô màu đặc.
     *        Nhiệm vụ: Tính tỷ lệ bo góc hợp lý và gọi DrawRectangleRounded.
     */
    void RoundRect(Rectangle r, float radius, Color c);

    /**
     * @brief Chức năng: Vẽ đường viền hình chữ nhật bo tròn góc với độ dày thick.
     *        Nhiệm vụ: Dùng cho viền thẻ, viền ô nhập liệu và khung nhận diện Focus.
     */
    void RoundRectLines(Rectangle r, float radius, float thick, Color c);

    /**
     * @brief Chức năng: Vẽ bóng đổ mềm đa lớp phía dưới hình chữ nhật r.
     *        Nhiệm vụ: Tạo chiều sâu trực quan cho các thẻ Card và hộp thoại Modal.
     */
    void Shadow(Rectangle r, float radius, float strength = 1.0f);

    /**
     * @brief Chức năng: Vẽ thẻ nền trắng có bóng đổ và thanh nhấn màu dọc bên trái.
     *        Nhiệm vụ: Tạo phong cách thống nhất cho thẻ thống kê, trạm sạc, cổng sạc và biểu mẫu.
     */
    void AccentCard(Rectangle r, Color leftBarColor, float radius = 12.0f);
}
