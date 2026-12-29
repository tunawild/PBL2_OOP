#pragma once
#include "UIAdmin.h"
#include <string>

using namespace std;

// =====================================================================
// TẦNG GIAO DIỆN (PRESENTATION / UI LAYER) - BẢN ĐỒ OFFLINE TP. ĐÀ NẴNG
// =====================================================================

/**
 * @class AdminMapScreen
 * @brief Chức năng: Màn hình Bản đồ trạm sạc TP. Đà Nẵng dành cho Quản trị viên kế thừa AdminScreenBase.
 *        Nhiệm vụ: Kích hoạt bàn phím điều khiển bản đồ (WASD, +/-, [/], P, N, T) và hiển thị gợi ý động
 *        tương ứng với chế độ xem bản đồ hay chế độ tâm ngắm đặt vị trí.
 */
class AdminMapScreen : public AdminScreenBase {
public:
    /**
     * @brief Chức năng: Khởi tạo màn hình Bản đồ của Quản trị viên.
     *        Nhiệm vụ: Chuyển tham chiếu AppUI lên lớp cơ sở AdminScreenBase.
     */
    explicit AdminMapScreen(AppUI& a);

    /**
     * @brief Chức năng: Vẽ màn hình Bản đồ trạm sạc Đà Nẵng cho Admin.
     *        Nhiệm vụ: Gọi UIMap::DrawAdminMap(app).
     */
    void draw() override;

    /**
     * @brief Chức năng: Khẳng định màn hình này sử dụng điều khiển bàn phím của bản đồ.
     *        Nhiệm vụ: Trả về true để duy trì trạng thái chọn tọa độ bằng tâm ngắm khi hoạt động.
     */
    bool usesMapKeyboard() const override;

    /**
     * @brief Chức năng: Cung cấp chuỗi hướng dẫn phím tắt động cho màn hình Bản đồ Admin.
     *        Nhiệm vụ: Thay đổi nội dung gợi ý tùy theo đang ở chế độ tâm ngắm hay chế độ xem thông thường.
     */
    string getHelpText() const override;
};

/**
 * @class UIMap
 * @brief Chức năng: Bộ kết xuất giao diện và điều khiển tương tác Bản đồ Offline TP. Đà Nẵng.
 *        Nhiệm vụ: Vẽ bản đồ địa lý (biển, sông Hàn, 5 cây cầu, đồ thị 27 giao lộ), tuyến đường ngắn nhất
 *        Dijkstra, ghim trạm đa hình StationBase, danh sách trạm sắp xếp bằng MergeSort và chọn nhanh
 *        trạm gần nhất theo giải thuật Tham lam (Greedy).
 */
class UIMap {
public:
    /**
     * @brief Chức năng: Vẽ toàn bộ màn hình Bản đồ của Quản trị viên gồm Sidebar, Header và khung bản đồ.
     *        Nhiệm vụ: Tính khung nội dung và gọi DrawStationMapPanel với cờ isAdmin = true.
     */
    static void DrawAdminMap(AppUI& app);

    /**
     * @brief Chức năng: Vẽ và xử lý bảng điều khiển bản đồ tương tác dùng chung cho cả Admin và Khách hàng.
     *        Nhiệm vụ: Xử lý phím điều khiển bản đồ/tâm ngắm, vẽ lộ trình Dijkstra, ghim trạm, danh sách lọc
     *        bên phải và thẻ chi tiết kèm nút hành động nhanh (Sạc ngay / Đổi pin / Quản lý).
     */
    static void DrawStationMapPanel(AppUI& app, Rectangle area, bool isAdmin);

    /**
     * @brief Chức năng: Thu thập toàn bộ Trạm sạc & Tủ đổi pin hợp lệ tại Đà Nẵng và sắp xếp theo khoảng cách Dijkstra.
     *        Nhiệm vụ: Chạy Dijkstra 1 lần từ vị trí người dùng, gom dữ liệu đa hình StationBase và sắp xếp tăng dần
     *        bằng MergeSort O(n log n).
     */
    static void BuildSortedMapEntries(AppUI& app, MyVector<MapStationEntry>& outEntries);

    /**
     * @brief Chức năng: Chọn một trạm sạc hoặc tủ đổi pin trên bản đồ và tính lộ trình Dijkstra tới trạm đó.
     *        Nhiệm vụ: Cập nhật trạm đang chọn, tự động căn khung bản đồ (nếu centerOnMap) và lưu kết quả activeRoute.
     */
    static void SelectMapStation(AppUI& app, const string& stationId, bool isSwap, bool centerOnMap);

    /**
     * @brief Chức năng: Áp dụng chiến lược Tham lam (Greedy) để chọn nhanh trạm sạc gần nhất.
     *        Nhiệm vụ: Chọn trạm sạc hợp lệ đầu tiên (có cổng trống nếu requireAvailable) trên danh sách đã sắp xếp.
     */
    static void FocusNearestStation(AppUI& app, bool requireAvailable);

    /**
     * @brief Chức năng: Tự động căn tâm bản đồ và tính mức thu phóng vừa khít hai tọa độ (điểm đi và điểm đến).
     *        Nhiệm vụ: Đặt mapCenterLat, mapCenterLon vào trung điểm và điều chỉnh mapZoom trong [0.85, 2.6].
     */
    static void FitMapToPoints(AppUI& app, double lat1, double lon1, double lat2, double lon2);
};
