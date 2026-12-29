#include "DataManager.h"
#include "CsvStorage.h"
#include <iostream>

using namespace std;

// =====================================================================
// CÀI ĐẶT LỚP DATA MANAGER (ĐIỀU PHỐI NGHIỆP VỤ <-> LƯU TRỮ CSV)
// =====================================================================

/**
 * @brief Chức năng: Nạp toàn bộ dữ liệu hệ thống từ các tệp CSV vào 3 lớp quản lý nghiệp vụ.
 *        Nhiệm vụ: Gọi CsvStorage::initialize(), nạp lần lượt UserManager, StationManager, SessionManager
 *        và đối chiếu đồng bộ tổng kWh giữa đồng hồ điện trạm với lịch sử phiên sạc.
 */
void DataManager::loadAll(UserManager& um, StationManager& sm, SessionManager& sem) {
    CsvStorage::initialize();
    um.loadData();
    sm.loadData();
    sem.loadData();

    auto syncMeter = [&sem](StationBase& st) {
        float recorded = sem.getStationTotalKWh(st.getStationId());
        if (recorded > st.getTotalKWh()) st.setTotalKWh(recorded);
    };
    for (auto& st : sm.getStations()) syncMeter(st);
    for (auto& sw : sm.getSwapStations()) syncMeter(sw);
}

/**
 * @brief Chức năng: Lưu toàn bộ dữ liệu người dùng, trạm sạc, cổng sạc, tủ đổi pin, phiên và hóa đơn xuống CSV.
 *        Nhiệm vụ: Gọi CsvStorage::saveAll và ghi nhận lỗi ra stderr nếu lưu thất bại.
 */
void DataManager::saveAll(UserManager& um, StationManager& sm, SessionManager& sem) {
    if (!CsvStorage::saveAll(um.getAdmins(), um.getCustomers(),
                             sm.getStations(), sm.getSwapStations(),
                             sem.getSessions(), sem.getInvoices())) {
        cerr << "[DataManager] Không thể lưu dữ liệu xuống tệp CSV: "
             << CsvStorage::getLastError() << endl;
    }
}

/**
 * @brief Chức năng: Dọn dẹp và kết thúc trạng thái của tầng lưu trữ CSV.
 *        Nhiệm vụ: Gọi CsvStorage::shutdown() trước khi đóng cửa sổ ứng dụng.
 */
void DataManager::shutdown() {
    CsvStorage::shutdown();
}
