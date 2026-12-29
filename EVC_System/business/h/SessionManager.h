#pragma once
#include "Models.h"
#include "UserManager.h"
#include "StationManager.h"
#include <string>

using namespace std;

// =====================================================================
// TẦNG NGHIỆP VỤ (BUSINESS LOGIC LAYER) - QUẢN LÝ PHIÊN SẠC & HÓA ĐƠN
// =====================================================================

/**
 * @struct SessionIdKey
 * @brief Chức năng: Functor trích xuất khóa chính mã phiên sạc cho IndexedStore.
 *        Nhiệm vụ: Trả về s.getSessionId() phục vụ tra cứu phiên sạc trong O(1).
 */
struct SessionIdKey {
    /**
     * @brief Chức năng: Toán tử gọi hàm lấy mã phiên sạc.
     *        Nhiệm vụ: Trả về sessionId từ đối tượng ChargingSession.
     */
    string operator()(const ChargingSession& s) const { return s.getSessionId(); }
};

/**
 * @class SessionManager
 * @brief Chức năng: Lớp nghiệp vụ điều phối phiên sạc điện trực tiếp, đổi pin nhanh và quản lý hóa đơn.
 *        Nhiệm vụ: Xử lý bắt đầu/kết thúc phiên sạc, kiểm tra giới hạn pin và số dư ví, lập hóa đơn,
 *        duy trì các chỉ mục O(1) (phiên đang sạc, lịch sử khách hàng, kWh từng trạm) và bộ nhớ đệm
 *        Dirty-Flag cho danh sách hóa đơn đã sắp xếp hiển thị ở 60 FPS.
 */
class SessionManager {
private:
    IndexedStore<ChargingSession, SessionIdKey> sessionStore; // Kho phiên sạc + chỉ mục sessionId O(1)
    MyVector<Invoice> invoices;             // Danh sách hóa đơn gốc theo thứ tự thời gian
    MyHashMap<size_t> activeCustIndex;      // Bảng băm customerId -> chỉ số phiên đang sạc O(1)
    MyHashMap<bool> customerHistorySet;     // Bảng băm kiểm tra khách hàng đã có lịch sử O(1)
    MyHashMap<float> stationKWhMap;         // Bảng băm tổng điện năng (kWh) theo stationId O(1)
    float cachedTotalRevenue;               // Bộ nhớ đệm tổng doanh thu toàn hệ thống O(1)
    float cachedTotalEnergy;                // Bộ nhớ đệm tổng sản lượng điện tiêu thụ O(1)
    int invoiceSortMode;                    // 0: gốc, 1/2: tiền tăng/giảm, 3/4: ngày tăng/giảm

    // Bộ nhớ đệm Dirty-Flag cho danh sách hóa đơn hiển thị
    mutable MyVector<Invoice> cachedDisplayInvoices;
    mutable int cachedSortMode;
    mutable bool displayCacheDirty;

    /**
     * @brief Chức năng: Xây dựng lại toàn bộ chỉ mục dẫn xuất từ danh sách phiên và hóa đơn.
     *        Nhiệm vụ: Cập nhật sessionStore, activeCustIndex, customerHistorySet, stationKWhMap và cachedTotalEnergy.
     */
    void rebuildSessionDerivedIndexes();

public:
    /**
     * @brief Chức năng: Khởi tạo SessionManager với trạng thái thống kê rỗng.
     *        Nhiệm vụ: Đặt doanh thu/điện năng đệm về 0 và bật cờ displayCacheDirty = true.
     */
    SessionManager();

    /**
     * @brief Chức năng: Nạp toàn bộ lịch sử phiên sạc và hóa đơn từ tệp CSV.
     *        Nhiệm vụ: Gọi CsvStorage::loadSessionsAndInvoices, tính lại các chỉ số O(1) và sắp xếp gốc theo ngày.
     */
    void loadData();

    /**
     * @brief Chức năng: Lưu toàn bộ phiên sạc và hóa đơn xuống tệp CSV.
     *        Nhiệm vụ: Ủy quyền cho CsvStorage::saveSessionsAndInvoices ghi xuống thư mục Data/.
     */
    void saveData();

    /**
     * @brief Chức năng: Lấy danh sách toàn bộ phiên sạc/đổi pin.
     *        Nhiệm vụ: Trả về tham chiếu tới mảng MyVector<ChargingSession>.
     */
    MyVector<ChargingSession>& getSessions();

    /**
     * @brief Chức năng: Lấy danh sách toàn bộ hóa đơn.
     *        Nhiệm vụ: Trả về tham chiếu tới mảng MyVector<Invoice>.
     */
    MyVector<Invoice>& getInvoices();

    /**
     * @brief Chức năng: Tìm kiếm phiên sạc theo mã sessionId trong O(1).
     *        Nhiệm vụ: Tra cứu qua sessionStore.findById.
     */
    ChargingSession* getSessionById(const string& sessionId);

    /**
     * @brief Chức năng: Bắt đầu một phiên sạc điện mới cho khách hàng tại cổng sạc chỉ định.
     *        Nhiệm vụ: Kiểm tra khách chưa có phiên đang chạy, xe tương thích trạm, cổng đang trống;
     *        nếu currentBatteryPercent >= 0 thì kiểm tra hợp lệ (< 100%) và cập nhật % pin hiện tại của xe,
     *        sau đó tạo ChargingSession, cập nhật chỉ mục O(1) và chuyển cổng sang OCCUPIED.
     */
    bool startSession(const string& customerId, const string& stationId,
                      const string& portId, StationManager& sm, UserManager& um,
                      float currentBatteryPercent = -1.0f);

    /**
     * @brief Chức năng: Lấy thời lượng chuẩn (tính bằng giây) để sạc đầy pin cho mọi phương tiện.
     *        Nhiệm vụ: Trả về hằng số cố định 5.0 giây dùng chung cho cả Tầng Nghiệp vụ và Giao diện.
     */
    static float getFullChargeDurationSec();

    /**
     * @brief Chức năng: Kết thúc phiên sạc đang hoạt động, tính tiền và xuất hóa đơn.
     *        Nhiệm vụ: Tính điện năng nạp theo tiến độ sạc chuẩn 5 giây cho mọi phương tiện
     *        (kẹp đồng thời theo lượng pin thiếu và số dư ví), cập nhật % pin, trừ ví,
     *        cộng đồng hồ điện trạm, trả cổng về AVAILABLE và tạo Invoice mới.
     */
    bool endSession(const string& customerId, StationManager& sm, UserManager& um,
                    float elapsedSeconds = -1.0f);

    /**
     * @brief Chức năng: Thực hiện giao dịch đổi pin nhanh cho xe máy điện tại tủ đổi pin.
     *        Nhiệm vụ: Kiểm tra tương thích phương tiện, pin < 100%, tủ còn pin, ví đủ phí;
     *        trừ 1 pin trong tủ, nâng pin xe lên 100%, trừ ví, tạo phiên SWAP và xuất hóa đơn.
     */
    bool swapBattery(const string& customerId, const string& swapStationId,
                     StationManager& sm, UserManager& um,
                     string& outMsg, float& outKWh, float& outCost);

    /**
     * @brief Chức năng: Tra cứu phiên sạc đang diễn ra của khách hàng trong O(1).
     *        Nhiệm vụ: Tìm qua bảng băm activeCustIndex và trả về con trỏ ChargingSession* hoặc nullptr.
     */
    ChargingSession* getActiveSession(const string& customerId);

    /**
     * @brief Chức năng: Kiểm tra khách hàng đã từng phát sinh giao dịch phiên/hóa đơn hay chưa (O(1)).
     *        Nhiệm vụ: Ngăn xóa khách hàng đã có lịch sử giao dịch nhằm bảo toàn toàn vẹn dữ liệu.
     */
    bool hasCustomerHistory(const string& customerId) const;

    /**
     * @brief Chức năng: Lấy hóa đơn mới nhất của một khách hàng.
     *        Nhiệm vụ: Duyệt danh sách hóa đơn và trả về hóa đơn có mốc thời gian lớn nhất của customerId.
     */
    Invoice* getLastInvoice(const string& customerId);

    /**
     * @brief Chức năng: Lọc và trả về toàn bộ hóa đơn của một khách hàng theo thứ tự thời gian.
     *        Nhiệm vụ: Trích các hóa đơn khớp customerId và sắp xếp tăng dần theo ngày bằng MergeSort.
     */
    MyVector<Invoice> getInvoicesByCustomer(const string& customerId);

    /**
     * @brief Chức năng: Chọn chế độ sắp xếp hiển thị hóa đơn theo tổng tiền.
     *        Nhiệm vụ: Đặt invoiceSortMode (1 tăng / 2 giảm) và đánh dấu làm mới bộ đệm hiển thị.
     */
    void sortInvoicesByAmount(bool ascending);

    /**
     * @brief Chức năng: Chọn chế độ sắp xếp hiển thị hóa đơn theo thời gian lập.
     *        Nhiệm vụ: Đặt invoiceSortMode (3 cũ nhất / 4 mới nhất) và đánh dấu làm mới bộ đệm.
     */
    void sortInvoicesByDate(bool ascending);

    /**
     * @brief Chức năng: Lấy mã chế độ sắp xếp hóa đơn hiện tại.
     *        Nhiệm vụ: Trả về invoiceSortMode (0..4) để giao diện tô sáng nút sắp xếp đang chọn.
     */
    int getInvoiceSortMode() const;

    /**
     * @brief Chức năng: Đặt lại chế độ sắp xếp hóa đơn về thứ tự gốc.
     *        Nhiệm vụ: Gán invoiceSortMode = 0 và bật cờ displayCacheDirty.
     */
    void resetInvoiceSort();

    /**
     * @brief Chức năng: Lấy danh sách hóa đơn đã sắp xếp để hiển thị (có Memoization / Dirty-Flag Cache).
     *        Nhiệm vụ: Chỉ chạy lại MergeSort O(n log n) khi dữ liệu hoặc chế độ sắp xếp thay đổi,
     *        giữ hiệu năng truy xuất O(1) ở mỗi khung hình.
     */
    MyVector<Invoice> getInvoicesForDisplay() const;

    /**
     * @brief Chức năng: Lấy tổng doanh thu tích lũy toàn hệ thống trong O(1).
     *        Nhiệm vụ: Trả về giá trị bộ nhớ đệm cachedTotalRevenue.
     */
    float getTotalRevenue() const;

    /**
     * @brief Chức năng: Lấy tổng sản lượng điện năng đã cấp toàn hệ thống trong O(1).
     *        Nhiệm vụ: Trả về giá trị bộ nhớ đệm cachedTotalEnergy.
     */
    float getTotalEnergyConsumed() const;

    /**
     * @brief Chức năng: Tra cứu tổng điện năng tiêu thụ (kWh) của một trạm cụ thể trong O(1).
     *        Nhiệm vụ: Tra cứu bảng băm stationKWhMap theo stationId.
     */
    float getStationTotalKWh(const string& stationId) const;
};
