#pragma once
#include "UI.h"
#include <string>

using namespace std;

// =====================================================================
// TẦNG GIAO DIỆN (PRESENTATION / UI LAYER) - PHÂN HỆ KHÁCH HÀNG (CUSTOMER)
// =====================================================================

/**
 * @class CustomerMenuScreen
 * @brief Chức năng: Màn hình chính của phân hệ Khách hàng kế thừa từ IScreen.
 *        Nhiệm vụ: Quản lý 4 tab dịch vụ (Trạm sạc & Đổi pin, Bản đồ & Chỉ đường, Lịch sử hóa đơn,
 *        Tài khoản & Xe), phím tắt F1-F4/F10 và ngữ cảnh bàn phím khi mở tab Bản đồ.
 */
class CustomerMenuScreen : public IScreen {
private:
    AppUI& app; // Tham chiếu tới bộ điều phối giao diện chính

public:
    /**
     * @brief Chức năng: Khởi tạo màn hình Menu Khách hàng.
     *        Nhiệm vụ: Lưu tham chiếu tới AppUI.
     */
    explicit CustomerMenuScreen(AppUI& a);

    /**
     * @brief Chức năng: Vẽ màn hình Menu Khách hàng theo tab hiện tại.
     *        Nhiệm vụ: Gọi UICustomer::DrawMenu(app).
     */
    void draw() override;

    /**
     * @brief Chức năng: Cho biết tab Bản đồ của khách hàng có đang hoạt động hay không.
     *        Nhiệm vụ: Trả về true khi customerTab == 3 để kích hoạt điều khiển bản đồ bằng bàn phím.
     */
    bool usesMapKeyboard() const override;

    /**
     * @brief Chức năng: Xử lý phím tắt chuyển tab F1-F4 và đăng xuất F10 của khách hàng.
     *        Nhiệm vụ: Chuyển đổi nhanh giữa 4 mục Sidebar, tải lại dữ liệu hồ sơ khi mở tab Tài khoản.
     */
    void handleShortcuts() override;

    /**
     * @brief Chức năng: Cung cấp chuỗi gợi ý phím tắt theo tab đang mở của khách hàng.
     *        Nhiệm vụ: Hiển thị hướng dẫn phím bản đồ khi ở tab 3 hoặc phím điều hướng chung ở các tab khác.
     */
    string getHelpText() const override;
};

/**
 * @class CustomerChargingScreen
 * @brief Chức năng: Màn hình Theo dõi phiên sạc trực tiếp của Khách hàng kế thừa từ IScreen.
 *        Nhiệm vụ: Điều phối hiển thị thanh tiến trình pin, điện năng nạp, chi phí tạm tính và nút Dừng sạc.
 */
class CustomerChargingScreen : public IScreen {
private:
    AppUI& app; // Tham chiếu tới bộ điều phối giao diện chính

public:
    /**
     * @brief Chức năng: Khởi tạo màn hình Sạc trực tiếp.
     *        Nhiệm vụ: Lưu tham chiếu tới AppUI.
     */
    explicit CustomerChargingScreen(AppUI& a);

    /**
     * @brief Chức năng: Vẽ và cập nhật trạng thái phiên sạc trực tiếp theo thời gian thực.
     *        Nhiệm vụ: Gọi UICustomer::DrawCharging(app).
     */
    void draw() override;

    /**
     * @brief Chức năng: Cung cấp gợi ý phím tắt cho màn hình Đang sạc.
     *        Nhiệm vụ: Hướng dẫn nhấn Enter / Space để dừng sạc và thanh toán.
     */
    string getHelpText() const override;
};

/**
 * @class CustomerReceiptScreen
 * @brief Chức năng: Màn hình Biên lai hóa đơn điện tử sau khi sạc hoặc đổi pin kế thừa từ IScreen.
 *        Nhiệm vụ: Hiển thị kết quả thanh toán chi tiết và cho phép nhấn Esc/Enter quay lại trang chính.
 */
class CustomerReceiptScreen : public IScreen {
private:
    AppUI& app; // Tham chiếu tới bộ điều phối giao diện chính

public:
    /**
     * @brief Chức năng: Khởi tạo màn hình Biên lai hóa đơn.
     *        Nhiệm vụ: Lưu tham chiếu tới AppUI.
     */
    explicit CustomerReceiptScreen(AppUI& a);

    /**
     * @brief Chức năng: Vẽ giao diện Biên lai hóa đơn điện tử.
     *        Nhiệm vụ: Gọi UICustomer::DrawReceipt(app).
     */
    void draw() override;

    /**
     * @brief Chức năng: Xử lý phím tắt Esc để rời màn hình Biên lai.
     *        Nhiệm vụ: Đưa khách hàng quay lại STATE_CUSTOMER_MENU và đặt lại Focus.
     */
    void handleShortcuts() override;

    /**
     * @brief Chức năng: Cung cấp gợi ý phím tắt cho màn hình Biên lai.
     *        Nhiệm vụ: Hiển thị hướng dẫn quay lại trang chính.
     */
    string getHelpText() const override;
};

/**
 * @class UICustomer
 * @brief Chức năng: Bộ kết xuất giao diện (View Renderer) cho toàn bộ phân hệ Khách hàng.
 *        Nhiệm vụ: Vẽ giao diện 4 tab của khách hàng (Trạm sạc & Đổi pin, Bản đồ, Lịch sử hóa đơn,
 *        Hồ sơ & Đổi mật khẩu), mô phỏng sạc thời gian thực và biên lai thanh toán điện tử.
 */
class UICustomer {
public:
    /**
     * @brief Chức năng: Vẽ và xử lý tương tác màn hình chính 4 tab của Khách hàng.
     *        Nhiệm vụ: Hiển thị Sidebar, Header, 3 thẻ tóm tắt xe/pin/ví và nội dung từng tab nghiệp vụ.
     */
    static void DrawMenu(AppUI& app);

    /**
     * @brief Chức năng: Vẽ và mô phỏng phiên sạc trực tiếp thời gian thực (tốc độ 60x).
     *        Nhiệm vụ: Tính liên tục % pin, kWh nạp, chi phí tạm tính và tự động ngắt sạc khi đầy 100% hoặc hết ví.
     */
    static void DrawCharging(AppUI& app);

    /**
     * @brief Chức năng: Vẽ và xử lý hộp thoại chọn cổng sạc & nhập % pin hiện tại trước khi bắt đầu phiên sạc.
     *        Nhiệm vụ: Cho phép khách hàng chọn bất kỳ cổng sạc trống nào của trạm, kiểm tra hợp lệ % pin [0, 99.9],
     *        cập nhật % pin hiện tại cho xe, bắt đầu phiên sạc, lưu CSV và chuyển sang màn hình Đang sạc.
     */
    static void DrawStartChargeModal(AppUI& app);

    /**
     * @brief Chức năng: Vẽ màn hình Biên lai hóa đơn điện tử sau giao dịch sạc điện hoặc đổi pin.
     *        Nhiệm vụ: Hiển thị mã hóa đơn, phương tiện, điểm dịch vụ, kWh, mức pin mới, tổng tiền và số dư còn lại.
     */
    static void DrawReceipt(AppUI& app);
};
