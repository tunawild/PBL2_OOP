#include "Models.h"

// =====================================================================
// CAI DAT LOP ELECTRIC METER (DONG HO DIEN)
// =====================================================================

ElectricMeter::ElectricMeter(float initialKWh)
    : totalKWh(initialKWh >= 0.0f ? initialKWh : 0.0f) {}

float ElectricMeter::getTotalKWh() const { return totalKWh; }

void ElectricMeter::setTotalKWh(float kwh) {
    if (kwh >= 0.0f) totalKWh = kwh;
}

void ElectricMeter::addKWh(float kwh) {
    if (kwh > 0.0f) totalKWh += kwh;
}

// =====================================================================
// CAI DAT CAY KE THUA DA HINH VEHICLE -> ELECTRIC CAR / MOTORBIKE
// =====================================================================

Vehicle::Vehicle(const string& plate, const string& mdl, float cap, float pct, VehicleType t)
    : licensePlate(plate), model(mdl),
      batteryCapacity(cap > 0.0f ? cap : 75.0f),
      batteryPercent(pct), type(t)
{
    if (batteryPercent < 0.0f) batteryPercent = 0.0f;
    if (batteryPercent > 100.0f) batteryPercent = 100.0f;
}

string Vehicle::getLicensePlate() const { return licensePlate; }
string Vehicle::getModel() const { return model; }
float Vehicle::getBatteryCapacity() const { return batteryCapacity; }
float Vehicle::getBatteryPercent() const { return batteryPercent; }
VehicleType Vehicle::getType() const { return type; }

void Vehicle::setLicensePlate(const string& plate) { licensePlate = plate; }
void Vehicle::setModel(const string& mdl) { model = mdl; }
void Vehicle::setBatteryCapacity(float cap) {
    if (cap > 0.0f) batteryCapacity = cap;
}
void Vehicle::setBatteryPercent(float pct) {
    if (pct < 0.0f) pct = 0.0f;
    if (pct > 100.0f) pct = 100.0f;
    batteryPercent = pct;
}

// --- ElectricCar ---
ElectricCar::ElectricCar(const string& plate, const string& mdl, float cap, float pct)
    : Vehicle(plate, mdl, cap > 0.0f ? cap : 75.0f, pct, VEHICLE_CAR) {}

string ElectricCar::getVehicleTypeName() const {
    return "Ô tô điện";
}

bool ElectricCar::canSwapBattery() const {
    return false;
}

bool ElectricCar::canChargeAtStation() const {
    return true;
}

Vehicle* ElectricCar::clone() const {
    return new ElectricCar(*this);
}

// --- ElectricMotorbike ---
ElectricMotorbike::ElectricMotorbike(const string& plate, const string& mdl, float cap, float pct)
    : Vehicle(plate, mdl, cap > 0.0f ? cap : 3.5f, pct, VEHICLE_MOTORBIKE) {}

string ElectricMotorbike::getVehicleTypeName() const {
    return "Xe máy điện";
}

bool ElectricMotorbike::canSwapBattery() const {
    return true;
}

bool ElectricMotorbike::canChargeAtStation() const {
    return true;
}

Vehicle* ElectricMotorbike::clone() const {
    return new ElectricMotorbike(*this);
}

// =====================================================================
// CAI DAT LOP USER & ADMIN
// =====================================================================

User::User() : id(""), username(""), password(""), role(ROLE_CUSTOMER) {}

User::User(const string& id, const string& user, const string& pass, UserRole r)
    : id(id), username(user), password(pass), role(r) {}

string User::getId() const { return id; }
string User::getUsername() const { return username; }
string User::getPassword() const { return password; }
UserRole User::getRole() const { return role; }

bool User::checkPassword(const string& pass) const {
    return password == pass;
}

void User::setPassword(const string& newPass) {
    if (!newPass.empty()) {
        password = newPass;
    }
}

bool User::operator==(const User& other) const {
    return id == other.id;
}

Admin::Admin() : User("", "", "", ROLE_ADMIN) {}

Admin::Admin(const string& id, const string& user, const string& pass)
    : User(id, user, pass, ROLE_ADMIN) {}

string Admin::getRoleName() const {
    return "Admin";
}

// =====================================================================
// CAI DAT LOP CUSTOMER & NAP CHONG TOAN TU
// =====================================================================

void Customer::createVehicle(const string& license, const string& model, float cap, float pct, VehicleType vType) {
    if (vehicle) {
        delete vehicle;
        vehicle = nullptr;
    }
    if (vType == VEHICLE_MOTORBIKE) {
        vehicle = new ElectricMotorbike(license, model, cap, pct);
    } else {
        vehicle = new ElectricCar(license, model, cap, pct);
    }
}

Customer::Customer()
    : User("", "", "", ROLE_CUSTOMER), name(""), phone(""), balance(0.0f), vehicle(nullptr)
{
    createVehicle("", "", 75.0f, 30.0f, VEHICLE_CAR);
}

Customer::Customer(const string& id, const string& user, const string& pass,
                   const string& n, const string& p, const string& lp,
                   const string& cm, float cap, float bal, float batPct, VehicleType vType)
    : User(id, user, pass, ROLE_CUSTOMER),
      name(n), phone(p), balance(bal), vehicle(nullptr)
{
    createVehicle(lp, cm, cap, batPct, vType);
}

Customer::Customer(const Customer& other)
    : User(other.id, other.username, other.password, other.role),
      name(other.name), phone(other.phone), balance(other.balance),
      vehicle(other.vehicle ? other.vehicle->clone() : nullptr) {}

Customer& Customer::operator=(const Customer& other) {
    if (this != &other) {
        id = other.id;
        username = other.username;
        password = other.password;
        role = other.role;
        name = other.name;
        phone = other.phone;
        balance = other.balance;
        if (vehicle) delete vehicle;
        vehicle = other.vehicle ? other.vehicle->clone() : nullptr;
    }
    return *this;
}

Customer::~Customer() {
    if (vehicle) {
        delete vehicle;
        vehicle = nullptr;
    }
}

string Customer::getName() const { return name; }
string Customer::getPhone() const { return phone; }
string Customer::getLicensePlate() const { return vehicle ? vehicle->getLicensePlate() : ""; }
string Customer::getCarModel() const { return vehicle ? vehicle->getModel() : ""; }
float Customer::getBatteryCapacity() const { return vehicle ? vehicle->getBatteryCapacity() : 75.0f; }
float Customer::getBalance() const { return balance; }
float Customer::getBatteryPercent() const { return vehicle ? vehicle->getBatteryPercent() : 30.0f; }
VehicleType Customer::getVehicleType() const { return vehicle ? vehicle->getType() : VEHICLE_CAR; }
string Customer::getVehicleTypeName() const { return vehicle ? vehicle->getVehicleTypeName() : "Ô tô điện"; }
const Vehicle* Customer::getVehicle() const { return vehicle; }

void Customer::setName(const string& n) { name = n; }
void Customer::setPhone(const string& p) { phone = p; }
void Customer::setLicensePlate(const string& lp) { if (vehicle) vehicle->setLicensePlate(lp); }
void Customer::setCarModel(const string& cm) { if (vehicle) vehicle->setModel(cm); }
void Customer::setBatteryCapacity(float cap) { if (vehicle) vehicle->setBatteryCapacity(cap); }
void Customer::setBalance(float bal) { if (bal >= 0.0f) balance = bal; }
void Customer::setBatteryPercent(float pct) { if (vehicle) vehicle->setBatteryPercent(pct); }

void Customer::setVehicleType(VehicleType vType) {
    if (!vehicle) {
        createVehicle("", "", 75.0f, 30.0f, vType);
    } else if (vehicle->getType() != vType) {
        createVehicle(vehicle->getLicensePlate(), vehicle->getModel(),
                      vehicle->getBatteryCapacity(), vehicle->getBatteryPercent(), vType);
    }
}

void Customer::deductBalance(float amount) {
    if (balance >= amount) {
        balance -= amount;
    } else {
        balance = 0;
    }
}

void Customer::addBalance(float amount) {
    if (amount > 0) {
        balance += amount;
    }
}

string Customer::getRoleName() const {
    return "Customer";
}

bool Customer::operator==(const Customer& other) const {
    return id == other.id || (!getLicensePlate().empty() && getLicensePlate() == other.getLicensePlate());
}

bool Customer::operator==(const string& idOrPlate) const {
    return id == idOrPlate || getLicensePlate() == idOrPlate;
}

bool Customer::operator<(const Customer& other) const {
    if (balance != other.balance) return balance < other.balance;
    return id < other.id;
}

bool Customer::operator>(const Customer& other) const {
    if (balance != other.balance) return balance > other.balance;
    return id > other.id;
}

ostream& operator<<(ostream& os, const Customer& c) {
    os << "[" << c.id << "] " << c.name
       << " | Xe: " << c.getVehicleTypeName() << " " << c.getCarModel()
       << " (" << c.getLicensePlate() << ")"
       << " | Pin: " << c.getBatteryPercent() << "%/" << c.getBatteryCapacity() << "kWh"
       << " | Vi: " << c.balance << " VND";
    return os;
}

// =====================================================================
// CAI DAT LOP CHARGING PORT
// =====================================================================

ChargingPort::ChargingPort()
    : portId(""), type(AC_STANDARD), powerKW(22.0f), status(AVAILABLE), pricePerKWh(3500.0f), currentSessionId("") {}

ChargingPort::ChargingPort(const string& id, PortType t, float pwr, float price,
                           PortStatus st, const string& sessId)
    : portId(id), type(t), powerKW(pwr), status(st), pricePerKWh(price), currentSessionId(sessId) {}

string ChargingPort::getPortId() const { return portId; }
PortType ChargingPort::getType() const { return type; }
float ChargingPort::getPowerKW() const { return powerKW; }
PortStatus ChargingPort::getStatus() const { return status; }
float ChargingPort::getPricePerKWh() const { return pricePerKWh; }
string ChargingPort::getCurrentSessionId() const { return currentSessionId; }

void ChargingPort::setStatus(PortStatus newStatus) { status = newStatus; }
void ChargingPort::setPricePerKWh(float newPrice) { pricePerKWh = newPrice; }
void ChargingPort::setCurrentSessionId(const string& sessId) { currentSessionId = sessId; }

bool ChargingPort::operator==(const ChargingPort& other) const {
    return portId == other.portId;
}

bool ChargingPort::operator==(const string& pId) const {
    return portId == pId;
}

// =====================================================================
// CAI DAT LOP STATION BASE, CHARGING STATION & SWAP STATION
// =====================================================================

StationBase::StationBase() : stationId(""), name(""), address(""), meter(0.0f), latitude(0.0), longitude(0.0) {}

StationBase::StationBase(const string& id, const string& n, const string& addr, float totalKWh,
                         double lat, double lon)
    : stationId(id), name(n), address(addr), meter(totalKWh), latitude(lat), longitude(lon) {}

string StationBase::getStationId() const { return stationId; }
string StationBase::getName() const { return name; }
string StationBase::getAddress() const { return address; }
float StationBase::getTotalKWh() const { return meter.getTotalKWh(); }
double StationBase::getLatitude() const { return latitude; }
double StationBase::getLongitude() const { return longitude; }
bool StationBase::hasCoordinates() const { return (latitude != 0.0 || longitude != 0.0); }

void StationBase::setName(const string& n) { name = n; }
void StationBase::setAddress(const string& addr) { address = addr; }
void StationBase::setTotalKWh(float kwh) { meter.setTotalKWh(kwh); }
void StationBase::addMeterKWh(float kwh) { meter.addKWh(kwh); }
void StationBase::setCoordinates(double lat, double lon) { latitude = lat; longitude = lon; }

bool StationBase::operator==(const StationBase& other) const {
    return stationId == other.stationId;
}

bool StationBase::operator==(const string& stId) const {
    return stationId == stId;
}

// --- ChargingStation ---
ChargingStation::ChargingStation() : StationBase() {}

ChargingStation::ChargingStation(const string& id, const string& n, const string& addr, float totalKWh,
                                 double lat, double lon)
    : StationBase(id, n, addr, totalKWh, lat, lon) {}

const MyVector<ChargingPort>& ChargingStation::getPorts() const { return ports; }
MyVector<ChargingPort>& ChargingStation::getPorts() { return ports; }

void ChargingStation::addPort(const ChargingPort& port) {
    ports.push_back(port);
}

bool ChargingStation::removePort(const string& portId) {
    for (auto it = ports.begin(); it != ports.end(); ++it) {
        if (*it == portId) {
            ports.erase(it);
            return true;
        }
    }
    return false;
}

ChargingPort* ChargingStation::getPortById(const string& portId) {
    for (auto& p : ports) {
        if (p == portId) return &p;
    }
    return nullptr;
}

string ChargingStation::getStationCategory() const {
    return "Trạm Sạc Điện";
}

bool ChargingStation::isVehicleSupported(const Vehicle& v) const {
    return v.canChargeAtStation();
}

float ChargingStation::calculateServiceCost(float energyKWh, float unitPrice) const {
    return energyKWh * unitPrice;
}

int ChargingStation::getAvailableUnits() const {
    int avail = 0;
    for (size_t i = 0; i < ports.size(); ++i) {
        if (ports[i].getStatus() == AVAILABLE) avail++;
    }
    return avail;
}

int ChargingStation::getTotalUnits() const {
    return (int)ports.size();
}

int ChargingStation::getMapStatusCode() const {
    int avail = 0, occ = 0;
    for (size_t i = 0; i < ports.size(); ++i) {
        if (ports[i].getStatus() == AVAILABLE) avail++;
        else if (ports[i].getStatus() == OCCUPIED) occ++;
    }
    if (avail > 0) return 0; // Trong
    if (occ > 0) return 1;   // Ban
    return 2;                // Bao tri / chua co cong
}

string ChargingStation::getMapStatusSummary() const {
    return "[" + stationId + "] " + to_string(getAvailableUnits()) + "/" + to_string(getTotalUnits()) + " cổng trống";
}

ostream& operator<<(ostream& os, const ChargingStation& st) {
    os << "[" << st.stationId << "] " << st.name << " - " << st.address
       << " | So cong: " << st.ports.size()
       << " | Dong ho dien: " << st.getTotalKWh() << " kWh";
    return os;
}

// --- SwapStation (Tu doi pin xe may) ---
SwapStation::SwapStation()
    : StationBase(), totalSlots(10), availableBatteries(8), swapFee(25000.0f) {}

SwapStation::SwapStation(const string& id, const string& n, const string& addr,
                         int slots, int avail, float fee, float totalKWh,
                         double lat, double lon)
    : StationBase(id, n, addr, totalKWh, lat, lon),
      totalSlots(slots > 0 ? slots : 10),
      availableBatteries(avail >= 0 ? avail : 0),
      swapFee(fee > 0.0f ? fee : 25000.0f)
{
    if (availableBatteries > totalSlots) availableBatteries = totalSlots;
}

int SwapStation::getTotalSlots() const { return totalSlots; }
int SwapStation::getAvailableBatteries() const { return availableBatteries; }
float SwapStation::getSwapFee() const { return swapFee; }

void SwapStation::setTotalSlots(int slots) {
    if (slots > 0) {
        totalSlots = slots;
        if (availableBatteries > totalSlots) availableBatteries = totalSlots;
    }
}

void SwapStation::setAvailableBatteries(int avail) {
    if (avail < 0) avail = 0;
    if (avail > totalSlots) avail = totalSlots;
    availableBatteries = avail;
}

void SwapStation::setSwapFee(float fee) {
    if (fee > 0.0f) swapFee = fee;
}

bool SwapStation::consumeOneBattery() {
    if (availableBatteries > 0) {
        availableBatteries--;
        return true;
    }
    return false;
}

void SwapStation::restockAllBatteries() {
    availableBatteries = totalSlots;
}

string SwapStation::getStationCategory() const {
    return "Tủ Đổi Pin Xe Máy";
}

bool SwapStation::isVehicleSupported(const Vehicle& v) const {
    return v.canSwapBattery();
}

float SwapStation::calculateServiceCost(float energyKWh, float unitPrice) const {
    (void)energyKWh;
    return (unitPrice > 0.0f) ? unitPrice : swapFee;
}

bool SwapStation::isSwapStation() const {
    return true;
}

int SwapStation::getAvailableUnits() const {
    return availableBatteries;
}

int SwapStation::getTotalUnits() const {
    return totalSlots;
}

int SwapStation::getMapStatusCode() const {
    return 3; // Tu doi pin
}

string SwapStation::getMapStatusSummary() const {
    return "Tủ đổi pin • " + to_string(availableBatteries) + "/" + to_string(totalSlots) + " pin đầy";
}

ostream& operator<<(ostream& os, const SwapStation& sw) {
    os << "[" << sw.stationId << "] " << sw.name << " - " << sw.address
       << " | Pin day: " << sw.availableBatteries << "/" << sw.totalSlots
       << " | Phi doi: " << sw.swapFee << " VND";
    return os;
}

// =====================================================================
// CAI DAT LOP CHARGING SESSION & INVOICE (OPERATOR OVERLOADING)
// =====================================================================

ChargingSession::ChargingSession()
    : sessionId(""), customerId(""), stationId(""), portId(""),
      startTime(0), endTime(0), energyKWh(0.0f), cost(0.0f), isActive(false) {}

ChargingSession::ChargingSession(const string& sId, const string& cId, const string& stId,
                                 const string& pId, long long start)
    : sessionId(sId), customerId(cId), stationId(stId), portId(pId),
      startTime(start), endTime(0), energyKWh(0.0f), cost(0.0f), isActive(true) {}

string ChargingSession::getSessionId() const { return sessionId; }
string ChargingSession::getCustomerId() const { return customerId; }
string ChargingSession::getStationId() const { return stationId; }
string ChargingSession::getPortId() const { return portId; }
long long ChargingSession::getStartTime() const { return startTime; }
long long ChargingSession::getEndTime() const { return endTime; }
float ChargingSession::getEnergyKWh() const { return energyKWh; }
float ChargingSession::getCost() const { return cost; }
bool ChargingSession::getIsActive() const { return isActive; }

void ChargingSession::setEndTime(long long endT) { endTime = endT; }
void ChargingSession::setEnergyKWh(float energy) { energyKWh = energy; }
void ChargingSession::setCost(float c) { cost = c; }
void ChargingSession::setIsActive(bool active) { isActive = active; }

void ChargingSession::endSession(long long endT, float energy, float totalCost) {
    endTime = endT;
    energyKWh = energy;
    cost = totalCost;
    isActive = false;
}

bool ChargingSession::operator==(const ChargingSession& other) const {
    return sessionId == other.sessionId;
}

Invoice::Invoice() : invoiceId(""), sessionId(""), customerId(""), totalAmount(0.0f), date(0) {}

Invoice::Invoice(const string& id, const string& sId, const string& cId, float amount, long long d)
    : invoiceId(id), sessionId(sId), customerId(cId), totalAmount(amount), date(d) {}

string Invoice::getInvoiceId() const { return invoiceId; }
string Invoice::getSessionId() const { return sessionId; }
string Invoice::getCustomerId() const { return customerId; }
float Invoice::getTotalAmount() const { return totalAmount; }
long long Invoice::getDate() const { return date; }

bool Invoice::operator==(const Invoice& other) const {
    return invoiceId == other.invoiceId;
}

bool Invoice::operator==(const string& invId) const {
    return invoiceId == invId;
}

bool Invoice::operator<(const Invoice& other) const {
    if (totalAmount != other.totalAmount) return totalAmount < other.totalAmount;
    return date < other.date;
}

bool Invoice::operator>(const Invoice& other) const {
    if (totalAmount != other.totalAmount) return totalAmount > other.totalAmount;
    return date > other.date;
}

ostream& operator<<(ostream& os, const Invoice& inv) {
    os << "[" << inv.invoiceId << "] Phien: " << inv.sessionId
       << " | KH: " << inv.customerId
       << " | Tong tien: " << inv.totalAmount << " VND"
       << " | Thoi gian: " << inv.date;
    return os;
}
