#include "StationManager.h"
#include "CsvStorage.h"
#include <iostream>

using namespace std;

// =====================================================================
// CÀI ĐẶT LỚP STATION MANAGER (TẦNG NGHIỆP VỤ TRẠM SẠC & TỦ ĐỔI PIN)
// =====================================================================

/**
 * @brief Chức năng: Khởi tạo StationManager mặc định.
 *        Nhiệm vụ: Khởi tạo hai kho IndexedStore rỗng cho trạm sạc và tủ đổi pin.
 */
StationManager::StationManager() {}

/**
 * @brief Chức năng: Nạp toàn bộ trạm sạc, cổng sạc và tủ đổi pin từ tệp CSV.
 *        Nhiệm vụ: Đọc từ CsvStorage::loadStations, bổ sung tọa độ Đà Nẵng và dựng chỉ mục O(1).
 */
void StationManager::loadData() {
    stationStore.clear();
    swapStore.clear();

    if (CsvStorage::loadStations(stationStore.raw(), swapStore.raw())) {
        ensureDefaultCoordinates();
        stationStore.rebuildIndex();
        swapStore.rebuildIndex();
    } else {
        cerr << "[StationManager] Không thể đọc dữ liệu trạm từ CSV: "
             << CsvStorage::getLastError() << endl;
    }
}

/**
 * @brief Chức năng: Lưu toàn bộ trạm sạc, cổng sạc và tủ đổi pin xuống tệp CSV.
 *        Nhiệm vụ: Ủy quyền cho CsvStorage::saveStations ghi dữ liệu xuống thư mục Data/.
 */
void StationManager::saveData() {
    if (!CsvStorage::saveStations(stationStore.raw(), swapStore.raw())) {
        cerr << "[StationManager] Không thể lưu dữ liệu trạm xuống CSV: "
             << CsvStorage::getLastError() << endl;
    }
}

/**
 * @brief Chức năng: Lấy danh sách các trạm sạc điện.
 *        Nhiệm vụ: Trả về tham chiếu tới mảng ChargingStation.
 */
MyVector<ChargingStation>& StationManager::getStations() {
    return stationStore.raw();
}

/**
 * @brief Chức năng: Tìm kiếm trạm sạc điện theo mã ID trong O(1).
 *        Nhiệm vụ: Tra cứu qua stationStore.findById.
 */
ChargingStation* StationManager::getStationById(const string& id) {
    return stationStore.findById(id);
}

/**
 * @brief Chức năng: Thêm trạm sạc điện mới vào danh sách quản lý.
 *        Nhiệm vụ: Đưa vào stationStore và đảm bảo trạm có tọa độ hợp lệ tại Đà Nẵng.
 */
void StationManager::addStation(const ChargingStation& st) {
    stationStore.add(st);
    ensureDefaultCoordinates();
}

/**
 * @brief Chức năng: Xóa một trạm sạc điện nếu không có cổng nào đang hoạt động.
 *        Nhiệm vụ: Kiểm tra toàn bộ cổng của trạm đều khác OCCUPIED rồi mới xóa và cập nhật chỉ mục.
 */
bool StationManager::deleteStation(const string& id) {
    return stationStore.removeByIdIf(id, [](const ChargingStation& st) {
        const MyVector<ChargingPort>& ports = st.getPorts();
        for (size_t i = 0; i < ports.size(); ++i) {
            if (ports[i].getStatus() == OCCUPIED) return false;
        }
        return true;
    });
}

/**
 * @brief Chức năng: Cập nhật tên, địa chỉ và tọa độ GPS của một trạm sạc.
 *        Nhiệm vụ: Tìm trạm theo id, lưu thông tin mới và xác thực tọa độ thuộc Đà Nẵng.
 */
void StationManager::updateStation(const string& id, const string& name, const string& address,
                                   double lat, double lon) {
    ChargingStation* st = stationStore.findById(id);
    if (st) {
        st->setName(name);
        st->setAddress(address);
        if (MapService::isInDaNang(lat, lon)) {
            st->setCoordinates(lat, lon);
        }
        ensureDefaultCoordinates();
    }
}

/**
 * @brief Chức năng: Thêm một cổng sạc mới vào trạm sạc điện.
 *        Nhiệm vụ: Tìm trạm đích theo stationId và chèn port vào danh sách cổng của trạm.
 */
void StationManager::addPortToStation(const string& stationId, const ChargingPort& port) {
    ChargingStation* st = stationStore.findById(stationId);
    if (st) {
        st->addPort(port);
    }
}

/**
 * @brief Chức năng: Xóa một cổng sạc khỏi trạm sạc điện.
 *        Nhiệm vụ: Từ chối xóa nếu cổng đang OCCUPIED, ngược lại gỡ bỏ cổng khỏi trạm.
 */
bool StationManager::deletePort(const string& stationId, const string& portId) {
    ChargingStation* st = stationStore.findById(stationId);
    if (!st) return false;
    ChargingPort* p = st->getPortById(portId);
    if (p && p->getStatus() == OCCUPIED) return false;
    return st->removePort(portId);
}

/**
 * @brief Chức năng: Cập nhật trạng thái của một cổng sạc cụ thể.
 *        Nhiệm vụ: Tìm trạm và cổng sạc rồi chuyển sang newStatus.
 */
void StationManager::updatePortStatus(const string& stationId, const string& portId, PortStatus newStatus) {
    ChargingStation* st = stationStore.findById(stationId);
    if (!st) return;
    if (ChargingPort* p = st->getPortById(portId)) {
        p->setStatus(newStatus);
    }
}

/**
 * @brief Chức năng: Cập nhật đơn giá điện cho một cổng sạc cụ thể.
 *        Nhiệm vụ: Tìm cổng sạc trong trạm và lưu đơn giá VND/kWh mới.
 */
void StationManager::updatePortPrice(const string& stationId, const string& portId, float newPrice) {
    ChargingStation* st = stationStore.findById(stationId);
    if (!st) return;
    if (ChargingPort* p = st->getPortById(portId)) {
        p->setPricePerKWh(newPrice);
    }
}

/**
 * @brief Chức năng: Sinh mã trạm sạc tự tăng tiếp theo (STxx).
 *        Nhiệm vụ: Gọi stationStore.generateNextId("ST").
 */
string StationManager::generateNextStationId() {
    return stationStore.generateNextId("ST");
}

/**
 * @brief Chức năng: Sinh mã cổng sạc tự tăng tiếp theo trong trạm (Pxx).
 *        Nhiệm vụ: Dùng Algorithm::generateNextId trên danh sách cổng của trạm stationId.
 */
string StationManager::generateNextPortId(const string& stationId) {
    ChargingStation* st = stationStore.findById(stationId);
    if (!st) return "P01";
    return Algorithm::generateNextId(st->getPorts(), "P",
        [](const ChargingPort& p) { return p.getPortId(); });
}

/**
 * @brief Chức năng: Tự động bổ sung tọa độ Đà Nẵng cho các trạm chưa có tọa độ hợp lệ.
 *        Nhiệm vụ: Ưu tiên giữ nguyên tọa độ sẵn có trong Đà Nẵng; nếu thiếu thì đối khớp địa danh
 *        qua MapService::matchFixedLandmark hoặc gán điểm mốc cố định.
 */
void StationManager::ensureDefaultCoordinates() {
    auto fixCoords = [](StationBase& st, int idx) {
        if (st.hasCoordinates() && MapService::isInDaNang(st.getLatitude(), st.getLongitude())) return;
        double lat = 0.0, lon = 0.0;
        if (MapService::matchFixedLandmark(st.getName() + " " + st.getAddress(), st.isSwapStation(), lat, lon)) {
            st.setCoordinates(lat, lon);
            return;
        }
        FixedPoint fp = MapService::getFixedPoint(idx);
        double offset = st.isSwapStation() ? 0.0008 : 0.0;
        st.setCoordinates(fp.lat + offset, fp.lon + offset);
    };

    MyVector<ChargingStation>& stations = stationStore.raw();
    for (size_t i = 0; i < stations.size(); ++i) fixCoords(stations[i], (int)i);
    MyVector<SwapStation>& swaps = swapStore.raw();
    for (size_t i = 0; i < swaps.size(); ++i) fixCoords(swaps[i], (int)i);
}

/**
 * @brief Chức năng: Lấy danh sách các tủ đổi pin xe máy.
 *        Nhiệm vụ: Trả về tham chiếu tới mảng SwapStation.
 */
MyVector<SwapStation>& StationManager::getSwapStations() {
    return swapStore.raw();
}

/**
 * @brief Chức năng: Tìm kiếm tủ đổi pin theo mã ID trong O(1).
 *        Nhiệm vụ: Tra cứu qua swapStore.findById.
 */
SwapStation* StationManager::getSwapStationById(const string& id) {
    return swapStore.findById(id);
}

/**
 * @brief Chức năng: Thêm tủ đổi pin mới vào hệ thống.
 *        Nhiệm vụ: Đưa vào swapStore và chuẩn hóa tọa độ tại Đà Nẵng.
 */
void StationManager::addSwapStation(const SwapStation& sw) {
    swapStore.add(sw);
    ensureDefaultCoordinates();
}

/**
 * @brief Chức năng: Xóa tủ đổi pin theo mã ID.
 *        Nhiệm vụ: Gọi swapStore.removeById để xóa và cập nhật chỉ mục.
 */
bool StationManager::deleteSwapStation(const string& id) {
    return swapStore.removeById(id);
}

/**
 * @brief Chức năng: Cập nhật thông tin tủ đổi pin xe máy.
 *        Nhiệm vụ: Tìm tủ theo id, cập nhật tên, địa chỉ, số ngăn, phí đổi và tọa độ Đà Nẵng.
 */
void StationManager::updateSwapStation(const string& id, const string& name, const string& address,
                                       int totalSlots, float swapFee, double lat, double lon) {
    SwapStation* sw = swapStore.findById(id);
    if (sw) {
        sw->setName(name);
        sw->setAddress(address);
        if (totalSlots > 0) sw->setTotalSlots(totalSlots);
        if (swapFee > 0.0f) sw->setSwapFee(swapFee);
        if (MapService::isInDaNang(lat, lon)) {
            sw->setCoordinates(lat, lon);
        }
        ensureDefaultCoordinates();
    }
}

/**
 * @brief Chức năng: Nạp đầy toàn bộ viên pin khả dụng cho một tủ đổi pin.
 *        Nhiệm vụ: Tra cứu tủ theo id và gọi restockAllBatteries().
 */
void StationManager::restockSwapStation(const string& id) {
    SwapStation* sw = swapStore.findById(id);
    if (sw) {
        sw->restockAllBatteries();
    }
}

/**
 * @brief Chức năng: Sinh mã tủ đổi pin tự tăng kế tiếp (SWxx).
 *        Nhiệm vụ: Gọi swapStore.generateNextId("SW").
 */
string StationManager::generateNextSwapStationId() {
    return swapStore.generateNextId("SW");
}

/**
 * @brief Chức năng: Đếm tổng số trạm sạc điện.
 *        Nhiệm vụ: Trả về stationStore.size().
 */
int StationManager::getTotalStations() const { return (int)stationStore.size(); }

/**
 * @brief Chức năng: Đếm tổng số tủ đổi pin xe máy.
 *        Nhiệm vụ: Trả về swapStore.size().
 */
int StationManager::getTotalSwapStations() const { return (int)swapStore.size(); }

/**
 * @brief Chức năng: Đếm tổng số cổng sạc trên toàn bộ các trạm sạc điện.
 *        Nhiệm vụ: Cộng dồn số cổng sạc của từng trạm qua phương thức đa hình getTotalUnits().
 */
int StationManager::getTotalPorts() const {
    int sum = 0;
    for (const auto& st : stationStore.raw()) sum += st.getTotalUnits();
    return sum;
}

/**
 * @brief Chức năng: Đếm tổng số cổng sạc đang ở trạng thái status trên toàn hệ thống.
 *        Nhiệm vụ: Duyệt qua các trạm và cộng dồn số cổng khớp với status.
 */
int StationManager::getPortsByStatus(PortStatus status) const {
    int sum = 0;
    for (const auto& st : stationStore.raw()) {
        for (const auto& p : st.getPorts()) {
            if (p.getStatus() == status) sum++;
        }
    }
    return sum;
}
