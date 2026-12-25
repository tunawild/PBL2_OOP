#include "Managers.h"
#include "Database.h"
#include <iostream>
#include <ctime>

using namespace std;

// =====================================================================
// BANG TRA CUU DIA DANH DA NANG TINH (DATA-DRIVEN - THAY 13 NHANH IF)
// =====================================================================
namespace {
    struct DaNangLandmark {
        const char* key1;
        const char* key2;       // Tu khoa thu 2 (OR neu requireBoth = false, AND neu true)
        bool requireBoth;
        double lat;
        double lon;
        double swapLat;         // Neu = 0.0 thi dung chung lat/lon
        double swapLon;
    };

    const DaNangLandmark kDaNangLandmarks[] = {
        { "bach khoa",       "nguyen luong bang", false, 16.075016, 108.152724, 16.074620, 108.153450 },
        { "cau rong",        "apec",              false, 16.058753, 108.223512, 16.059450, 108.223250 },
        { "vincom plaza",    "910a ngo quyen",    false, 16.071360, 108.230259, 0.0,       0.0        },
        { "lotte mart",      nullptr,             false, 16.034935, 108.229229, 0.0,       0.0        },
        { "nguyen van linh", "da nang",           true,  16.060460, 108.216379, 0.0,       0.0        },
        { "san bay da nang", nullptr,             false, 16.055420, 108.202380, 0.0,       0.0        },
        { "my khe",          "bien dong",         false, 16.068351, 108.245934, 0.0,       0.0        },
        { "helio",           nullptr,             false, 16.036183, 108.224724, 0.0,       0.0        },
        { "hoa khanh",       nullptr,             false, 16.082950, 108.134621, 0.0,       0.0        },
        { "fpt complex",     nullptr,             false, 15.979590, 108.262048, 0.0,       0.0        },
        { "vinmec",          nullptr,             false, 16.037732, 108.210345, 0.0,       0.0        },
        { "ga da nang",      nullptr,             false, 16.071583, 108.209269, 0.0,       0.0        },
        { "cho han",         nullptr,             false, 16.068353, 108.224283, 0.0,       0.0        }
    };

    bool matchLandmark(const string& text, const DaNangLandmark& lm) {
        bool m1 = Algorithm::containsText(text, lm.key1);
        if (!lm.key2) return m1;
        bool m2 = Algorithm::containsText(text, lm.key2);
        return lm.requireBoth ? (m1 && m2) : (m1 || m2);
    }
}

// =====================================================================
// CAI DAT LOP USER MANAGER (INDEXEDSTORE<T> + BANG BAM USERNAME O(1))
// =====================================================================

UserManager::UserManager() : loggedInUser(nullptr) {}

void UserManager::rebuildCustomerUserIndex() {
    customerUserIndex.clear();
    const MyVector<Customer>& list = customerStore.raw();
    for (size_t i = 0; i < list.size(); ++i) {
        customerUserIndex.put(list[i].getUsername(), i);
    }
}

void UserManager::rebuildAdminUserIndex() {
    adminUserIndex.clear();
    const MyVector<Admin>& list = adminStore.raw();
    for (size_t i = 0; i < list.size(); ++i) {
        adminUserIndex.put(list[i].getUsername(), i);
    }
}

void UserManager::refreshLoggedInPointer(const string& loggedInId, UserRole role) {
    if (loggedInId.empty()) return;
    if (role == ROLE_ADMIN) {
        loggedInUser = adminStore.findById(loggedInId);
    } else {
        loggedInUser = customerStore.findById(loggedInId);
    }
}

void UserManager::loadData() {
    adminStore.clear();
    customerStore.clear();
    customerUserIndex.clear();
    adminUserIndex.clear();

    MyVector<Admin> loadedAdmins;
    if (Database::loadUsers(loadedAdmins, customerStore.raw())) {
        for (size_t i = 0; i < loadedAdmins.size(); ++i) {
            addAdmin(loadedAdmins[i]);
        }
        customerStore.rebuildIndex();
        rebuildCustomerUserIndex();
    } else {
        cerr << "[UserManager] Khong the doc du lieu nguoi dung tu SQL Server: "
             << Database::getLastError() << endl;
    }
}

void UserManager::saveData() {
    if (!Database::saveUsers(adminStore.raw(), customerStore.raw())) {
        cerr << "[UserManager] Khong the luu du lieu nguoi dung vao SQL Server: "
             << Database::getLastError() << endl;
    }
}

bool UserManager::adminIdExists(const string& id) const {
    return adminStore.contains(id);
}

bool UserManager::addAdmin(const Admin& a) {
    if (a.getId().empty() || adminStore.contains(a.getId()) || adminUserIndex.contains(a.getUsername())) {
        return false;
    }
    string loggedInId = (loggedInUser && loggedInUser->getRole() == ROLE_ADMIN) ? loggedInUser->getId() : "";
    adminStore.add(a);
    adminUserIndex.put(a.getUsername(), adminStore.size() - 1);
    refreshLoggedInPointer(loggedInId, ROLE_ADMIN);
    return true;
}

bool UserManager::login(const string& username, const string& password) {
    size_t idx = 0;
    MyVector<Admin>& admins = adminStore.raw();
    if (adminUserIndex.get(username, idx) && idx < admins.size() && admins[idx].getUsername() == username) {
        if (admins[idx].checkPassword(password)) {
            loggedInUser = &admins[idx];
            return true;
        }
    }
    MyVector<Customer>& customers = customerStore.raw();
    if (customerUserIndex.get(username, idx) && idx < customers.size() && customers[idx].getUsername() == username) {
        if (customers[idx].checkPassword(password)) {
            loggedInUser = &customers[idx];
            return true;
        }
    }
    return false;
}

void UserManager::logout() {
    loggedInUser = nullptr;
}

User* UserManager::getLoggedInUser() {
    return loggedInUser;
}

MyVector<Customer>& UserManager::getCustomers() {
    return customerStore.raw();
}

const MyVector<Admin>& UserManager::getAdmins() const {
    return adminStore.raw();
}

Customer* UserManager::getCustomerById(const string& id) {
    return customerStore.findById(id);
}

void UserManager::addCustomer(const Customer& c) {
    string loggedInId = (loggedInUser && loggedInUser->getRole() == ROLE_CUSTOMER) ? loggedInUser->getId() : "";
    customerStore.add(c);
    customerUserIndex.put(c.getUsername(), customerStore.size() - 1);
    refreshLoggedInPointer(loggedInId, ROLE_CUSTOMER);
}

bool UserManager::updateCustomer(const string& id, const string& name, const string& phone,
                                 const string& licensePlate, const string& carModel,
                                 float capacity, float batPct, const string& newPass,
                                 int vehicleTypeInt) {
    Customer* c = customerStore.findById(id);
    if (!c) return false;

    if (vehicleTypeInt == 0 || vehicleTypeInt == 1) {
        c->setVehicleType((VehicleType)vehicleTypeInt);
    }
    c->setName(name);
    c->setPhone(phone);
    c->setLicensePlate(licensePlate);
    c->setCarModel(carModel);
    if (capacity > 0.0f) c->setBatteryCapacity(capacity);
    c->setBatteryPercent(batPct);
    if (!newPass.empty()) c->setPassword(newPass);
    return true;
}

bool UserManager::deleteCustomer(const string& id) {
    string loggedInId = (loggedInUser && loggedInUser->getRole() == ROLE_CUSTOMER) ? loggedInUser->getId() : "";
    if (!customerStore.removeById(id)) return false;
    rebuildCustomerUserIndex();
    refreshLoggedInPointer(loggedInId, ROLE_CUSTOMER);
    return true;
}

bool UserManager::usernameExists(const string& username) {
    return adminUserIndex.contains(username) || customerUserIndex.contains(username);
}

string UserManager::generateNextCustomerId() {
    return customerStore.generateNextId("C");
}

bool UserManager::topupCustomerBalance(const string& customerId, float amount) {
    Customer* c = customerStore.findById(customerId);
    if (!c || amount <= 0.0f) return false;
    c->addBalance(amount);
    return true;
}

void UserManager::sortCustomersByBalance(bool ascending) {
    string loggedInId = (loggedInUser && loggedInUser->getRole() == ROLE_CUSTOMER) ? loggedInUser->getId() : "";
    if (ascending) {
        customerStore.raw().sortAscending();
    } else {
        customerStore.raw().sortDescending();
    }
    customerStore.rebuildIndex();
    rebuildCustomerUserIndex();
    refreshLoggedInPointer(loggedInId, ROLE_CUSTOMER);
}

// =====================================================================
// CAI DAT LOP STATION MANAGER (INDEXEDSTORE<T> + BANG DIA DANH TINH)
// =====================================================================

StationManager::StationManager() : dataVersion(1) {}

void StationManager::loadData() {
    stationStore.clear();
    swapStore.clear();

    if (Database::loadStations(stationStore.raw(), swapStore.raw())) {
        ensureDefaultCoordinates();
        stationStore.rebuildIndex();
        swapStore.rebuildIndex();
        markModified();
    } else {
        cerr << "[StationManager] Khong the doc du lieu tram tu SQL Server: "
             << Database::getLastError() << endl;
    }
}

void StationManager::saveData() {
    if (!Database::saveStations(stationStore.raw(), swapStore.raw())) {
        cerr << "[StationManager] Khong the luu du lieu tram vao SQL Server: "
             << Database::getLastError() << endl;
    }
}

MyVector<ChargingStation>& StationManager::getStations() {
    return stationStore.raw();
}

ChargingStation* StationManager::getStationById(const string& id) {
    return stationStore.findById(id);
}

void StationManager::addStation(const ChargingStation& st) {
    stationStore.add(st);
    markModified();
}

bool StationManager::deleteStation(const string& id) {
    bool removed = stationStore.removeByIdIf(id, [](const ChargingStation& st) {
        const MyVector<ChargingPort>& ports = st.getPorts();
        for (size_t i = 0; i < ports.size(); ++i) {
            if (ports[i].getStatus() == OCCUPIED) return false;
        }
        return true;
    });
    if (removed) markModified();
    return removed;
}

void StationManager::updateStation(const string& id, const string& name, const string& address) {
    ChargingStation* st = stationStore.findById(id);
    if (st) {
        st->setName(name);
        st->setAddress(address);
        markModified();
    }
}

void StationManager::addPortToStation(const string& stationId, const ChargingPort& port) {
    ChargingStation* st = stationStore.findById(stationId);
    if (st) {
        st->addPort(port);
        markModified();
    }
}

bool StationManager::deletePort(const string& stationId, const string& portId) {
    ChargingStation* st = stationStore.findById(stationId);
    if (!st) return false;
    ChargingPort* p = st->getPortById(portId);
    if (p && p->getStatus() == OCCUPIED) return false;
    bool ok = st->removePort(portId);
    if (ok) markModified();
    return ok;
}

void StationManager::updatePortStatus(const string& stationId, const string& portId, PortStatus newStatus) {
    ChargingStation* st = stationStore.findById(stationId);
    if (!st) return;
    if (ChargingPort* p = st->getPortById(portId)) {
        p->setStatus(newStatus);
        markModified();
    }
}

void StationManager::updatePortPrice(const string& stationId, const string& portId, float newPrice) {
    ChargingStation* st = stationStore.findById(stationId);
    if (!st) return;
    if (ChargingPort* p = st->getPortById(portId)) {
        p->setPricePerKWh(newPrice);
        markModified();
    }
}

string StationManager::generateNextStationId() {
    return stationStore.generateNextId("ST");
}

string StationManager::generateNextPortId(const string& stationId) {
    ChargingStation* st = stationStore.findById(stationId);
    if (!st) return "P01";
    return Algorithm::generateNextId(st->getPorts(), "P",
        [](const ChargingPort& p) { return p.getPortId(); });
}

void StationManager::ensureDefaultCoordinates() {
    auto fixCoords = [](StationBase& st, int idx) {
        string text = st.getName() + " " + st.getAddress();
        const size_t count = sizeof(kDaNangLandmarks) / sizeof(kDaNangLandmarks[0]);
        for (size_t k = 0; k < count; ++k) {
            if (matchLandmark(text, kDaNangLandmarks[k])) {
                bool useSwap = st.isSwapStation() && kDaNangLandmarks[k].swapLat != 0.0;
                st.setCoordinates(
                    useSwap ? kDaNangLandmarks[k].swapLat : kDaNangLandmarks[k].lat,
                    useSwap ? kDaNangLandmarks[k].swapLon : kDaNangLandmarks[k].lon
                );
                return;
            }
        }
        if (st.hasCoordinates()) return;
        double lat = 16.0610 + ((idx % 4) - 1) * 0.0065;
        double lon = 108.2080 + ((idx / 4) % 4 - 1) * 0.0080;
        st.setCoordinates(lat, lon);
    };

    MyVector<ChargingStation>& stations = stationStore.raw();
    for (size_t i = 0; i < stations.size(); ++i) fixCoords(stations[i], (int)i);
    MyVector<SwapStation>& swaps = swapStore.raw();
    for (size_t i = 0; i < swaps.size(); ++i) fixCoords(swaps[i], (int)i);
}

int StationManager::syncStationsFromApi(const MyVector<ApiStationInfo>& apiList, int& outAdded, int& outUpdated) {
    outAdded = 0;
    outUpdated = 0;
    MyVector<ChargingStation>& stations = stationStore.raw();

    // 1. Loai bo cac tram nam ngoai dia ban Da Nang (neu khong co cong dang sac)
    for (size_t i = stations.size(); i > 0; --i) {
        size_t idx = i - 1;
        if (!MapService::isInDaNang(stations[idx].getLatitude(), stations[idx].getLongitude())) {
            bool busy = false;
            for (const auto& p : stations[idx].getPorts()) {
                if (p.getStatus() == OCCUPIED) { busy = true; break; }
            }
            if (!busy) stations.removeAt(idx);
        }
    }

    // 2. Dong bo & cap nhat chinh xac toa do GPS + dia chi tung tram tai Da Nang
    const size_t lmCount = sizeof(kDaNangLandmarks) / sizeof(kDaNangLandmarks[0]);
    for (size_t i = 0; i < apiList.size(); ++i) {
        const ApiStationInfo& info = apiList[i];
        if (!MapService::isInDaNang(info.lat, info.lon)) continue;

        ChargingStation* existing = nullptr;
        for (size_t j = 0; j < stations.size(); ++j) {
            bool nearCoord = stations[j].hasCoordinates() &&
                             MapService::haversineKm(stations[j].getLatitude(), stations[j].getLongitude(), info.lat, info.lon) < 0.35;
            bool sameName = Algorithm::containsText(stations[j].getName(), info.name) ||
                            Algorithm::containsText(info.name, stations[j].getName());
            if (!sameName) {
                for (size_t k = 0; k < lmCount; ++k) {
                    if (Algorithm::containsText(stations[j].getName(), kDaNangLandmarks[k].key1) &&
                        Algorithm::containsText(info.name, kDaNangLandmarks[k].key1)) {
                        sameName = true;
                        break;
                    }
                }
            }
            if (nearCoord || sameName) {
                existing = &stations[j];
                break;
            }
        }

        if (existing) {
            existing->setCoordinates(info.lat, info.lon);
            existing->setAddress(info.address);
            outUpdated++;
        } else {
            ChargingStation st(generateNextStationId(), info.name, info.address, 0.0f, info.lat, info.lon);
            st.addPort(ChargingPort("P01", AC_STANDARD, 22.0f, 3500.0f, AVAILABLE, ""));
            if (info.suggestedPorts >= 2) {
                st.addPort(ChargingPort("P02", DC_FAST, 60.0f, 4200.0f, AVAILABLE, ""));
            }
            if (info.suggestedPorts >= 3) {
                float pwr3 = (info.maxPowerKW >= 150.0f) ? 150.0f : 60.0f;
                PortType t3 = (pwr3 >= 150.0f) ? DC_SUPERCHARGE : DC_FAST;
                st.addPort(ChargingPort("P03", t3, pwr3, (t3 == DC_SUPERCHARGE ? 5000.0f : 4200.0f), AVAILABLE, ""));
            }
            if (info.suggestedPorts >= 4) {
                float pwr4 = (info.maxPowerKW >= 250.0f) ? 250.0f : 150.0f;
                st.addPort(ChargingPort("P04", DC_SUPERCHARGE, pwr4, (pwr4 >= 250.0f ? 5500.0f : 5000.0f), AVAILABLE, ""));
            }
            stationStore.add(st);
            outAdded++;
        }
    }

    ensureDefaultCoordinates();
    stationStore.rebuildIndex();
    markModified();
    return outAdded + outUpdated;
}

// --- Quan ly SwapStation (Tu doi pin) ---
MyVector<SwapStation>& StationManager::getSwapStations() {
    return swapStore.raw();
}

SwapStation* StationManager::getSwapStationById(const string& id) {
    return swapStore.findById(id);
}

void StationManager::addSwapStation(const SwapStation& sw) {
    swapStore.add(sw);
    markModified();
}

bool StationManager::deleteSwapStation(const string& id) {
    bool ok = swapStore.removeById(id);
    if (ok) markModified();
    return ok;
}

void StationManager::updateSwapStation(const string& id, const string& name, const string& address, int totalSlots, float swapFee) {
    SwapStation* sw = swapStore.findById(id);
    if (sw) {
        sw->setName(name);
        sw->setAddress(address);
        if (totalSlots > 0) sw->setTotalSlots(totalSlots);
        if (swapFee > 0.0f) sw->setSwapFee(swapFee);
        markModified();
    }
}

void StationManager::restockSwapStation(const string& id) {
    SwapStation* sw = swapStore.findById(id);
    if (sw) {
        sw->restockAllBatteries();
        markModified();
    }
}

string StationManager::generateNextSwapStationId() {
    return swapStore.generateNextId("SW");
}

int StationManager::getTotalStations() const { return (int)stationStore.size(); }
int StationManager::getTotalSwapStations() const { return (int)swapStore.size(); }

int StationManager::getTotalPorts() const {
    int sum = 0;
    for (const auto& st : stationStore.raw()) sum += st.getTotalUnits();
    return sum;
}

int StationManager::getPortsByStatus(PortStatus status) const {
    int sum = 0;
    for (const auto& st : stationStore.raw()) {
        for (const auto& p : st.getPorts()) {
            if (p.getStatus() == status) sum++;
        }
    }
    return sum;
}

// =====================================================================
// CAI DAT LOP SESSION MANAGER (INDEXEDSTORE<T> + O(1) DERIVED INDEXES)
// =====================================================================

SessionManager::SessionManager()
    : cachedTotalRevenue(0.0f), cachedTotalEnergy(0.0f), invoiceSortMode(0),
      cachedSortMode(-1), displayCacheDirty(true) {}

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

void SessionManager::loadData() {
    sessionStore.clear();
    invoices.clear();
    activeCustIndex.clear();
    customerHistorySet.clear();
    stationKWhMap.clear();
    cachedTotalRevenue = 0.0f;
    cachedTotalEnergy = 0.0f;
    displayCacheDirty = true;

    if (Database::loadSessionsAndInvoices(sessionStore.raw(), invoices)) {
        rebuildSessionDerivedIndexes();
        for (size_t i = 0; i < invoices.size(); ++i) {
            cachedTotalRevenue += invoices[i].getTotalAmount();
        }
        // Khoi phuc thu tu chuan theo thoi gian lap bang MergeSort O(n log n) on dinh
        invoices.sort([](const Invoice& a, const Invoice& b) {
            return a.getDate() < b.getDate();
        });
    } else {
        cerr << "[SessionManager] Khong the doc phien sac/hoa don tu SQL Server: "
             << Database::getLastError() << endl;
    }
}

void SessionManager::saveData() {
    if (!Database::saveSessionsAndInvoices(sessionStore.raw(), invoices)) {
        cerr << "[SessionManager] Khong the luu phien sac/hoa don vao SQL Server: "
             << Database::getLastError() << endl;
    }
}

MyVector<ChargingSession>& SessionManager::getSessions() { return sessionStore.raw(); }
MyVector<Invoice>& SessionManager::getInvoices() { return invoices; }

ChargingSession* SessionManager::getSessionById(const string& sessionId) {
    return sessionStore.findById(sessionId);
}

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

bool SessionManager::hasCustomerHistory(const string& customerId) const {
    return customerHistorySet.contains(customerId); // Tra cuu O(1) qua Bang bam
}

Invoice* SessionManager::getLastInvoice(const string& customerId) {
    Invoice* best = nullptr;
    for (auto& inv : invoices) {
        if (inv.getCustomerId() != customerId) continue;
        if (!best || inv.getDate() >= best->getDate()) best = &inv;
    }
    return best;
}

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

void SessionManager::sortInvoicesByAmount(bool ascending) {
    int nextMode = ascending ? 1 : 2;
    if (invoiceSortMode != nextMode) {
        invoiceSortMode = nextMode;
        displayCacheDirty = true;
    }
}

void SessionManager::sortInvoicesByDate(bool ascending) {
    int nextMode = ascending ? 3 : 4;
    if (invoiceSortMode != nextMode) {
        invoiceSortMode = nextMode;
        displayCacheDirty = true;
    }
}

int SessionManager::getInvoiceSortMode() const { return invoiceSortMode; }

void SessionManager::resetInvoiceSort() {
    if (invoiceSortMode != 0) {
        invoiceSortMode = 0;
        displayCacheDirty = true;
    }
}

MyVector<Invoice> SessionManager::getInvoicesForDisplay() const {
    // Memoization / Dirty-Flag Cache: chi chay MergeSort O(n log n) khi thay doi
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

bool SessionManager::startSession(const string& customerId, const string& stationId,
                                  const string& portId, StationManager& sm, UserManager& um) {
    if (getActiveSession(customerId) != nullptr) return false;

    ChargingStation* st = sm.getStationById(stationId);
    if (!st) return false;

    Customer* c = um.getCustomerById(customerId);
    if (c && c->getVehicle() && !st->isVehicleSupported(*c->getVehicle())) {
        return false;
    }

    ChargingPort* p = st->getPortById(portId);
    if (!p || p->getStatus() != AVAILABLE) return false;

    string sId = "SES_" + to_string(time(0));
    sessionStore.add(ChargingSession(sId, customerId, stationId, portId, time(0)));
    activeCustIndex.put(customerId, sessionStore.size() - 1);
    customerHistorySet.put(customerId, true);

    p->setStatus(OCCUPIED);
    p->setCurrentSessionId(sId);
    sm.markModified();
    return true;
}

bool SessionManager::endSession(const string& customerId, StationManager& sm, UserManager& um) {
    // Tra cuu phien dang sac O(1) thay vi duyet toan bo mang sessions O(n)
    ChargingSession* s = getActiveSession(customerId);
    if (!s) return false;

    ChargingStation* st = sm.getStationById(s->getStationId());
    if (!st) return false;
    ChargingPort* p = st->getPortById(s->getPortId());
    if (!p) return false;

    long long endT = time(0);
    long long duration = endT - s->getStartTime();
    if (duration <= 0) duration = 1;

    Customer* c = um.getCustomerById(customerId);
    float price = (p->getPricePerKWh() > 0.0f) ? p->getPricePerKWh() : 3500.0f;

    float simulatedHours = (duration * 60.0f) / 3600.0f;
    float energy = p->getPowerKW() * simulatedHours;
    if (energy < 0.2f) energy = 0.2f;

    if (c) {
        float cap = (c->getBatteryCapacity() > 0.0f) ? c->getBatteryCapacity() : 75.0f;
        float maxNeededKWh = cap * (100.0f - c->getBatteryPercent()) / 100.0f;
        if (maxNeededKWh < 0.0f) maxNeededKWh = 0.0f;
        if (energy > maxNeededKWh) energy = maxNeededKWh;
    }

    float totalCost = st->calculateServiceCost(energy, price);
    if (c && totalCost > c->getBalance()) {
        totalCost = c->getBalance();
        energy = totalCost / price;
    }

    if (c) {
        float cap = (c->getBatteryCapacity() > 0.0f) ? c->getBatteryCapacity() : 75.0f;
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
    sm.markModified();

    string invId = "INV_" + to_string(time(0));
    invoices.push_back(Invoice(invId, s->getSessionId(), customerId, totalCost, endT));
    customerHistorySet.put(customerId, true);
    cachedTotalRevenue += totalCost;
    displayCacheDirty = true;
    return true;
}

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
    sm.markModified();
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

float SessionManager::getTotalRevenue() const { return cachedTotalRevenue; }
float SessionManager::getTotalEnergyConsumed() const { return cachedTotalEnergy; }

float SessionManager::getStationTotalKWh(const string& stationId) const {
    float kwh = 0.0f;
    return stationKWhMap.get(stationId, kwh) ? kwh : 0.0f;
}

// =====================================================================
// CAI DAT LOP DATA MANAGER
// =====================================================================

void DataManager::loadAll(UserManager& um, StationManager& sm, SessionManager& sem) {
    Database::initialize();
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

void DataManager::saveAll(UserManager& um, StationManager& sm, SessionManager& sem) {
    if (!Database::saveAll(um.getAdmins(), um.getCustomers(),
                           sm.getStations(), sm.getSwapStations(),
                           sem.getSessions(), sem.getInvoices())) {
        cerr << "[DataManager] Khong the luu du lieu vao SQL Server: "
             << Database::getLastError() << endl;
    }
}

void DataManager::shutdown() {
    Database::shutdown();
}
