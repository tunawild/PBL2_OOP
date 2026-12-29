#include "SessionManager.h"
#include "CsvStorage.h"
#include <ctime>
#include <iostream>

using namespace std;

// =====================================================================
// CÀI ĐẶT LỚP SESSION MANAGER (TẦNG NGHIỆP VỤ PHIÊN SẠC & HÓA ĐƠN)
// =====================================================================

/**
 * @brief Chức năng: Khởi tạo SessionManager ở trạng thái rỗng.
 *        Nhiệm vụ: Khởi gán bộ nhớ đệm thống kê về 0 và đánh dấu cache hiển thị cần tạo mới.
 */
SessionManager::SessionManager()
    : cachedTotalRevenue(0.0f), cachedTotalEnergy(0.0f), invoiceSortMode(0),
      cachedSortMode(-1), displayCacheDirty(true) {}

/**
 * @brief Chức năng: Xây dựng lại các bảng băm chỉ mục dẫn xuất từ phiên sạc và hóa đơn.
 *        Nhiệm vụ: Đồng bộ sessionStore, activeCustIndex, customerHistorySet, stationKWhMap và cachedTotalEnergy.
 */
void SessionManager::rebuildSessionDerivedIndexes() {
    sessionStore.rebuildIndex();
    activeCustIndex.clear();
    customerHistorySet.clear();
    stationKWhMap.clear();
    cachedTotalEnergy = 0.0f;

    const MyVector<ChargingSession>& sessions = sessionStore.raw();
    for (size_t i = 0; i < sessions.size(); ++i) {
        customerHistorySet.put(sessions[i].getCustomerId(), true);
        if (sessions[i].getIsActive()) {
            activeCustIndex.put(sessions[i].getCustomerId(), i);
        }
        float e = sessions[i].getEnergyKWh();
        cachedTotalEnergy += e;
        stationKWhMap[sessions[i].getStationId()] += e;
    }
    for (size_t i = 0; i < invoices.size(); ++i) {
        customerHistorySet.put(invoices[i].getCustomerId(), true);
    }
}

/**
 * @brief Chức năng: Nạp dữ liệu phiên sạc và hóa đơn từ tệp CSV qua tầng dữ liệu.
 *        Nhiệm vụ: Xóa dữ liệu cũ, gọi CsvStorage::loadSessionsAndInvoices, dựng chỉ mục O(1),
 *        cộng dồn tổng doanh thu và sắp xếp danh sách hóa đơn chuẩn theo thời gian.
 */
void SessionManager::loadData() {
    sessionStore.clear();
    invoices.clear();
    activeCustIndex.clear();
    customerHistorySet.clear();
    stationKWhMap.clear();
    cachedTotalRevenue = 0.0f;
    cachedTotalEnergy = 0.0f;
    displayCacheDirty = true;

    if (CsvStorage::loadSessionsAndInvoices(sessionStore.raw(), invoices)) {
        rebuildSessionDerivedIndexes();
        for (size_t i = 0; i < invoices.size(); ++i) {
            cachedTotalRevenue += invoices[i].getTotalAmount();
        }
        invoices.sort([](const Invoice& a, const Invoice& b) {
            return a.getDate() < b.getDate();
        });
    } else {
        cerr << "[SessionManager] Không thể đọc phiên sạc/hóa đơn từ CSV: "
             << CsvStorage::getLastError() << endl;
    }
}

/**
 * @brief Chức năng: Lưu dữ liệu phiên sạc và hóa đơn xuống tệp CSV.
 *        Nhiệm vụ: Ủy quyền cho CsvStorage::saveSessionsAndInvoices ghi xuống Data/.
 */
void SessionManager::saveData() {
    if (!CsvStorage::saveSessionsAndInvoices(sessionStore.raw(), invoices)) {
        cerr << "[SessionManager] Không thể lưu phiên sạc/hóa đơn xuống CSV: "
             << CsvStorage::getLastError() << endl;
    }
}

/**
 * @brief Chức năng: Lấy danh sách toàn bộ phiên sạc/đổi pin.
 *        Nhiệm vụ: Trả về tham chiếu tới mảng ChargingSession.
 */
MyVector<ChargingSession>& SessionManager::getSessions() { return sessionStore.raw(); }

/**
 * @brief Chức năng: Lấy danh sách toàn bộ hóa đơn thanh toán.
 *        Nhiệm vụ: Trả về tham chiếu tới mảng Invoice.
 */
MyVector<Invoice>& SessionManager::getInvoices() { return invoices; }

/**
 * @brief Chức năng: Tìm kiếm phiên sạc theo mã sessionId trong O(1).
 *        Nhiệm vụ: Tra cứu trực tiếp qua sessionStore.findById.
 */
ChargingSession* SessionManager::getSessionById(const string& sessionId) {
    return sessionStore.findById(sessionId);
}

/**
 * @brief Chức năng: Tìm phiên sạc đang hoạt động của một khách hàng trong O(1).
 *        Nhiệm vụ: Tra cứu qua activeCustIndex và kiểm tra xác nhận phiên vẫn đang mở.
 */
ChargingSession* SessionManager::getActiveSession(const string& customerId) {
    size_t idx = 0;
    MyVector<ChargingSession>& sessions = sessionStore.raw();
    if (activeCustIndex.get(customerId, idx) && idx < sessions.size()) {
        if (sessions[idx].getIsActive() && sessions[idx].getCustomerId() == customerId) {
            return &sessions[idx];
        }
    }
    return nullptr;
}

/**
 * @brief Chức năng: Kiểm tra khách hàng đã phát sinh lịch sử phiên sạc hoặc hóa đơn chưa (O(1)).
 *        Nhiệm vụ: Tra cứu nhanh trong bảng băm customerHistorySet.
 */
bool SessionManager::hasCustomerHistory(const string& customerId) const {
    return customerHistorySet.contains(customerId);
}

/**
 * @brief Chức năng: Tìm hóa đơn lập gần đây nhất của khách hàng.
 *        Nhiệm vụ: Duyệt danh sách invoices và chọn hóa đơn có date lớn nhất của customerId.
 */
Invoice* SessionManager::getLastInvoice(const string& customerId) {
    Invoice* best = nullptr;
    for (auto& inv : invoices) {
        if (inv.getCustomerId() != customerId) continue;
        if (!best || inv.getDate() >= best->getDate()) best = &inv;
    }
    return best;
}

/**
 * @brief Chức năng: Lấy danh sách toàn bộ hóa đơn của một khách hàng theo trình tự thời gian.
 *        Nhiệm vụ: Lọc theo customerId và sắp xếp tăng dần theo trường date.
 */
MyVector<Invoice> SessionManager::getInvoicesByCustomer(const string& customerId) {
    MyVector<Invoice> res;
    for (const auto& inv : invoices) {
        if (inv.getCustomerId() == customerId) res.push_back(inv);
    }
    res.sort([](const Invoice& a, const Invoice& b) {
        return a.getDate() < b.getDate();
    });
    return res;
}

/**
 * @brief Chức năng: Thay đổi chế độ sắp xếp hóa đơn theo số tiền.
 *        Nhiệm vụ: Cập nhật invoiceSortMode và bật cờ displayCacheDirty nếu chế độ thay đổi.
 */
void SessionManager::sortInvoicesByAmount(bool ascending) {
    int nextMode = ascending ? 1 : 2;
    if (invoiceSortMode != nextMode) {
        invoiceSortMode = nextMode;
        displayCacheDirty = true;
    }
}

/**
 * @brief Chức năng: Thay đổi chế độ sắp xếp hóa đơn theo thời gian lập.
 *        Nhiệm vụ: Cập nhật invoiceSortMode và bật cờ displayCacheDirty nếu chế độ thay đổi.
 */
void SessionManager::sortInvoicesByDate(bool ascending) {
    int nextMode = ascending ? 3 : 4;
    if (invoiceSortMode != nextMode) {
        invoiceSortMode = nextMode;
        displayCacheDirty = true;
    }
}

/**
 * @brief Chức năng: Lấy mã chế độ sắp xếp hóa đơn hiện tại.
 *        Nhiệm vụ: Trả về invoiceSortMode.
 */
int SessionManager::getInvoiceSortMode() const { return invoiceSortMode; }

/**
 * @brief Chức năng: Đưa chế độ sắp xếp hóa đơn về mặc định ban đầu.
 *        Nhiệm vụ: Đặt invoiceSortMode = 0 và đánh dấu bộ nhớ đệm cần cập nhật lại.
 */
void SessionManager::resetInvoiceSort() {
    if (invoiceSortMode != 0) {
        invoiceSortMode = 0;
        displayCacheDirty = true;
    }
}

/**
 * @brief Chức năng: Trả về bản sao danh sách hóa đơn đã sắp xếp theo chế độ hiện tại.
 *        Nhiệm vụ: Dùng kỹ thuật Dirty-Flag Cache để tránh sắp xếp lặp lại ở mỗi khung hình.
 */
MyVector<Invoice> SessionManager::getInvoicesForDisplay() const {
    if (!displayCacheDirty && cachedSortMode == invoiceSortMode && cachedDisplayInvoices.size() == invoices.size()) {
        return cachedDisplayInvoices;
    }
    cachedDisplayInvoices = invoices;
    switch (invoiceSortMode) {
        case 1: cachedDisplayInvoices.sortAscending(); break;
        case 2: cachedDisplayInvoices.sortDescending(); break;
        case 3: cachedDisplayInvoices.sort([](const Invoice& a, const Invoice& b) { return a.getDate() < b.getDate(); }); break;
        case 4: cachedDisplayInvoices.sort([](const Invoice& a, const Invoice& b) { return a.getDate() > b.getDate(); }); break;
        default: break;
    }
    cachedSortMode = invoiceSortMode;
    displayCacheDirty = false;
    return cachedDisplayInvoices;
}

/**
 * @brief Chức năng: Khởi tạo một phiên sạc điện mới trên cổng sạc trống.
 *        Nhiệm vụ: Kiểm tra khách không đang sạc, trạm/cổng hợp lệ, xe tương thích; nếu có truyền
 *        currentBatteryPercent (>= 0) thì xác thực thuộc [0, 99.9] và cập nhật % pin hiện tại cho khách,
 *        rồi tạo phiên mới, cập nhật chỉ mục O(1) và chuyển trạng thái cổng sang OCCUPIED.
 */
bool SessionManager::startSession(const string& customerId, const string& stationId,
                                  const string& portId, StationManager& sm, UserManager& um,
                                  float currentBatteryPercent) {
    if (getActiveSession(customerId) != nullptr) return false;

    ChargingStation* st = sm.getStationById(stationId);
    if (!st) return false;

    Customer* c = um.getCustomerById(customerId);
    if (c && c->getVehicle() && !st->isVehicleSupported(*c->getVehicle())) {
        return false;
    }

    ChargingPort* p = st->getPortById(portId);
    if (!p || p->getStatus() != AVAILABLE) return false;

    if (currentBatteryPercent >= 0.0f) {
        if (currentBatteryPercent >= 99.9f || currentBatteryPercent > 100.0f) {
            return false;
        }
        if (c) {
            c->setBatteryPercent(currentBatteryPercent);
        }
    }

    string sId = "SES_" + to_string(time(0));
    sessionStore.add(ChargingSession(sId, customerId, stationId, portId, time(0)));
    activeCustIndex.put(customerId, sessionStore.size() - 1);
    customerHistorySet.put(customerId, true);

    p->setStatus(OCCUPIED);
    p->setCurrentSessionId(sId);
    return true;
}

/**
 * @brief Chức năng: Lấy thời lượng sạc đầy pin chuẩn áp dụng cho mọi phương tiện.
 *        Nhiệm vụ: Trả về hằng số 5.0f giây.
 */
float SessionManager::getFullChargeDurationSec() {
    return 5.0f;
}

/**
 * @brief Chức năng: Dừng phiên sạc đang diễn ra, tính toán điện năng/chi phí và xuất hóa đơn.
 *        Nhiệm vụ: Tính lượng kWh nạp tỷ lệ theo tốc độ sạc đầy 5 giây cho mọi phương tiện
 *        (kẹp theo dung lượng pin thiếu và số dư ví), cập nhật % pin, trừ ví, cộng đồng hồ điện trạm,
 *        mở lại cổng trống và lưu hóa đơn mới.
 */
bool SessionManager::endSession(const string& customerId, StationManager& sm, UserManager& um,
                                float elapsedSeconds) {
    ChargingSession* s = getActiveSession(customerId);
    if (!s) return false;

    ChargingStation* st = sm.getStationById(s->getStationId());
    if (!st) return false;
    ChargingPort* p = st->getPortById(s->getPortId());
    if (!p) return false;

    long long endT = time(0);
    float durationSec = elapsedSeconds;
    if (durationSec < 0.0f) {
        long long diff = endT - s->getStartTime();
        durationSec = (diff > 0) ? (float)diff : 1.0f;
    }

    Customer* c = um.getCustomerById(customerId);
    float price = (p->getPricePerKWh() > 0.0f) ? p->getPricePerKWh() : 3500.0f;
    float fullDur = getFullChargeDurationSec();

    float progress = durationSec / fullDur;
    if (progress < 0.02f) progress = 0.02f;
    if (progress > 1.0f) progress = 1.0f;

    float cap = (c && c->getBatteryCapacity() > 0.0f) ? c->getBatteryCapacity() : 75.0f;
    float startPct = c ? c->getBatteryPercent() : 0.0f;
    float maxNeededKWh = cap * (100.0f - startPct) / 100.0f;
    if (maxNeededKWh < 0.0f) maxNeededKWh = 0.0f;

    float energy = maxNeededKWh * progress;
    if (energy > maxNeededKWh) energy = maxNeededKWh;

    float totalCost = st->calculateServiceCost(energy, price);
    if (c && totalCost > c->getBalance()) {
        totalCost = c->getBalance();
        energy = totalCost / price;
    }

    if (c) {
        c->setBatteryPercent(c->getBatteryPercent() + (energy / cap) * 100.0f);
        c->deductBalance(totalCost);
    }
    st->addMeterKWh(energy);

    s->endSession(endT, energy, totalCost);
    activeCustIndex.remove(customerId);
    cachedTotalEnergy += energy;
    stationKWhMap[s->getStationId()] += energy;

    p->setStatus(AVAILABLE);
    p->setCurrentSessionId("");

    string invId = "INV_" + to_string(time(0));
    invoices.push_back(Invoice(invId, s->getSessionId(), customerId, totalCost, endT));
    customerHistorySet.put(customerId, true);
    cachedTotalRevenue += totalCost;
    displayCacheDirty = true;
    return true;
}

/**
 * @brief Chức năng: Thực hiện quy trình đổi pin nhanh cho xe máy điện tại tủ đổi pin.
 *        Nhiệm vụ: Kiểm tra xe là xe máy điện, pin < 100%, tủ còn pin, đủ số dư ví; tiêu thụ 1 viên pin,
 *        cập nhật pin xe lên 100%, trừ phí đổi, ghi phiên SWP_ và lập hóa đơn thanh toán.
 */
bool SessionManager::swapBattery(const string& customerId, const string& swapStationId,
                                 StationManager& sm, UserManager& um,
                                 string& outMsg, float& outKWh, float& outCost) {
    Customer* c = um.getCustomerById(customerId);
    if (!c || !c->getVehicle()) {
        outMsg = "Không tìm thấy thông tin khách hàng hoặc phương tiện!";
        return false;
    }

    SwapStation* sw = sm.getSwapStationById(swapStationId);
    if (!sw) {
        outMsg = "Không tìm thấy tủ đổi pin!";
        return false;
    }

    if (!sw->isVehicleSupported(*c->getVehicle())) {
        outMsg = "Phương tiện của bạn là " + c->getVehicleTypeName() +
                 " – Chỉ hỗ trợ sạc tại Trạm sạc, KHÔNG thể đổi pin tại Tủ đổi pin xe máy!";
        return false;
    }

    if (c->getBatteryPercent() >= 99.9f) {
        outMsg = "Pin xe máy điện của bạn đã đầy 100%, không cần đổi pin!";
        return false;
    }

    if (sw->getAvailableBatteries() <= 0) {
        outMsg = "Tủ đổi pin này hiện đã hết pin đầy khả dụng! Vui lòng chọn tủ khác.";
        return false;
    }

    float fee = sw->calculateServiceCost(0.0f, sw->getSwapFee());
    if (c->getBalance() < fee) {
        outMsg = "Số dư ví không đủ để thanh toán phí đổi pin (" + to_string((long long)fee) + " VNĐ)!";
        return false;
    }

    float cap = (c->getBatteryCapacity() > 0.0f) ? c->getBatteryCapacity() : 3.5f;
    float energyAdded = cap * (100.0f - c->getBatteryPercent()) / 100.0f;
    if (energyAdded < 0.1f) energyAdded = 0.1f;

    sw->consumeOneBattery();
    sw->addMeterKWh(energyAdded);
    c->setBatteryPercent(100.0f);
    c->deductBalance(fee);

    long long nowTs = time(0);
    string sId = "SWP_" + to_string(nowTs);
    ChargingSession ses(sId, customerId, swapStationId, "SWAP", nowTs);
    ses.endSession(nowTs, energyAdded, fee);
    sessionStore.add(ses);
    customerHistorySet.put(customerId, true);
    cachedTotalEnergy += energyAdded;
    stationKWhMap[swapStationId] += energyAdded;

    string invId = "INV_" + to_string(nowTs);
    invoices.push_back(Invoice(invId, sId, customerId, fee, nowTs));
    cachedTotalRevenue += fee;
    displayCacheDirty = true;

    outKWh = energyAdded;
    outCost = fee;
    outMsg = "Đổi pin xe máy điện thành công! Pin mới đã đạt 100% dung lượng.";
    return true;
}

/**
 * @brief Chức năng: Lấy tổng doanh thu của toàn hệ thống trong O(1).
 *        Nhiệm vụ: Trả về cachedTotalRevenue.
 */
float SessionManager::getTotalRevenue() const { return cachedTotalRevenue; }

/**
 * @brief Chức năng: Lấy tổng điện năng đã cung cấp của toàn hệ thống trong O(1).
 *        Nhiệm vụ: Trả về cachedTotalEnergy.
 */
float SessionManager::getTotalEnergyConsumed() const { return cachedTotalEnergy; }

/**
 * @brief Chức năng: Tra cứu tổng lượng kWh đã cấp của một trạm cụ thể trong O(1).
 *        Nhiệm vụ: Đọc từ bảng băm stationKWhMap (trả về 0.0f nếu trạm chưa có giao dịch).
 */
float SessionManager::getStationTotalKWh(const string& stationId) const {
    float kwh = 0.0f;
    return stationKWhMap.get(stationId, kwh) ? kwh : 0.0f;
}
