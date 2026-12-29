#pragma once
#include "Models.h"
#include "MapService.h"
#include <string>

using namespace std;

// =====================================================================
// TẦNG NGHIỆP VỤ (BUSINESS LOGIC LAYER) - QUẢN LÝ TRẠM SẠC & TỦ ĐỔI PIN
// =====================================================================

/**
 * @struct StationIdKey
 * @brief Chức năng: Functor trích xuất khóa chính mã trạm dịch vụ cho IndexedStore.
 *        Nhiệm vụ: Trả về s.getStationId() dùng chung cho cả ChargingStation và SwapStation.
 */
struct StationIdKey {
    /**
     * @brief Chức năng: Toán tử gọi hàm lấy mã định danh trạm.
     *        Nhiệm vụ: Trả về stationId từ đối tượng dẫn xuất StationBase.
     */
    string operator()(const StationBase& s) const { return s.getStationId(); }
};

/**
 * @class StationManager
 * @brief Chức năng: Lớp nghiệp vụ quản lý toàn bộ mạng lưới Trạm sạc điện, Cổng sạc và Tủ đổi pin.
 *        Nhiệm vụ: Cung cấp các thao tác CRUD cho trạm/cổng/tủ, bảo vệ ràng buộc nghiệp vụ
 *        (không xóa trạm/cổng đang sạc), gán tọa độ Đà Nẵng chuẩn và cung cấp thống kê cho Dashboard.
 */
class StationManager {
private:
    IndexedStore<ChargingStation, StationIdKey> stationStore; // Kho trạm sạc điện + chỉ mục O(1)
    IndexedStore<SwapStation, StationIdKey> swapStore;        // Kho tủ đổi pin xe máy + chỉ mục O(1)

public:
    /**
     * @brief Chức năng: Khởi tạo StationManager rỗng.
     *        Nhiệm vụ: Chuẩn bị sẵn sàng hai kho lưu trữ trạm sạc và tủ đổi pin.
     */
    StationManager();

    /**
     * @brief Chức năng: Nạp dữ liệu Trạm sạc, Cổng sạc và Tủ đổi pin từ tệp CSV.
     *        Nhiệm vụ: Gọi CsvStorage::loadStations, bổ sung tọa độ Đà Nẵng mặc định và dựng chỉ mục O(1).
     */
    void loadData();

    /**
     * @brief Chức năng: Lưu dữ liệu Trạm sạc, Cổng sạc và Tủ đổi pin xuống tệp CSV.
     *        Nhiệm vụ: Gọi CsvStorage::saveStations để đồng bộ xuống ổ đĩa.
     */
    void saveData();

    /**
     * @brief Chức năng: Lấy danh sách toàn bộ trạm sạc điện.
     *        Nhiệm vụ: Trả về tham chiếu tới mảng MyVector<ChargingStation>.
     */
    MyVector<ChargingStation>& getStations();

    /**
     * @brief Chức năng: Tra cứu trạm sạc điện theo mã ID trong O(1).
     *        Nhiệm vụ: Trả về con trỏ ChargingStation* hoặc nullptr nếu không tìm thấy.
     */
    ChargingStation* getStationById(const string& id);

    /**
     * @brief Chức năng: Thêm một trạm sạc điện mới vào hệ thống.
     *        Nhiệm vụ: Lưu vào stationStore và tự động bổ sung tọa độ Đà Nẵng nếu thiếu.
     */
    void addStation(const ChargingStation& st);

    /**
     * @brief Chức năng: Xóa một trạm sạc điện theo mã ID.
     *        Nhiệm vụ: Kiểm tra ràng buộc không có cổng nào đang sạc (OCCUPIED) trước khi xóa.
     */
    bool deleteStation(const string& id);

    /**
     * @brief Chức năng: Cập nhật thông tin tên, địa chỉ và tọa độ GPS của trạm sạc.
     *        Nhiệm vụ: Tìm trạm theo id, cập nhật dữ liệu hợp lệ tại Đà Nẵng và chuẩn hóa tọa độ.
     */
    void updateStation(const string& id, const string& name, const string& address,
                       double lat = 0.0, double lon = 0.0);

    /**
     * @brief Chức năng: Bổ sung một cổng sạc mới vào trạm sạc chỉ định.
     *        Nhiệm vụ: Tìm trạm theo stationId và gọi addPort.
     */
    void addPortToStation(const string& stationId, const ChargingPort& port);

    /**
     * @brief Chức năng: Xóa một cổng sạc khỏi trạm.
     *        Nhiệm vụ: Chặn xóa nếu cổng đang phục vụ phiên sạc (OCCUPIED), ngược lại xóa cổng.
     */
    bool deletePort(const string& stationId, const string& portId);

    /**
     * @brief Chức năng: Thay đổi trạng thái hoạt động của cổng sạc (Trống / Bảo trì).
     *        Nhiệm vụ: Tìm đúng trạm và cổng sạc để cập nhật PortStatus mới.
     */
    void updatePortStatus(const string& stationId, const string& portId, PortStatus newStatus);

    /**
     * @brief Chức năng: Cập nhật đơn giá điện cho một cổng sạc cụ thể.
     *        Nhiệm vụ: Tìm cổng tương ứng và gán đơn giá VND/kWh mới.
     */
    void updatePortPrice(const string& stationId, const string& portId, float newPrice);

    /**
     * @brief Chức năng: Sinh mã trạm sạc điện tự tăng kế tiếp (VD: ST09).
     *        Nhiệm vụ: Gọi stationStore.generateNextId("ST").
     */
    string generateNextStationId();

    /**
     * @brief Chức năng: Sinh mã cổng sạc tự tăng kế tiếp trong một trạm (VD: P04).
     *        Nhiệm vụ: Duyệt danh sách cổng của trạm stationId để tạo mã cổng mới không trùng.
     */
    string generateNextPortId(const string& stationId);

    /**
     * @brief Chức năng: Đảm bảo mọi trạm sạc và tủ đổi pin đều có tọa độ hợp lệ tại TP. Đà Nẵng.
     *        Nhiệm vụ: Giữ nguyên tọa độ hợp lệ có sẵn; nếu thiếu thì đối khớp địa danh hoặc gán điểm mốc cố định.
     */
    void ensureDefaultCoordinates();

    /**
     * @brief Chức năng: Lấy danh sách toàn bộ tủ đổi pin xe máy.
     *        Nhiệm vụ: Trả về tham chiếu tới mảng MyVector<SwapStation>.
     */
    MyVector<SwapStation>& getSwapStations();

    /**
     * @brief Chức năng: Tra cứu tủ đổi pin theo mã ID trong O(1).
     *        Nhiệm vụ: Trả về con trỏ SwapStation* hoặc nullptr nếu không tồn tại.
     */
    SwapStation* getSwapStationById(const string& id);

    /**
     * @brief Chức năng: Thêm một tủ đổi pin xe máy mới vào hệ thống.
     *        Nhiệm vụ: Lưu vào swapStore và chuẩn hóa tọa độ tại Đà Nẵng.
     */
    void addSwapStation(const SwapStation& sw);

    /**
     * @brief Chức năng: Xóa một tủ đổi pin theo mã ID.
     *        Nhiệm vụ: Xóa khỏi swapStore và đồng bộ lại chỉ mục.
     */
    bool deleteSwapStation(const string& id);

    /**
     * @brief Chức năng: Cập nhật thông tin tên, địa chỉ, số ngăn, phí đổi và tọa độ của tủ đổi pin.
     *        Nhiệm vụ: Tìm tủ theo id và cập nhật các thông số hợp lệ.
     */
    void updateSwapStation(const string& id, const string& name, const string& address,
                           int totalSlots, float swapFee, double lat = 0.0, double lon = 0.0);

    /**
     * @brief Chức năng: Nạp đầy toàn bộ viên pin cho một tủ đổi pin.
     *        Nhiệm vụ: Tìm tủ theo id và gọi restockAllBatteries().
     */
    void restockSwapStation(const string& id);

    /**
     * @brief Chức năng: Sinh mã tủ đổi pin tự tăng kế tiếp (VD: SW03).
     *        Nhiệm vụ: Gọi swapStore.generateNextId("SW").
     */
    string generateNextSwapStationId();

    /**
     * @brief Chức năng: Thống kê tổng số trạm sạc điện hiện có.
     *        Nhiệm vụ: Trả về số lượng phần tử trong stationStore.
     */
    int getTotalStations() const;

    /**
     * @brief Chức năng: Thống kê tổng số tủ đổi pin xe máy hiện có.
     *        Nhiệm vụ: Trả về số lượng phần tử trong swapStore.
     */
    int getTotalSwapStations() const;

    /**
     * @brief Chức năng: Thống kê tổng số cổng sạc trên toàn mạng lưới trạm.
     *        Nhiệm vụ: Cộng dồn số cổng sạc của tất cả ChargingStation.
     */
    int getTotalPorts() const;

    /**
     * @brief Chức năng: Đếm số cổng sạc toàn hệ thống theo một trạng thái cụ thể.
     *        Nhiệm vụ: Lọc và đếm số cổng có trạng thái bằng status (Trống / Đang sạc / Bảo trì).
     */
    int getPortsByStatus(PortStatus status) const;
};
