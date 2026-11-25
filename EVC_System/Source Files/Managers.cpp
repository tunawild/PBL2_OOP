#include "Managers.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <ctime>
#include <iomanip>
#include <direct.h>

using namespace std;

// =====================================================================
// HELPER: TACH CHUOI CHUAN XAC TRA VE MYVECTOR<STRING>
// =====================================================================

MyVector<string> split(const string& s, char delimiter) {
    MyVector<string> tokens;
    size_t start = 0;
    size_t end = s.find(delimiter);
    while (end != string::npos) {
        tokens.push_back(s.substr(start, end - start));
        start = end + 1;
        end = s.find(delimiter, start);
    }
    tokens.push_back(s.substr(start));
    return tokens;
}

static void ensureDataDir() {
    _mkdir("Data");
}

/**
 * @brief Dinh dang so thuc thanh chuoi voi so chu so thap phan co dinh.
 * Dung ostringstream rieng nen KHONG phu thuoc trang thai (fixed/setprecision) cua ofstream
 * => tranh loi xuat so dang mu khoa hoc (8e+01, 2e+01) khi ghi CSV.
 */
static string formatDouble(double v, int prec) {
    ostringstream oss;
    oss << fixed << setprecision(prec) << v;
    return oss.str();
}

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

    // --- Doc tep admins.csv ---
    ifstream fa("Data/admins.csv");
    if (fa.is_open()) {
        string line;
        getline(fa, line);
        while (getline(fa, line)) {
            if (line.empty()) continue;
            MyVector<string> t = split(line, '|');
            if (t.size() >= 3) {
                // Bo qua dong trung ID hoac trung username (tranh lap tai khoan admin)
                addAdmin(Admin(t[0], t[1], t[2]));
            }
        }
        fa.close();
    }

    // --- Doc tep customers.csv ---
    // Cau truc CSDL: id|username|password|name|phone|licensePlate|carModel|batteryCapacity|balance|batteryPercent|vehicleType
    ifstream fc("Data/customers.csv");
    if (fc.is_open()) {
        string line;
        getline(fc, line);
        while (getline(fc, line)) {
            if (line.empty()) continue;
            MyVector<string> t = split(line, '|');
            if (t.size() >= 9) {
                float cap = stof(t[7]);
                float bal = stof(t[8]);
                float batPct = 30.0f;
                if (t.size() >= 10 && !t[9].empty()) {
                    try { batPct = stof(t[9]); } catch (...) { batPct = 30.0f; }
                }
                VehicleType vType = (cap <= 12.0f) ? VEHICLE_MOTORBIKE : VEHICLE_CAR;
                if (t.size() >= 11 && !t[10].empty()) {
                    try { vType = (stoi(t[10]) == 1) ? VEHICLE_MOTORBIKE : VEHICLE_CAR; } catch (...) {}
                }
                customers.push_back(Customer(
                    t[0], t[1], t[2], t[3], t[4],
                    t[5], t[6], cap, bal, batPct, vType
                ));
                customerIdIndex.put(t[0], customers.size() - 1);
                customerUserIndex.put(t[1], customers.size() - 1);
            }
        }
        fc.close();
    }
}

void UserManager::saveData() {
    ensureDataDir();

    ofstream fa("Data/admins.csv");
    fa << "id|username|password\n";
    for (auto& a : admins) {
        fa << a.getId() << "|"
           << a.getUsername() << "|"
           << a.getPassword() << "\n";
    }
    fa.close();

    ofstream fc("Data/customers.csv");
    fc << "id|username|password|name|phone|licensePlate|carModel|batteryCapacity|balance|batteryPercent|vehicleType\n";
    for (auto& c : customers) {
        fc << c.getId()               << "|"
           << c.getUsername()         << "|"
           << c.getPassword()         << "|"
           << c.getName()             << "|"
           << c.getPhone()            << "|"
           << c.getLicensePlate()     << "|"
           << c.getCarModel()         << "|"
           << formatDouble(c.getBatteryCapacity(), 1) << "|"
           << formatDouble(c.getBalance(), 0)         << "|"
           << formatDouble(c.getBatteryPercent(), 1)  << "|"
           << (int)c.getVehicleType() << "\n";
    }
    fc.close();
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

    // --- 1. Doc tep stations.csv ---
    ifstream fs("Data/stations.csv");
    if (fs.is_open()) {
        string line;
        getline(fs, line);
        while (getline(fs, line)) {
            if (line.empty()) continue;
            MyVector<string> t = split(line, '|');
            if (t.size() >= 3) {
                float meterKWh = 0.0f;
                if (t.size() >= 4 && !t[3].empty()) {
                    try { meterKWh = stof(t[3]); } catch (...) { meterKWh = 0.0f; }
                }
                stations.push_back(ChargingStation(t[0], t[1], t[2], meterKWh));
                stationIdIndex.put(t[0], stations.size() - 1);
            }
        }
        fs.close();
    }

    // --- 2. Doc tep ports.csv ---
    ifstream fp("Data/ports.csv");
    if (fp.is_open()) {
        string line;
        getline(fp, line);
        while (getline(fp, line)) {
            if (line.empty()) continue;
            MyVector<string> t = split(line, '|');
            if (t.size() >= 6) {
                ChargingStation* st = getStationById(t[0]);
                if (st) {
                    string sessId = (t.size() >= 7) ? t[6] : "";
                    st->addPort(ChargingPort(
                        t[1],
                        (PortType)stoi(t[2]),
                        stof(t[3]),
                        stof(t[5]),
                        (PortStatus)stoi(t[4]),
                        sessId
                    ));
                }
            }
        }
        fp.close();
    }

    // --- 3. Doc tep swap_stations.csv ---
    ifstream fsw("Data/swap_stations.csv");
    if (fsw.is_open()) {
        string line;
        getline(fsw, line);
        while (getline(fsw, line)) {
            if (line.empty()) continue;
            MyVector<string> t = split(line, '|');
            if (t.size() >= 6) {
                float totalKWh = 0.0f;
                if (t.size() >= 7 && !t[6].empty()) {
                    try { totalKWh = stof(t[6]); } catch (...) { totalKWh = 0.0f; }
                }
                swapStations.push_back(SwapStation(
                    t[0], t[1], t[2],
                    stoi(t[3]), stoi(t[4]), stof(t[5]), totalKWh
                ));
                swapIdIndex.put(t[0], swapStations.size() - 1);
            }
        }
        fsw.close();
    } else {
        swapStations.push_back(SwapStation("SW01", "Tủ Đổi Pin Bách Khoa", "54 Nguyễn Lương Bằng, Đà Nẵng", 12, 9, 25000.0f, 0.0f));
        swapStations.push_back(SwapStation("SW02", "Tủ Đổi Pin Cầu Rồng", "Đường 2 Tháng 9, Hải Châu, Đà Nẵng", 10, 7, 25000.0f, 0.0f));
        rebuildSwapIndex();
        saveData();
    }
}

void StationManager::saveData() {
    ensureDataDir();

    ofstream fs("Data/stations.csv");
    // Ghi du 4 cot (bo sung totalKWh cua dong ho dien), dong bo voi loadData()
    fs << "stationId|name|address|totalKWh\n";
    for (auto& st : stations) {
        fs << st.getStationId() << "|"
           << st.getName()      << "|"
           << st.getAddress()   << "|"
           << formatDouble(st.getTotalKWh(), 2) << "\n";
    }
    fs.close();

    ofstream fp("Data/ports.csv");
    fp << "stationId|portId|type|powerKW|status|pricePerKWh|currentSessionId\n";
    for (auto& st : stations) {
        for (auto& p : st.getPorts()) {
            fp << st.getStationId()          << "|"
               << p.getPortId()              << "|"
               << (int)p.getType()           << "|"
               << formatDouble(p.getPowerKW(), 1)     << "|"
               << (int)p.getStatus()         << "|"
               << formatDouble(p.getPricePerKWh(), 0) << "|"
               << p.getCurrentSessionId()    << "\n";
        }
    }
    fp.close();

    ofstream fsw("Data/swap_stations.csv");
    fsw << "stationId|name|address|totalSlots|availableBatteries|swapFee|totalKWh\n";
    for (auto& sw : swapStations) {
        fsw << sw.getStationId()          << "|"
            << sw.getName()               << "|"
            << sw.getAddress()            << "|"
            << sw.getTotalSlots()         << "|"
            << sw.getAvailableBatteries() << "|"
            << formatDouble(sw.getSwapFee(), 0)  << "|"
            << formatDouble(sw.getTotalKWh(), 2) << "\n";
    }
    fsw.close();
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

    ifstream fs("Data/sessions.csv");
    if (fs.is_open()) {
        string line;
        getline(fs, line);
        while (getline(fs, line)) {
            if (line.empty()) continue;
            MyVector<string> t = split(line, '|');
            if (t.size() >= 9) {
                ChargingSession ses(t[0], t[1], t[2], t[3], stoll(t[4]));
                ses.setEndTime(stoll(t[5]));
                ses.setEnergyKWh(stof(t[6]));
                ses.setCost(stof(t[7]));
                ses.setIsActive(stoi(t[8]) != 0);
                sessions.push_back(ses);
            }
        }
        fs.close();
    }
    rebuildSessionIndex();

    ifstream fi("Data/invoices.csv");
    if (fi.is_open()) {
        string line;
        getline(fi, line);
        while (getline(fi, line)) {
            if (line.empty()) continue;
            MyVector<string> t = split(line, '|');
            if (t.size() >= 5) {
                float amt = stof(t[3]);
                invoices.push_back(Invoice(t[0], t[1], t[2], amt, stoll(t[4])));
                cachedTotalRevenue += amt;
            }
        }
        fi.close();
    }
    // Khoi phuc thu tu chuan theo thoi gian lap bang MergeSort O(n log n) on dinh
    invoices.sort([](const Invoice& a, const Invoice& b) {
        return a.getDate() < b.getDate();
    });
}

void SessionManager::saveData() {
    ensureDataDir();

    ofstream fs("Data/sessions.csv");
    fs << "sessionId|customerId|stationId|portId|startTime|endTime|energyKWh|cost|isActive\n";
    for (auto& s : sessions) {
        fs << s.getSessionId()          << "|"
           << s.getCustomerId()         << "|"
           << s.getStationId()          << "|"
           << s.getPortId()             << "|"
           << s.getStartTime()          << "|"
           << s.getEndTime()            << "|"
           << formatDouble(s.getEnergyKWh(), 2) << "|"
           << formatDouble(s.getCost(), 0)      << "|"
           << (s.getIsActive() ? 1 : 0) << "\n";
    }
    fs.close();

    ofstream fi("Data/invoices.csv");
    fi << "invoiceId|sessionId|customerId|totalAmount|date\n";
    for (auto& i : invoices) {
        fi << i.getInvoiceId()          << "|"
           << i.getSessionId()          << "|"
           << i.getCustomerId()         << "|"
           << formatDouble(i.getTotalAmount(), 0) << "|"
           << i.getDate()               << "\n";
    }
    fi.close();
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
    um.loadData();
    sm.loadData();
    sem.loadData();

    for (auto& st : sm.getStations()) {
        // Giu gia tri dong ho dien da luu trong stations.csv; chi tang len neu lich su phien lon hon
        float recorded = sem.getStationTotalKWh(st.getStationId());
        if (recorded > st.getTotalKWh()) st.setTotalKWh(recorded);
    }
    for (auto& sw : sm.getSwapStations()) {
        float recorded = sem.getStationTotalKWh(sw.getStationId());
        if (recorded > sw.getTotalKWh()) sw.setTotalKWh(recorded);
    }
}

void DataManager::saveAll(UserManager& um, StationManager& sm, SessionManager& sem) {
    um.saveData();
    sm.saveData();
    sem.saveData();
}
