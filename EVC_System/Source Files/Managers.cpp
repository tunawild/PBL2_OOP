#include "Managers.h"
#include "Database.h"
#include <iostream>
#include <ctime>
#include <cstdio>

using namespace std;

// =====================================================================
// CAI DAT LOP USER MANAGER
// =====================================================================

UserManager::UserManager() : loggedInUser(nullptr) {}

void UserManager::rebuildCustomerIndex() {
    customerIdIndex.clear();
    customerUserIndex.clear();
    for (size_t i = 0; i < customers.size(); ++i) {
        customerIdIndex.put(customers[i].getId(), i);
        customerUserIndex.put(customers[i].getUsername(), i);
    }
}

void UserManager::rebuildAdminIndex() {
    adminUserIndex.clear();
    for (size_t i = 0; i < admins.size(); ++i) {
        adminUserIndex.put(admins[i].getUsername(), i);
    }
}

void UserManager::loadData() {
    admins.clear();
    customers.clear();
    customerIdIndex.clear();
    customerUserIndex.clear();
    adminUserIndex.clear();

    MyVector<Admin> loadedAdmins;
    if (Database::loadUsers(loadedAdmins, customers)) {
        for (size_t i = 0; i < loadedAdmins.size(); ++i) {
            addAdmin(loadedAdmins[i]);
        }
        rebuildCustomerIndex();
    } else {
        cerr << "[UserManager] Khong the doc du lieu nguoi dung tu SQL Server: "
             << Database::getLastError() << endl;
    }
}

void UserManager::saveData() {
    if (!Database::saveUsers(admins, customers)) {
        cerr << "[UserManager] Khong the luu du lieu nguoi dung vao SQL Server: "
             << Database::getLastError() << endl;
    }
}

bool UserManager::adminIdExists(const string& id) const {
    for (const auto& a : admins) {
        if (a.getId() == id) return true;
    }
    return false;
}

bool UserManager::addAdmin(const Admin& a) {
    if (a.getId().empty() || adminIdExists(a.getId())) return false;
    if (adminUserIndex.contains(a.getUsername())) return false;
    string loggedInId = (loggedInUser && loggedInUser->getRole() == ROLE_ADMIN) ? loggedInUser->getId() : "";
    admins.push_back(a);
    adminUserIndex.put(a.getUsername(), admins.size() - 1);
    // MyVector co the cap phat lai vung nho => cap nhat lai con tro nguoi dung dang dang nhap
    if (!loggedInId.empty()) {
        for (auto& x : admins) {
            if (x.getId() == loggedInId) { loggedInUser = &x; break; }
        }
    }
    return true;
}

bool UserManager::login(const string& username, const string& password) {
    // Tra cuu O(1) qua Bang bam adminUserIndex va customerUserIndex
    size_t idx = 0;
    if (adminUserIndex.get(username, idx) && idx < admins.size() && admins[idx].getUsername() == username) {
        if (admins[idx].checkPassword(password)) {
            loggedInUser = &admins[idx];
            return true;
        }
    }
    if (customerUserIndex.get(username, idx) && idx < customers.size() && customers[idx].getUsername() == username) {
        if (customers[idx].checkPassword(password)) {
            loggedInUser = &customers[idx];
            return true;
        }
    }
    // Fallback O(n) neu chi muc can dong bo
    for (auto& a : admins) {
        if (a.getUsername() == username && a.checkPassword(password)) {
            rebuildAdminIndex();
            loggedInUser = &a;
            return true;
        }
    }
    for (auto& c : customers) {
        if (c.getUsername() == username && c.checkPassword(password)) {
            rebuildCustomerIndex();
            loggedInUser = &c;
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
    return customers;
}

const MyVector<Admin>& UserManager::getAdmins() const {
    return admins;
}

Customer* UserManager::getCustomerById(const string& id) {
    // Tra cuu O(1) qua Bang bam (MyHashMap)
    size_t idx = 0;
    if (customerIdIndex.get(id, idx) && idx < customers.size() && customers[idx] == id) {
        return &customers[idx];
    }
    // Fallback O(n) va dong bo lai chi muc neu mang bi thay doi
    for (size_t i = 0; i < customers.size(); ++i) {
        if (customers[i] == id) {
            rebuildCustomerIndex();
            return &customers[i];
        }
    }
    return nullptr;
}

void UserManager::addCustomer(const Customer& c) {
    string loggedInId = (loggedInUser && loggedInUser->getRole() == ROLE_CUSTOMER) ? loggedInUser->getId() : "";
    customers.push_back(c);
    customerIdIndex.put(c.getId(), customers.size() - 1);
    customerUserIndex.put(c.getUsername(), customers.size() - 1);
    if (!loggedInId.empty()) {
        loggedInUser = getCustomerById(loggedInId);
    }
}

bool UserManager::updateCustomer(const string& id, const string& name, const string& phone,
                                 const string& licensePlate, const string& carModel,
                                 float capacity, float batPct, const string& newPass,
                                 int vehicleTypeInt) {
    Customer* c = getCustomerById(id);
    if (!c) return false;

    string loggedInId = loggedInUser ? loggedInUser->getId() : "";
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

    if (!loggedInId.empty() && loggedInUser && loggedInUser->getRole() == ROLE_CUSTOMER) {
        loggedInUser = getCustomerById(loggedInId);
    }
    return true;
}

bool UserManager::deleteCustomer(const string& id) {
    string loggedInId = (loggedInUser && loggedInUser->getRole() == ROLE_CUSTOMER) ? loggedInUser->getId() : "";
    for (auto it = customers.begin(); it != customers.end(); ++it) {
        if (*it == id) {
            customers.erase(it);
            rebuildCustomerIndex();
            if (!loggedInId.empty()) {
                loggedInUser = getCustomerById(loggedInId);
            }
            return true;
        }
    }
    return false;
}

bool UserManager::usernameExists(const string& username) {
    // Kiem tra trung username O(1) qua Bang bam
    if (adminUserIndex.contains(username) || customerUserIndex.contains(username)) {
        return true;
    }
    return false;
}

string UserManager::generateNextCustomerId() {
    int maxId = 0;
    for (auto& c : customers) {
        string cid = c.getId();
        if (cid.size() > 1 && cid[0] == 'C') {
            try {
                int num = stoi(cid.substr(1));
                if (num > maxId) maxId = num;
            } catch (...) {}
        }
    }
    maxId++;
    char buf[16];
    sprintf(buf, "C%02d", maxId);
    return string(buf);
}

bool UserManager::topupCustomerBalance(const string& customerId, float amount) {
    Customer* c = getCustomerById(customerId);
    if (c && amount > 0) {
        c->addBalance(amount);
        return true;
    }
    return false;
}

void UserManager::sortCustomersByBalance(bool ascending) {
    string loggedInId = (loggedInUser && loggedInUser->getRole() == ROLE_CUSTOMER) ? loggedInUser->getId() : "";
    if (ascending) {
        customers.sortAscending();  // QuickSort O(n log n) su dung operator> cua Customer
    } else {
        customers.sortDescending(); // QuickSort O(n log n) su dung operator< cua Customer
    }
    rebuildCustomerIndex();
    if (!loggedInId.empty()) {
        loggedInUser = getCustomerById(loggedInId);
    }
}

// =====================================================================
// CAI DAT LOP STATION MANAGER
// =====================================================================

StationManager::StationManager() {}

void StationManager::rebuildStationIndex() {
    stationIdIndex.clear();
    for (size_t i = 0; i < stations.size(); ++i) {
        stationIdIndex.put(stations[i].getStationId(), i);
    }
}

void StationManager::rebuildSwapIndex() {
    swapIdIndex.clear();
    for (size_t i = 0; i < swapStations.size(); ++i) {
        swapIdIndex.put(swapStations[i].getStationId(), i);
    }
}

void StationManager::loadData() {
    stations.clear();
    swapStations.clear();
    stationIdIndex.clear();
    swapIdIndex.clear();

    if (Database::loadStations(stations, swapStations)) {
        ensureDefaultCoordinates();
        rebuildStationIndex();
        rebuildSwapIndex();
    } else {
        cerr << "[StationManager] Khong the doc du lieu tram tu SQL Server: "
             << Database::getLastError() << endl;
    }
}

void StationManager::saveData() {
    if (!Database::saveStations(stations, swapStations)) {
        cerr << "[StationManager] Khong the luu du lieu tram vao SQL Server: "
             << Database::getLastError() << endl;
    }
}

MyVector<ChargingStation>& StationManager::getStations() {
    return stations;
}

ChargingStation* StationManager::getStationById(const string& id) {
    // Tra cuu O(1) qua Bang bam (MyHashMap)
    size_t idx = 0;
    if (stationIdIndex.get(id, idx) && idx < stations.size() && stations[idx] == id) {
        return &stations[idx];
    }
    for (size_t i = 0; i < stations.size(); ++i) {
        if (stations[i] == id) {
            rebuildStationIndex();
            return &stations[i];
        }
    }
    return nullptr;
}

void StationManager::addStation(const ChargingStation& st) {
    stations.push_back(st);
    stationIdIndex.put(st.getStationId(), stations.size() - 1);
}

bool StationManager::deleteStation(const string& id) {
    for (auto it = stations.begin(); it != stations.end(); ++it) {
        if (*it == id) {
            for (auto& p : it->getPorts()) {
                if (p.getStatus() == OCCUPIED) return false;
            }
            stations.erase(it);
            rebuildStationIndex();
            return true;
        }
    }
    return false;
}

void StationManager::updateStation(const string& id, const string& name, const string& address) {
    ChargingStation* st = getStationById(id);
    if (st) {
        st->setName(name);
        st->setAddress(address);
    }
}

void StationManager::addPortToStation(const string& stationId, const ChargingPort& port) {
    ChargingStation* st = getStationById(stationId);
    if (st) {
        st->addPort(port);
    }
}

bool StationManager::deletePort(const string& stationId, const string& portId) {
    ChargingStation* st = getStationById(stationId);
    if (!st) return false;
    ChargingPort* p = st->getPortById(portId);
    if (p && p->getStatus() == OCCUPIED) {
        return false;
    }
    return st->removePort(portId);
}

void StationManager::updatePortStatus(const string& stationId, const string& portId, PortStatus newStatus) {
    ChargingStation* st = getStationById(stationId);
    if (st) {
        ChargingPort* p = st->getPortById(portId);
        if (p) p->setStatus(newStatus);
    }
}

void StationManager::updatePortPrice(const string& stationId, const string& portId, float newPrice) {
    ChargingStation* st = getStationById(stationId);
    if (st) {
        ChargingPort* p = st->getPortById(portId);
        if (p) p->setPricePerKWh(newPrice);
    }
}

string StationManager::generateNextStationId() {
    int maxId = 0;
    for (auto& s : stations) {
        string sid = s.getStationId();
        if (sid.size() > 2 && sid.substr(0, 2) == "ST") {
            try {
                int num = stoi(sid.substr(2));
                if (num > maxId) maxId = num;
            } catch (...) {}
        }
    }
    maxId++;
    char buf[16];
    sprintf(buf, "ST%02d", maxId);
    return string(buf);
}

string StationManager::generateNextPortId(const string& stationId) {
    ChargingStation* st = getStationById(stationId);
    int maxId = 0;
    if (st) {
        for (auto& p : st->getPorts()) {
            string pid = p.getPortId();
            if (pid.size() > 1 && pid[0] == 'P') {
                try {
                    int num = stoi(pid.substr(1));
                    if (num > maxId) maxId = num;
                } catch (...) {}
            }
        }
    }
    maxId++;
    char buf[16];
    sprintf(buf, "P%02d", maxId);
    return string(buf);
}

void StationManager::ensureDefaultCoordinates() {
    auto fixCoords = [](StationBase& st, int idx, bool isSwap) {
        string n = st.getName() + " " + st.getAddress();
        // Luon chuan hoa lai cac tram quen thuoc tai Da Nang ve dung toa do dat lien chinh xac
        if (Algorithm::containsBMH(n, "bach khoa") || Algorithm::containsBMH(n, "nguyen luong bang")) {
            st.setCoordinates(isSwap ? 16.074620 : 16.075016, isSwap ? 108.153450 : 108.152724);
            return;
        }
        if (Algorithm::containsBMH(n, "cau rong") || Algorithm::containsBMH(n, "apec")) {
            // Toa do bo Tay Cau Rong (Cong vien APEC), tranh bi dat giua Song Han
            st.setCoordinates(isSwap ? 16.059450 : 16.058753, isSwap ? 108.223250 : 108.223512);
            return;
        }
        if (Algorithm::containsBMH(n, "vincom plaza") || Algorithm::containsBMH(n, "910a ngo quyen")) {
            st.setCoordinates(16.071360, 108.230259);
            return;
        }
        if (Algorithm::containsBMH(n, "lotte mart")) {
            st.setCoordinates(16.034935, 108.229229);
            return;
        }
        if (Algorithm::containsBMH(n, "nguyen van linh") && Algorithm::containsBMH(n, "da nang")) {
            st.setCoordinates(16.060460, 108.216379);
            return;
        }
        if (Algorithm::containsBMH(n, "san bay da nang")) {
            st.setCoordinates(16.055420, 108.202380);
            return;
        }
        if (Algorithm::containsBMH(n, "my khe") || Algorithm::containsBMH(n, "bien dong")) {
            st.setCoordinates(16.068351, 108.245934);
            return;
        }
        if (Algorithm::containsBMH(n, "helio")) {
            st.setCoordinates(16.036183, 108.224724);
            return;
        }
        if (Algorithm::containsBMH(n, "hoa khanh")) {
            st.setCoordinates(16.082950, 108.134621);
            return;
        }
        if (Algorithm::containsBMH(n, "fpt complex")) {
            st.setCoordinates(15.979590, 108.262048);
            return;
        }
        if (Algorithm::containsBMH(n, "vinmec")) {
            st.setCoordinates(16.037732, 108.210345);
            return;
        }
        if (Algorithm::containsBMH(n, "ga da nang")) {
            st.setCoordinates(16.071583, 108.209269);
            return;
        }
        if (Algorithm::containsBMH(n, "cho han")) {
            st.setCoordinates(16.068353, 108.224283);
            return;
        }

        if (st.hasCoordinates()) return;
        double lat = 16.0610 + ((idx % 4) - 1) * 0.0065;
        double lon = 108.2080 + ((idx / 4) % 4 - 1) * 0.0080;
        st.setCoordinates(lat, lon);
    };

    for (size_t i = 0; i < stations.size(); ++i) {
        fixCoords(stations[i], (int)i, false);
    }
    for (size_t i = 0; i < swapStations.size(); ++i) {
        fixCoords(swapStations[i], (int)i, true);
    }
}

int StationManager::syncStationsFromApi(const MyVector<ApiStationInfo>& apiList, int& outAdded, int& outUpdated) {
    outAdded = 0;
    outUpdated = 0;

    // 1. Loai bo cac tram nam ngoai dia ban Da Nang (neu khong co cong dang sac)
    for (size_t i = stations.size(); i > 0; --i) {
        size_t idx = i - 1;
        if (!MapService::isInDaNang(stations[idx].getLatitude(), stations[idx].getLongitude())) {
            bool busy = false;
            for (auto& p : stations[idx].getPorts()) {
                if (p.getStatus() == OCCUPIED) { busy = true; break; }
            }
            if (!busy) {
                stations.erase(stations.begin() + idx);
            }
        }
    }

    // 2. Dong bo & cap nhat chinh xac toa do GPS + dia chi tung tram tai Da Nang
    for (size_t i = 0; i < apiList.size(); ++i) {
        const ApiStationInfo& info = apiList[i];
        if (!MapService::isInDaNang(info.lat, info.lon)) continue;

        ChargingStation* existing = nullptr;

        for (size_t j = 0; j < stations.size(); ++j) {
            bool nearCoord = stations[j].hasCoordinates() &&
                             MapService::haversineKm(stations[j].getLatitude(), stations[j].getLongitude(), info.lat, info.lon) < 0.35;
            bool sameName = Algorithm::containsBMH(stations[j].getName(), info.name) ||
                            Algorithm::containsBMH(info.name, stations[j].getName());
            // Khop them cac ten ngan truyen thong (VD: "Tram Sac Bach Khoa" <-> "Trạm sạc VinFast ĐH Bách Khoa")
            if (!sameName) {
                const char* landmarks[] = {
                    "bach khoa", "cau rong", "vincom plaza", "lotte mart", "nguyen van linh",
                    "san bay da nang", "my khe", "helio", "hoa khanh", "fpt complex",
                    "vinmec", "ga da nang", "cho han", "truong sa", "ngo quyen"
                };
                for (const char* lm : landmarks) {
                    if (Algorithm::containsBMH(stations[j].getName(), lm) &&
                        Algorithm::containsBMH(info.name, lm)) {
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
            string newId = generateNextStationId();
            ChargingStation st(newId, info.name, info.address, 0.0f, info.lat, info.lon);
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
            addStation(st);
            outAdded++;
        }
    }

    // 3. Chuan hoa lai toa do cho ca cac tu doi pin
    ensureDefaultCoordinates();
    rebuildStationIndex();
    return outAdded + outUpdated;
}

// --- Quan ly SwapStation (Tu doi pin) ---
MyVector<SwapStation>& StationManager::getSwapStations() {
    return swapStations;
}

SwapStation* StationManager::getSwapStationById(const string& id) {
    // Tra cuu O(1) qua Bang bam (MyHashMap)
    size_t idx = 0;
    if (swapIdIndex.get(id, idx) && idx < swapStations.size() && swapStations[idx] == id) {
        return &swapStations[idx];
    }
    for (size_t i = 0; i < swapStations.size(); ++i) {
        if (swapStations[i] == id) {
            rebuildSwapIndex();
            return &swapStations[i];
        }
    }
    return nullptr;
}

void StationManager::addSwapStation(const SwapStation& sw) {
    swapStations.push_back(sw);
    swapIdIndex.put(sw.getStationId(), swapStations.size() - 1);
}

bool StationManager::deleteSwapStation(const string& id) {
    for (auto it = swapStations.begin(); it != swapStations.end(); ++it) {
        if (*it == id) {
            swapStations.erase(it);
            rebuildSwapIndex();
            return true;
        }
    }
    return false;
}

void StationManager::updateSwapStation(const string& id, const string& name, const string& address, int totalSlots, float swapFee) {
    SwapStation* sw = getSwapStationById(id);
    if (sw) {
        sw->setName(name);
        sw->setAddress(address);
        if (totalSlots > 0) sw->setTotalSlots(totalSlots);
        if (swapFee > 0.0f) sw->setSwapFee(swapFee);
    }
}

void StationManager::restockSwapStation(const string& id) {
    SwapStation* sw = getSwapStationById(id);
    if (sw) {
        sw->restockAllBatteries();
    }
}

string StationManager::generateNextSwapStationId() {
    int maxId = 0;
    for (auto& sw : swapStations) {
        string sid = sw.getStationId();
        if (sid.size() > 2 && sid.substr(0, 2) == "SW") {
            try {
                int num = stoi(sid.substr(2));
                if (num > maxId) maxId = num;
            } catch (...) {}
        }
    }
    maxId++;
    char buf[16];
    sprintf(buf, "SW%02d", maxId);
    return string(buf);
}

int StationManager::getTotalStations() const {
    return (int)stations.size();
}

int StationManager::getTotalSwapStations() const {
    return (int)swapStations.size();
}

int StationManager::getTotalPorts() const {
    int sum = 0;
    for (const auto& st : stations) {
        sum += (int)st.getPorts().size();
    }
    return sum;
}

int StationManager::getPortsByStatus(PortStatus status) const {
    int sum = 0;
    for (const auto& st : stations) {
        for (const auto& p : st.getPorts()) {
            if (p.getStatus() == status) sum++;
        }
    }
    return sum;
}

// =====================================================================
// CAI DAT LOP SESSION MANAGER
// =====================================================================

SessionManager::SessionManager()
    : cachedTotalRevenue(0.0f), cachedTotalEnergy(0.0f), invoiceSortMode(0),
      cachedSortMode(-1), displayCacheDirty(true) {}

void SessionManager::rebuildSessionIndex() {
    sessionIdIndex.clear();
    activeCustIndex.clear();
    stationKWhMap.clear();
    cachedTotalEnergy = 0.0f;
    for (size_t i = 0; i < sessions.size(); ++i) {
        sessionIdIndex.put(sessions[i].getSessionId(), i);
        if (sessions[i].getIsActive()) {
            activeCustIndex.put(sessions[i].getCustomerId(), i);
        }
        float e = sessions[i].getEnergyKWh();
        cachedTotalEnergy += e;
        float curSt = 0.0f;
        stationKWhMap.get(sessions[i].getStationId(), curSt);
        stationKWhMap.put(sessions[i].getStationId(), curSt + e);
    }
}

void SessionManager::loadData() {
    sessions.clear();
    invoices.clear();
    sessionIdIndex.clear();
    activeCustIndex.clear();
    stationKWhMap.clear();
    cachedTotalRevenue = 0.0f;
    cachedTotalEnergy = 0.0f;
    displayCacheDirty = true;

    if (Database::loadSessionsAndInvoices(sessions, invoices)) {
        rebuildSessionIndex();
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
    if (!Database::saveSessionsAndInvoices(sessions, invoices)) {
        cerr << "[SessionManager] Khong the luu phien sac/hoa don vao SQL Server: "
             << Database::getLastError() << endl;
    }
}

MyVector<ChargingSession>& SessionManager::getSessions() {
    return sessions;
}

MyVector<Invoice>& SessionManager::getInvoices() {
    return invoices;
}

ChargingSession* SessionManager::getSessionById(const string& sessionId) {
    // Tra cuu O(1) qua Bang bam (MyHashMap)
    size_t idx = 0;
    if (sessionIdIndex.get(sessionId, idx) && idx < sessions.size() && sessions[idx].getSessionId() == sessionId) {
        return &sessions[idx];
    }
    for (size_t i = 0; i < sessions.size(); ++i) {
        if (sessions[i].getSessionId() == sessionId) {
            rebuildSessionIndex();
            return &sessions[i];
        }
    }
    return nullptr;
}

ChargingSession* SessionManager::getActiveSession(const string& customerId) {
    // Tra cuu O(1) qua Bang bam activeCustIndex
    size_t idx = 0;
    if (activeCustIndex.get(customerId, idx) && idx < sessions.size()) {
        if (sessions[idx].getIsActive() && sessions[idx].getCustomerId() == customerId) {
            return &sessions[idx];
        }
    }
    for (size_t i = 0; i < sessions.size(); ++i) {
        if (sessions[i].getIsActive() && sessions[i].getCustomerId() == customerId) {
            activeCustIndex.put(customerId, i);
            return &sessions[i];
        }
    }
    return nullptr;
}

bool SessionManager::hasCustomerHistory(const string& customerId) const {
    for (size_t i = 0; i < sessions.size(); ++i) {
        if (sessions[i].getCustomerId() == customerId) return true;
    }
    for (size_t i = 0; i < invoices.size(); ++i) {
        if (invoices[i].getCustomerId() == customerId) return true;
    }
    return false;
}

Invoice* SessionManager::getLastInvoice(const string& customerId) {
    // Tra ve hoa don co thoi gian lap (timestamp) LON NHAT, khong phu thuoc thu tu mang.
    // Neu trung timestamp thi uu tien phan tu xuat hien sau (vua duoc them vao).
    Invoice* best = nullptr;
    for (auto& inv : invoices) {
        if (inv.getCustomerId() != customerId) continue;
        if (!best || inv.getDate() >= best->getDate()) best = &inv;
    }
    return best;
}

MyVector<Invoice> SessionManager::getInvoicesByCustomer(const string& customerId) {
    MyVector<Invoice> res;
    for (auto& inv : invoices) {
        if (inv.getCustomerId() == customerId) res.push_back(inv);
    }
    // Luon sap xep tang dan theo thoi gian (cu -> moi) de thu tu on dinh,
    // UI duyet nguoc de hien thi moi nhat truoc.
    res.sort([](const Invoice& a, const Invoice& b) {
        return a.getDate() < b.getDate();
    });
    return res;
}

void SessionManager::sortInvoicesByAmount(bool ascending) {
    // Chi ghi nhan che do sap xep; mang goc (dung de luu file) KHONG bi thay doi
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

int SessionManager::getInvoiceSortMode() const {
    return invoiceSortMode;
}

void SessionManager::resetInvoiceSort() {
    if (invoiceSortMode != 0) {
        invoiceSortMode = 0;
        displayCacheDirty = true;
    }
}

MyVector<Invoice> SessionManager::getInvoicesForDisplay() const {
    // Memoization / Dirty-Flag Cache: chi chay QuickSort / MergeSort O(n log n) DUNG 1 LAN
    // khi du lieu hoa don thay doi hoac khi Admin doi che do sap xep; cac frame sau tra ve O(1)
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
    if (c && c->getVehicle()) {
        if (!st->isVehicleSupported(*c->getVehicle())) {
            return false;
        }
    }

    ChargingPort* p = st->getPortById(portId);
    if (p && p->getStatus() == AVAILABLE) {
        string sId = "SES_" + to_string(time(0));
        ChargingSession ses(sId, customerId, stationId, portId, time(0));
        sessions.push_back(ses);
        sessionIdIndex.put(sId, sessions.size() - 1);
        activeCustIndex.put(customerId, sessions.size() - 1);

        p->setStatus(OCCUPIED);
        p->setCurrentSessionId(sId);
        return true;
    }
    return false;
}

bool SessionManager::endSession(const string& customerId, StationManager& sm, UserManager& um) {
    for (auto& s : sessions) {
        if (s.getIsActive() && s.getCustomerId() == customerId) {
            long long endT = time(0);
            long long duration = endT - s.getStartTime();
            if (duration <= 0) duration = 1;

            ChargingStation* st = sm.getStationById(s.getStationId());
            if (st) {
                ChargingPort* p = st->getPortById(s.getPortId());
                if (p) {
                    Customer* c = um.getCustomerById(customerId);
                    float price = p->getPricePerKWh();
                    if (price <= 0.0f) price = 3500.0f;

                    float simulatedHours = (duration * 60.0f) / 3600.0f;
                    float energy = p->getPowerKW() * simulatedHours;
                    if (energy < 0.2f) energy = 0.2f;

                    if (c) {
                        float cap = c->getBatteryCapacity();
                        if (cap <= 0.0f) cap = 75.0f;
                        float maxNeededKWh = cap * (100.0f - c->getBatteryPercent()) / 100.0f;
                        if (maxNeededKWh < 0.0f) maxNeededKWh = 0.0f;
                        if (energy > maxNeededKWh) {
                            energy = maxNeededKWh;
                        }
                    }

                    float totalCost = st->calculateServiceCost(energy, price);

                    if (c && totalCost > c->getBalance()) {
                        totalCost = c->getBalance();
                        energy = totalCost / price;
                    }

                    if (c) {
                        float cap = c->getBatteryCapacity();
                        if (cap <= 0.0f) cap = 75.0f;
                        float addedPct = (energy / cap) * 100.0f;
                        c->setBatteryPercent(c->getBatteryPercent() + addedPct);
                        c->deductBalance(totalCost);
                    }
                    st->addMeterKWh(energy);

                    s.endSession(endT, energy, totalCost);
                    activeCustIndex.remove(customerId);
                    cachedTotalEnergy += energy;
                    float curSt = 0.0f;
                    stationKWhMap.get(s.getStationId(), curSt);
                    stationKWhMap.put(s.getStationId(), curSt + energy);

                    p->setStatus(AVAILABLE);
                    p->setCurrentSessionId("");

                    string invId = "INV_" + to_string(time(0));
                    invoices.push_back(Invoice(invId, s.getSessionId(), customerId, totalCost, endT));
                    cachedTotalRevenue += totalCost;
                    displayCacheDirty = true;
                    return true;
                }
            }
        }
    }
    return false;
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

    float cap = c->getBatteryCapacity();
    if (cap <= 0.0f) cap = 3.5f;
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
    sessions.push_back(ses);
    sessionIdIndex.put(sId, sessions.size() - 1);
    cachedTotalEnergy += energyAdded;
    float curSw = 0.0f;
    stationKWhMap.get(swapStationId, curSw);
    stationKWhMap.put(swapStationId, curSw + energyAdded);

    string invId = "INV_" + to_string(nowTs);
    invoices.push_back(Invoice(invId, sId, customerId, fee, nowTs));
    cachedTotalRevenue += fee;
    displayCacheDirty = true;

    outKWh = energyAdded;
    outCost = fee;
    outMsg = "Đổi pin xe máy điện thành công! Pin mới đã đạt 100% dung lượng.";
    return true;
}

float SessionManager::getTotalRevenue() const {
    return cachedTotalRevenue;
}

float SessionManager::getTotalEnergyConsumed() const {
    return cachedTotalEnergy;
}

float SessionManager::getStationTotalKWh(const string& stationId) const {
    float kwh = 0.0f;
    if (stationKWhMap.get(stationId, kwh)) {
        return kwh;
    }
    return 0.0f;
}

// =====================================================================
// CAI DAT LOP DATA MANAGER
// =====================================================================

void DataManager::loadAll(UserManager& um, StationManager& sm, SessionManager& sem) {
    Database::initialize();
    um.loadData();
    sm.loadData();
    sem.loadData();

    for (auto& st : sm.getStations()) {
        // Giu gia tri dong ho dien da luu trong SQL Server; chi tang len neu lich su phien lon hon
        float recorded = sem.getStationTotalKWh(st.getStationId());
        if (recorded > st.getTotalKWh()) st.setTotalKWh(recorded);
    }
    for (auto& sw : sm.getSwapStations()) {
        float recorded = sem.getStationTotalKWh(sw.getStationId());
        if (recorded > sw.getTotalKWh()) sw.setTotalKWh(recorded);
    }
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
