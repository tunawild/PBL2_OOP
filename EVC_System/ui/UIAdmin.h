#pragma once
#include "UI.h"
#include <string>

using namespace std;

// =====================================================================
// TẦNG GIAO DIỆN (PRESENTATION / UI LAYER) - PHÂN HỆ QUẢN TRỊ VIÊN (ADMIN)
// =====================================================================

/**
 * @class AdminScreenBase
 * @brief Chức năng: Lớp cơ sở dùng chung cho toàn bộ các màn hình thuộc phân hệ Quản trị viên.
 *        Nhiệm vụ: Cài đặt tập trung bộ phím tắt điều hướng nhanh F1-F5, F10 (Đăng xuất) và chuỗi
 *        hướng dẫn phím tắt chung cho các màn hình quản trị kế thừa.
 */
class AdminScreenBase : public IScreen {
protected:
    AppUI& app; // Tham chiếu tới bộ điều phối giao diện chính

public:
    /**
     * @brief Chức năng: Khởi tạo màn hình cơ sở cho phân hệ Quản trị viên.
     *        Nhiệm vụ: Lưu tham chiếu tới đối tượng AppUI.
     */
    explicit AdminScreenBase(AppUI& a);

    /**
     * @brief Chức năng: Xử lý phím tắt chuyển màn hình nhanh (F1-F5) và đăng xuất (F10) cho Admin.
     *        Nhiệm vụ: Cập nhật currentState, đặt lại trạng thái form và gọi UI::ResetFocus().
     */
    void handleShortcuts() override;

    /**
     * @brief Chức năng: Cung cấp chuỗi hướng dẫn phím tắt chuẩn của phân hệ Quản trị viên.
     *        Nhiệm vụ: Hiển thị trên thanh đáy cửa sổ khi Admin thao tác các màn hình quản lý.
     */
    string getHelpText() const override;
};

/**
 * @class AdminDashboardScreen
 * @brief Chức năng: Màn hình Tổng quan (Dashboard) của Quản trị viên kế thừa từ AdminScreenBase.
 *        Nhiệm vụ: Hiển thị thẻ thống kê hệ thống và lưới trạng thái thời gian thực của cổng sạc/tủ đổi pin.
 */
class AdminDashboardScreen : public AdminScreenBase {
public:
    /**
     * @brief Chức năng: Khởi tạo màn hình Tổng quan Quản trị viên.
     *        Nhiệm vụ: Chuyển tham chiếu AppUI lên lớp cơ sở AdminScreenBase.
     */
    explicit AdminDashboardScreen(AppUI& a);

    /**
     * @brief Chức năng: Vẽ giao diện màn hình Tổng quan.
     *        Nhiệm vụ: Gọi UIAdmin::DrawDashboard(app).
     */
    void draw() override;
};

/**
 * @class AdminStationsScreen
 * @brief Chức năng: Màn hình Quản lý Trạm sạc & Tủ đổi pin của Quản trị viên.
 *        Nhiệm vụ: Điều phối vẽ danh sách trạm/cổng/tủ, các biểu mẫu thêm/sửa và hỗ trợ phím Esc đóng form.
 */
class AdminStationsScreen : public AdminScreenBase {
public:
    /**
     * @brief Chức năng: Khởi tạo màn hình Quản lý Trạm sạc & Tủ đổi pin.
     *        Nhiệm vụ: Chuyển tham chiếu AppUI lên lớp cơ sở AdminScreenBase.
     */
    explicit AdminStationsScreen(AppUI& a);

    /**
     * @brief Chức năng: Vẽ giao diện quản lý Trạm sạc & Tủ đổi pin.
     *        Nhiệm vụ: Gọi UIAdmin::DrawStations(app).
     */
    void draw() override;

    /**
     * @brief Chức năng: Mở rộng xử lý phím tắt cho màn hình Quản lý Trạm sạc.
     *        Nhiệm vụ: Giữ phím tắt F1-F5/F10 và bổ sung phím Esc để đóng nhanh biểu mẫu đang mở.
     */
    void handleShortcuts() override;
};

/**
 * @class AdminCustomersScreen
 * @brief Chức năng: Màn hình Quản lý Khách hàng & Ví điện tử của Quản trị viên.
 *        Nhiệm vụ: Điều phối vẽ bảng khách hàng, tìm kiếm, sắp xếp số dư, biểu mẫu thêm/sửa và nạp tiền.
 */
class AdminCustomersScreen : public AdminScreenBase {
public:
    /**
     * @brief Chức năng: Khởi tạo màn hình Quản lý Khách hàng.
     *        Nhiệm vụ: Chuyển tham chiếu AppUI lên lớp cơ sở AdminScreenBase.
     */
    explicit AdminCustomersScreen(AppUI& a);

    /**
     * @brief Chức năng: Vẽ giao diện Quản lý Khách hàng.
     *        Nhiệm vụ: Gọi UIAdmin::DrawCustomers(app).
     */
    void draw() override;

    /**
     * @brief Chức năng: Mở rộng xử lý phím tắt cho màn hình Quản lý Khách hàng.
     *        Nhiệm vụ: Kế thừa phím tắt Admin và bổ sung Esc để đóng form thêm/sửa khách hàng.
     */
    void handleShortcuts() override;
};

/**
 * @class AdminInvoicesScreen
 * @brief Chức năng: Màn hình Quản lý Hóa đơn & Thanh toán toàn hệ thống của Quản trị viên.
 *        Nhiệm vụ: Điều phối vẽ bộ lọc từ khóa, nút sắp xếp tiền/ngày và bảng lịch sử hóa đơn.
 */
class AdminInvoicesScreen : public AdminScreenBase {
public:
    /**
     * @brief Chức năng: Khởi tạo màn hình Quản lý Hóa đơn.
     *        Nhiệm vụ: Chuyển tham chiếu AppUI lên lớp cơ sở AdminScreenBase.
     */
    explicit AdminInvoicesScreen(AppUI& a);

    /**
     * @brief Chức năng: Vẽ giao diện Hóa đơn & Thanh toán.
     *        Nhiệm vụ: Gọi UIAdmin::DrawInvoices(app).
     */
    void draw() override;
};

/**
 * @class UIAdmin
 * @brief Chức năng: Bộ kết xuất giao diện (View Renderer) cho toàn bộ phân hệ Quản trị viên.
 *        Nhiệm vụ: Đóng gói các hàm vẽ Sidebar, Header, Dashboard, Trạm sạc, Khách hàng, Hóa đơn
 *        cùng hai hộp thoại Modal (Nạp tiền ví và Thêm trạm tại vị trí đã chọn trên bản đồ).
 */
class UIAdmin {
public:
    /**
     * @brief Chức năng: Vẽ thanh điều hướng bên trái (Sidebar) của Quản trị viên.
     *        Nhiệm vụ: Hiển thị thương hiệu EVC Bách Khoa và 5 mục chuyển đổi màn hình quản trị.
     */
    static void DrawSidebar(AppUI& app);

    /**
     * @brief Chức năng: Vẽ thanh tiêu đề phía trên (Header) của phân hệ Quản trị viên.
     *        Nhiệm vụ: Hiển thị tên trang, thông tin tài khoản Admin đang đăng nhập, huy hiệu vai trò và nút Đăng xuất.
     */
    static void DrawHeader(AppUI& app, const string& pageTitle, const string& subtitle);

    /**
     * @brief Chức năng: Vẽ màn hình Tổng quan (Dashboard) của Quản trị viên.
     *        Nhiệm vụ: Hiển thị 4 thẻ chỉ số tổng hợp và lưới 4 cột trạng thái chi tiết từng cổng sạc/tủ đổi pin.
     */
    static void DrawDashboard(AppUI& app);

    /**
     * @brief Chức năng: Vẽ và xử lý màn hình Quản lý Trạm sạc điện & Tủ đổi pin xe máy.
     *        Nhiệm vụ: Cung cấp thao tác thêm/sửa/xóa trạm, cổng sạc, tủ đổi pin, cập nhật đơn giá, bảo trì và nạp đầy pin.
     */
    static void DrawStations(AppUI& app);

    /**
     * @brief Chức năng: Vẽ và xử lý màn hình Quản lý Khách hàng.
     *        Nhiệm vụ: Hỗ trợ tìm kiếm không dấu, sắp xếp theo số dư ví, thêm/sửa/xóa tài khoản và mở hộp thoại nạp tiền.
     */
    static void DrawCustomers(AppUI& app);

    /**
     * @brief Chức năng: Vẽ và xử lý màn hình Hóa đơn & Thanh toán toàn hệ thống.
     *        Nhiệm vụ: Lọc hóa đơn theo từ khóa, sắp xếp theo số tiền/thời gian và hiển thị bằng bảng cắt tỉa O(k).
     */
    static void DrawInvoices(AppUI& app);

    /**
     * @brief Chức năng: Vẽ và xử lý hộp thoại Modal nạp tiền vào ví khách hàng.
     *        Nhiệm vụ: Hỗ trợ chọn nhanh 4 mệnh giá phổ biến hoặc nhập số tiền tùy ý và tự động lưu CSV.
     */
    static void DrawTopupModal(AppUI& app);

    /**
     * @brief Chức năng: Vẽ và xử lý hộp thoại Modal thêm trạm sạc/tủ đổi pin ngay tại tọa độ vừa chọn trên bản đồ.
     *        Nhiệm vụ: Cho phép chọn loại trạm, nhập tên/địa chỉ/số ngăn/phí đổi, xác thực dữ liệu và lưu xuống CSV.
     */
    static void DrawMapAddStationModal(AppUI& app);
};
