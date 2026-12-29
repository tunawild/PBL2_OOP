#pragma once
#include "Theme.h"
#include "DataStructures.h"
#include <string>

using namespace std;

// =====================================================================
// TẦNG GIAO DIỆN (PRESENTATION / UI LAYER) - THƯ VIỆN WIDGET THUẦN BÀN PHÍM
// =====================================================================

/**
 * @namespace UI
 * @brief Chức năng: Cung cấp hệ thống điều hướng tiêu điểm 2D bằng bàn phím và các thành phần UI tái sử dụng.
 *        Nhiệm vụ: Đóng gói nút bấm, ô nhập hỗ trợ bộ gõ tiếng Việt, hộp kiểm, vùng cuộn, bảng dữ liệu
 *        cắt tỉa vùng nhìn O(k), hộp thoại xác nhận và hàng đợi thông báo Toast dùng MyQueue.
 */
namespace UI {

    /**
     * @enum ButtonStyle
     * @brief Chức năng: Định nghĩa các kiểu màu sắc ngữ nghĩa cho nút bấm UI::Button.
     *        Nhiệm vụ: Phân biệt hành động chính, phụ, cảnh báo, xác nhận thành công hoặc thao tác nguy hiểm.
     */
    enum ButtonStyle {
        BTN_PRIMARY,    // Xanh dương đậm
        BTN_SECONDARY,  // Nền trắng viền xám
        BTN_ACCENT,     // Vàng cam nổi bật
        BTN_SUCCESS,    // Xanh lá
        BTN_WARNING,    // Cam cảnh báo
        BTN_DANGER,     // Đỏ nguy hiểm
        BTN_GHOST       // Trong suốt
    };

    /**
     * @enum TextBoxFlags
     * @brief Chức năng: Cờ cấu hình hành vi nhập liệu cho UI::TextBox.
     *        Nhiệm vụ: Cho phép bật chế độ ẩn mật khẩu hoặc chỉ nhận ký tự số.
     */
    enum TextBoxFlags {
        TB_NONE     = 0,
        TB_PASSWORD = 1,
        TB_NUMERIC  = 2
    };

    /**
     * @brief Chức năng: Khởi đầu vòng đời xử lý tiêu điểm bàn phím cho một khung hình mới.
     *        Nhiệm vụ: Đọc phím mũi tên 2D và Tab/Shift+Tab để dịch chuyển Focus và tự động cuộn vùng danh sách.
     */
    void BeginFrame();

    /**
     * @brief Chức năng: Kết thúc vòng đời khung hình của hệ thống UI.
     *        Nhiệm vụ: Tự chọn lại phần tử focus đầu tiên nếu phần tử cũ biến mất và dọn bộ đệm hoạt ảnh.
     */
    void EndFrame();

    /**
     * @brief Chức năng: Bật hoặc tắt tiếp nhận đầu vào bàn phím cho các widget vẽ tiếp theo.
     *        Nhiệm vụ: Khóa tương tác nền phía sau khi hộp thoại Modal hoặc chế độ tâm ngắm đang mở.
     */
    void SetInputEnabled(bool enabled);

    /**
     * @brief Chức năng: Kiểm tra trạng thái cho phép nhận đầu vào hiện tại.
     *        Nhiệm vụ: Trả về true nếu hệ thống widget đang tiếp nhận bàn phím.
     */
    bool InputEnabled();

    /**
     * @brief Chức năng: Bật hoặc tắt điều hướng focus bằng 4 phím mũi tên.
     *        Nhiệm vụ: Tạm tắt khi bản đồ dùng phím mũi tên để di chuyển tâm ngắm chọn tọa độ.
     */
    void SetArrowNavEnabled(bool enabled);

    /**
     * @brief Chức năng: Bắt đầu vùng cắt hình hiển thị (Scissor Clipping) cho danh sách cuộn.
     *        Nhiệm vụ: Giới hạn mọi thao tác vẽ và đăng ký focus nằm gọn trong hình chữ nhật r.
     */
    void BeginClip(Rectangle r);

    /**
     * @brief Chức năng: Kết thúc vùng cắt hình hiển thị.
     *        Nhiệm vụ: Tắt Scissor Mode và đặt lại ngữ cảnh cuộn hiện hành.
     */
    void EndClip();

    /**
     * @brief Chức năng: Kiểm tra chuột nằm trong vùng r (vô hiệu hóa hoàn toàn ở chế độ thuần bàn phím).
     *        Nhiệm vụ: Luôn trả về false để đảm bảo điều khiển 100% bằng bàn phím.
     */
    bool MouseIn(Rectangle r);

    /**
     * @brief Chức năng: Đăng ký một thẻ/mục tương tác với bàn phím và kiểm tra sự kiện chọn.
     *        Nhiệm vụ: Vẽ khung sáng Focus Ring khi được chọn và trả về true khi nhấn Enter/Space.
     */
    bool Clicked(Rectangle r);

    /**
     * @brief Chức năng: Kiểm tra một thẻ có tọa độ r và nhãn tag có đang giữ Focus hay không.
     *        Nhiệm vụ: Hỗ trợ đổi nền làm nổi bật thẻ trạm sạc đang chọn trong danh sách bản đồ.
     */
    bool IsItemFocused(Rectangle r, const string& tag = "");

    /**
     * @brief Chức năng: Kiểm tra hiện có ô nhập liệu TextBox nào đang được focus hay không.
     *        Nhiệm vụ: Ngăn phím tắt toàn cục (như WASD, Home/End) kích hoạt nhầm khi người dùng đang gõ chữ.
     */
    bool IsAnyTextBoxFocused();

    /**
     * @brief Chức năng: Đặt lại toàn bộ trạng thái Focus về mặc định.
     *        Nhiệm vụ: Gọi khi chuyển đổi màn hình hoặc đóng/mở biểu mẫu để đưa con trỏ về phần tử đầu tiên.
     */
    void ResetFocus();

    /**
     * @brief Chức năng: Đánh dấu sự kiện kích hoạt Enter/Space trong khung hình hiện tại đã được xử lý.
     *        Nhiệm vụ: Ngăn một lần nhấn phím kích hoạt đồng thời hai nút liên tiếp trong cùng một frame.
     */
    void ConsumeActivation();

    /**
     * @brief Chức năng: Lấy chiều cao của thanh gợi ý phím tắt ở đáy cửa sổ.
     *        Nhiệm vụ: Giúp các màn hình trừ đi khoảng chiều cao này để bố cục không bị che khuất.
     */
    float HelpBarHeight();

    /**
     * @brief Chức năng: Vẽ thanh gợi ý phím tắt động ở đáy màn hình.
     *        Nhiệm vụ: Hiển thị hướng dẫn điều khiển theo ngữ cảnh màn hình hoặc hộp thoại đang mở.
     */
    void DrawHelpBar(const string& text);

    /**
     * @brief Chức năng: Vẽ và xử lý nút bấm hỗ trợ Focus 2D và kích hoạt bằng Enter/Space.
     *        Nhiệm vụ: Hiển thị hiệu ứng chuyển màu, viền Focus Ring và trả về true khi người dùng kích hoạt.
     */
    bool Button(Rectangle r, const string& label, ButtonStyle style = BTN_PRIMARY,
                bool disabled = false, float fontSize = 0.0f);

    /**
     * @brief Chức năng: Vẽ và xử lý ô nhập văn bản hỗ trợ tiếng Việt UTF-8, mật khẩu, số và Ctrl+C/V/Backspace.
     *        Nhiệm vụ: Cập nhật trực tiếp bộ đệm buf, vẽ con trỏ nhấp nháy và trả về true khi nhấn Enter.
     */
    bool TextBox(Rectangle r, char* buf, int bufSize, const string& placeholder,
                 int flags = TB_NONE, bool revealPassword = false, bool hasError = false,
                 float fontSize = 0.0f);

    /**
     * @brief Chức năng: Vẽ và xử lý hộp kiểm Checkbox bật/tắt bằng bàn phím.
     *        Nhiệm vụ: Đảo trạng thái biến checked khi người dùng nhấn Enter/Space.
     */
    bool Checkbox(float x, float y, bool& checked, const string& label, float fontSize = 15.5f);

    /**
     * @brief Chức năng: Chủ động di chuyển Focus bàn phím vào một ô nhập liệu TextBox cụ thể.
     *        Nhiệm vụ: Tự động đặt con trỏ gõ ngay khi mở màn hình đăng nhập hoặc mở biểu mẫu thêm/sửa.
     */
    void FocusTextBox(char* buf);

    /**
     * @brief Chức năng: Hủy tiêu điểm bàn phím hiện tại.
     *        Nhiệm vụ: Đưa hệ thống về trạng thái chưa chọn phần tử nào.
     */
    void ClearFocus();

    /**
     * @brief Chức năng: Kiểm tra bộ đệm ô nhập buf có đang giữ Focus hay không.
     *        Nhiệm vụ: So sánh mã băm con trỏ buf với g_focusId hiện tại.
     */
    bool IsFocused(const char* buf);

    /**
     * @brief Chức năng: Vẽ thẻ bề mặt bo tròn góc kèm tùy chọn bóng đổ.
     *        Nhiệm vụ: Tạo khung chứa sạch sẽ cho bảng dữ liệu, khung bản đồ và bảng điều khiển.
     */
    void Card(Rectangle r, float radius = Theme::RADIUS_LG, Color bg = Theme::SURFACE, bool shadow = true);

    /**
     * @brief Chức năng: Tính bề rộng cần thiết của một nhãn huy hiệu Badge.
     *        Nhiệm vụ: Giúp căn lề phải hoặc xếp nhiều Badge liên tiếp không bị đè lên nhau.
     */
    float BadgeWidth(const string& text, float fontSize = 0.0f);

    /**
     * @brief Chức năng: Vẽ nhãn trạng thái bo tròn hình viên thuốc (Badge).
     *        Nhiệm vụ: Hiển thị trạng thái cổng sạc, vai trò, loại xe, số pin đầy và trả về khoảng chiếm ngang.
     */
    float Badge(float x, float y, const string& text, Color fg, Color bg, float fontSize = 0.0f);

    /**
     * @brief Chức năng: Vẽ chấm tròn màu kèm nhãn chú thích trạng thái (Legend).
     *        Nhiệm vụ: Giải thích ý nghĩa các mã màu trên Dashboard và Bản đồ.
     */
    float LegendDot(float x, float y, Color dotColor, const string& label, float fontSize = 15.5f);

    /**
     * @brief Chức năng: Vẽ thanh tiến trình bo tròn thể hiện tỷ lệ t thuộc [0, 1].
     *        Nhiệm vụ: Minh họa trực quan mức % pin xe đang tăng dần trong màn hình Sạc trực tiếp.
     */
    void ProgressBar(Rectangle r, float t, Color fill, Color bg);

    /**
     * @brief Chức năng: Vẽ biểu tượng mũi tên chỉ hướng sắp xếp (tăng / giảm / mặc định).
     *        Nhiệm vụ: Gắn vào nút SortButton và tiêu đề cột bảng dữ liệu.
     */
    void SortArrow(float cx, float cy, int state, Color c);

    /**
     * @brief Chức năng: Vẽ nút chọn tiêu chí sắp xếp kèm biểu tượng mũi tên.
     *        Nhiệm vụ: Cho phép sắp xếp khách hàng theo số dư hoặc hóa đơn theo tiền/ngày bằng bàn phím.
     */
    bool SortButton(Rectangle r, const string& label, int state);

    /**
     * @brief Chức năng: Vẽ nút chuyển Tab có thanh gạch chân khi đang chọn.
     *        Nhiệm vụ: Hỗ trợ phân tách các nhóm nội dung trên cùng một màn hình.
     */
    bool TabButton(Rectangle r, const string& label, bool selected);

    /**
     * @brief Chức năng: Vẽ mục điều hướng trên thanh bên tối màu (Sidebar).
     *        Nhiệm vụ: Chuyển đổi giữa các màn hình chính của Admin và Khách hàng bằng phím mũi tên/Enter.
     */
    bool NavItem(Rectangle r, const string& label, bool selected);

    /**
     * @brief Chức năng: Xử lý cuộn nội dung bằng bàn phím (PgUp/PgDn/Home/End/Ctrl+Up/Down) và vẽ thanh cuộn.
     *        Nhiệm vụ: Giới hạn biến scroll trong [0, maxScroll] và lưu ngữ cảnh để tự động cuộn theo Focus.
     */
    void ScrollArea(Rectangle view, float contentHeight, float& scroll);

    /**
     * @brief Chức năng: Vẽ nhãn tên trường dữ liệu của biểu mẫu kèm dấu sao đỏ nếu bắt buộc.
     *        Nhiệm vụ: Hiển thị tiêu đề rõ ràng phía trên mỗi ô nhập liệu.
     */
    void FieldLabel(float x, float y, const string& label, bool required = false);

    /**
     * @brief Chức năng: Vẽ dòng thông báo lỗi kiểm tra hợp lệ màu đỏ bên dưới ô nhập liệu.
     *        Nhiệm vụ: Phản hồi ngay cho người dùng khi bỏ trống hoặc nhập sai giá trị.
     */
    void FieldError(float x, float y, const string& error);

    /**
     * @brief Chức năng: Vẽ lớp màn mờ tối phủ toàn bộ cửa sổ phía sau hộp thoại Modal.
     *        Nhiệm vụ: Tập trung sự chú ý của người dùng vào hộp thoại đang mở.
     */
    void Backdrop();

    /**
     * @brief Chức năng: Vẽ khung hộp thoại Modal căn giữa màn hình kèm thanh màu trên và tiêu đề.
     *        Nhiệm vụ: Trả về hình chữ nhật vùng nội dung bên trong để vẽ các thành phần hộp thoại.
     */
    Rectangle ModalPanel(const string& title, float w, float h, Color accent = Theme::PRIMARY);

    /**
     * @brief Chức năng: Hiển thị hộp thoại xác nhận tiêu chuẩn với hai nút Xác nhận và Hủy bỏ.
     *        Nhiệm vụ: Trả về 1 nếu người dùng xác nhận, 2 nếu hủy hoặc nhấn Esc, 0 nếu đang chờ.
     */
    int Dialog(const string& title, const string& message, const string& okLabel,
               const string& cancelLabel, bool danger);

    /**
     * @struct TableColumn
     * @brief Chức năng: Mô tả cấu hình hiển thị của một cột trong bảng dữ liệu UI::Table.
     *        Nhiệm vụ: Lưu tiêu đề cột, trọng số bề rộng tương đối và cờ căn lề phải.
     */
    struct TableColumn {
        const char* title;  // Tiêu đề cột
        float weight;       // Tỷ trọng độ rộng cột
        bool alignRight;    // true nếu căn lề phải (số tiền, kWh, thời gian)
    };

    /**
     * @class Table
     * @brief Chức năng: Thành phần bảng dữ liệu có tiêu đề cố định, dòng xen kẽ màu và cắt tỉa vùng nhìn O(k).
     *        Nhiệm vụ: Tính tự động vị trí từng cột, chỉ vẽ đúng các dòng đang nằm trong khung cuộn
     *        để đảm bảo hiệu năng 60 FPS kể cả khi có nhiều khách hàng hoặc hóa đơn.
     */
    class Table {
    public:
        /**
         * @brief Chức năng: Khởi tạo bảng dữ liệu trong vùng area với mảng cấu hình cột cols.
         *        Nhiệm vụ: Chia bề rộng và hoành độ cho tối đa 16 cột dựa theo trọng số weight.
         */
        Table(Rectangle area, const TableColumn* cols, int nCols, float rowH = Theme::ROW_H);

        /**
         * @brief Chức năng: Gắn biểu tượng mũi tên sắp xếp lên tiêu đề cột col.
         *        Nhiệm vụ: Báo hiệu trực quan cột nào đang được sắp xếp tăng (+1) hay giảm (-1).
         */
        void SetSortIndicator(int col, int state);

        /**
         * @brief Chức năng: Bắt đầu vẽ khung bảng, tiêu đề cột, thanh cuộn và xác định phạm vi dòng hiển thị.
         *        Nhiệm vụ: Thực thi Viewport Culling tính firstRow và lastRow trong O(1).
         */
        void Begin(int rowCount, float& scroll);

        /**
         * @brief Chức năng: Kiểm tra dòng thứ row có đang nằm trong vùng hiển thị hay không.
         *        Nhiệm vụ: Trả về true nếu row thuộc [firstRow, lastRow].
         */
        bool IsRowVisible(int row) const;

        /**
         * @brief Chức năng: Lấy chỉ số dòng đầu tiên đang hiển thị trong vùng cuộn.
         *        Nhiệm vụ: Làm cận dưới cho vòng lặp vẽ nội dung bảng O(k).
         */
        int FirstVisibleRow() const { return firstRow; }

        /**
         * @brief Chức năng: Lấy chỉ số dòng cuối cùng đang hiển thị trong vùng cuộn.
         *        Nhiệm vụ: Làm cận trên cho vòng lặp vẽ nội dung bảng O(k).
         */
        int LastVisibleRow() const { return lastRow; }

        /**
         * @brief Chức năng: Tính tọa độ hình chữ nhật của ô tại hàng row và cột col.
         *        Nhiệm vụ: Hỗ trợ vẽ chữ hoặc đặt nút bấm/badge trực tiếp bên trong ô bảng.
         */
        Rectangle CellRect(int row, int col) const;

        /**
         * @brief Chức năng: Vẽ văn bản vào ô (row, col) với màu sắc, độ đậm và cỡ chữ chỉ định.
         *        Nhiệm vụ: Tự động cắt gọn chuỗi tràn cột và căn lề trái/phải theo cấu hình cột.
         */
        void Cell(int row, int col, const string& text, Color c = Theme::TEXT,
                  Theme::FontWeight w = Theme::REGULAR, float fs = 15.0f);

        /**
         * @brief Chức năng: Hiển thị thông báo ở giữa thân bảng khi không có dữ liệu nào phù hợp.
         *        Nhiệm vụ: Phản hồi rõ ràng khi danh sách trống hoặc lọc từ khóa không ra kết quả.
         */
        void EmptyMessage(const string& msg);

        /**
         * @brief Chức năng: Kết thúc vùng vẽ thân bảng dữ liệu.
         *        Nhiệm vụ: Đóng Scissor Clipping mở ra từ Table::Begin.
         */
        void End();

    private:
        Rectangle area;
        const TableColumn* cols;
        int nCols;
        float rowH;
        float headerH;
        float colX[16];
        float colW[16];
        int sortCol;
        int sortState;
        int rowCount;
        int firstRow;
        int lastRow;
        float* scrollPtr;
        Rectangle body;
    };

    /**
     * @enum ToastType
     * @brief Chức năng: Phân loại mức độ thông báo nổi Toast.
     *        Nhiệm vụ: Quyết định màu sắc và biểu tượng (Thành công / Lỗi / Thông tin).
     */
    enum ToastType { TOAST_SUCCESS, TOAST_ERROR, TOAST_INFO };

    /**
     * @struct ToastItem
     * @brief Chức năng: Lưu thông tin một thông báo nổi chờ hiển thị trong hàng đợi FIFO.
     *        Nhiệm vụ: Gồm nội dung thông điệp, loại màu sắc và thời lượng hiển thị (giây).
     */
    struct ToastItem {
        string message;
        ToastType type;
        double duration;
    };

    /**
     * @class ToastManager
     * @brief Chức năng: Quản lý hiển thị tuần tự các thông báo nổi ở góc dưới phải màn hình.
     *        Nhiệm vụ: Sử dụng hàng đợi vòng MyQueue<ToastItem> (FIFO O(1)) để xếp hàng thông báo,
     *        chống trùng lặp liên tiếp và vẽ hiệu ứng mờ dần mượt mà.
     */
    class ToastManager {
    public:
        /**
         * @brief Chức năng: Khởi tạo ToastManager ở trạng thái chưa có thông báo nào hiển thị.
         *        Nhiệm vụ: Đặt active = false và startTime = 0.
         */
        ToastManager();

        /**
         * @brief Chức năng: Đưa một thông báo mới vào hiển thị ngay hoặc xếp vào hàng đợi FIFO.
         *        Nhiệm vụ: Gia hạn thời gian nếu trùng thông báo đang hiện, ngược lại enqueue vào MyQueue.
         */
        void Show(const string& msg, ToastType type, double duration = 3.8);

        /**
         * @brief Chức năng: Cập nhật thời gian sống và vẽ thông báo Toast hiện tại lên màn hình.
         *        Nhiệm vụ: Tự chuyển sang thông báo kế tiếp trong hàng đợi khi hết thời lượng hiển thị.
         */
        void Draw();
    private:
        MyQueue<ToastItem> queue;
        ToastItem current;
        double startTime;
        bool active;
    };
}
