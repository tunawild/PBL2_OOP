#include "Models.h"

// =====================================================================
// CÀI ĐẶT LỚP ELECTRIC METER (ĐỒNG HỒ ĐIỆN)
// =====================================================================

/**
 * @brief Chức năng: Khởi tạo đồng hồ điện với giá trị kWh ban đầu.
 *        Nhiệm vụ: Đảm bảo chỉ số totalKWh không âm ngay từ khi tạo đối tượng.
 */
ElectricMeter::ElectricMeter(float initialKWh)
    : totalKWh(initialKWh >= 0.0f ? initialKWh : 0.0f) {}

/**
 * @brief Chức năng: Đọc tổng điện năng đã tiêu thụ trên đồng hồ.
 *        Nhiệm vụ: Trả về giá trị totalKWh hiện tại.
 */
float ElectricMeter::getTotalKWh() const { return totalKWh; }

/**
 * @brief Chức năng: Gán lại chỉ số đồng hồ điện.
 *        Nhiệm vụ: Chỉ cập nhật khi giá trị truyền vào không âm.
 */
void ElectricMeter::setTotalKWh(float kwh) {
    if (kwh >= 0.0f) totalKWh = kwh;
}

/**
 * @brief Chức năng: Cộng dồn sản lượng điện mới tiêu thụ.
 *        Nhiệm vụ: Tăng totalKWh thêm lượng kwh dương.
 */
void ElectricMeter::addKWh(float kwh) {
    if (kwh > 0.0f) totalKWh += kwh;
}

// =====================================================================
// CÀI ĐẶT CÂY KẾ THỪA ĐA HÌNH VEHICLE -> ELECTRIC CAR / MOTORBIKE
// =====================================================================

/**
 * @brief Chức năng: Khởi tạo thông số chung của phương tiện điện.
 *        Nhiệm vụ: Chuẩn hóa dung lượng pin > 0 và kẹp phần trăm pin vào đoạn [0, 100].
 */
Vehicle::Vehicle(const string& plate, const string& mdl, float cap, float pct, VehicleType t)
    : licensePlate(plate), model(mdl),
      batteryCapacity(cap > 0.0f ? cap : 75.0f),
      batteryPercent(pct), type(t)
{
    if (batteryPercent < 0.0f) batteryPercent = 0.0f;
    if (batteryPercent > 100.0f) batteryPercent = 100.0f;
}

/**
 * @brief Chức năng: Lấy biển số xe.
 *        Nhiệm vụ: Trả về chuỗi licensePlate.
 */
string Vehicle::getLicensePlate() const { return licensePlate; }

/**
 * @brief Chức năng: Lấy tên dòng xe.
 *        Nhiệm vụ: Trả về chuỗi model.
 */
string Vehicle::getModel() const { return model; }

/**
 * @brief Chức năng: Lấy dung lượng pin tối đa (kWh).
 *        Nhiệm vụ: Trả về thuộc tính batteryCapacity.
 */
float Vehicle::getBatteryCapacity() const { return batteryCapacity; }

/**
 * @brief Chức năng: Lấy phần trăm pin hiện tại (%).
 *        Nhiệm vụ: Trả về thuộc tính batteryPercent.
 */
float Vehicle::getBatteryPercent() const { return batteryPercent; }

/**
 * @brief Chức năng: Lấy loại phương tiện.
 *        Nhiệm vụ: Trả về thuộc tính type.
 */
VehicleType Vehicle::getType() const { return type; }

/**
 * @brief Chức năng: Cập nhật biển số xe.
 *        Nhiệm vụ: Gán chuỗi plate mới.
 */
void Vehicle::setLicensePlate(const string& plate) { licensePlate = plate; }

/**
 * @brief Chức năng: Cập nhật dòng xe.
 *        Nhiệm vụ: Gán chuỗi mdl mới.
 */
void Vehicle::setModel(const string& mdl) { model = mdl; }

/**
 * @brief Chức năng: Cập nhật dung lượng pin tối đa.
 *        Nhiệm vụ: Ghi nhận cap mới nếu dương.
 */
void Vehicle::setBatteryCapacity(float cap) {
    if (cap > 0.0f) batteryCapacity = cap;
}

/**
 * @brief Chức năng: Cập nhật mức phần trăm pin hiện tại.
 *        Nhiệm vụ: Kẹp giá trị pct vào [0, 100] trước khi lưu.
 */
void Vehicle::setBatteryPercent(float pct) {
    if (pct < 0.0f) pct = 0.0f;
    if (pct > 100.0f) pct = 100.0f;
    batteryPercent = pct;
}

// --- ElectricCar ---

/**
 * @brief Chức năng: Khởi tạo đối tượng Ô tô điện.
 *        Nhiệm vụ: Gọi hàm dựng Vehicle với dung lượng mặc định 75 kWh và loại VEHICLE_CAR.
 */
ElectricCar::ElectricCar(const string& plate, const string& mdl, float cap, float pct)
    : Vehicle(plate, mdl, cap > 0.0f ? cap : 75.0f, pct, VEHICLE_CAR) {}

/**
 * @brief Chức năng: Trả về tên hiển thị của Ô tô điện.
 *        Nhiệm vụ: Cung cấp nhãn tiếng Việt "Ô tô điện".
 */
string ElectricCar::getVehicleTypeName() const {
    return "Ô tô điện";
}

/**
 * @brief Chức năng: Xác định khả năng đổi pin của Ô tô điện.
 *        Nhiệm vụ: Trả về false (không hỗ trợ tủ đổi pin xe máy).
 */
bool ElectricCar::canSwapBattery() const {
    return false;
}

/**
 * @brief Chức năng: Xác định khả năng sạc điện của Ô tô điện.
 *        Nhiệm vụ: Trả về true (hỗ trợ sạc tại trạm sạc).
 */
bool ElectricCar::canChargeAtStation() const {
    return true;
}

/**
 * @brief Chức năng: Nhân bản đối tượng ElectricCar.
 *        Nhiệm vụ: Cấp phát bản sao động phục vụ sao chép sâu trong Customer.
 */
Vehicle* ElectricCar::clone() const {
    return new ElectricCar(*this);
}

// --- ElectricMotorbike ---

/**
 * @brief Chức năng: Khởi tạo đối tượng Xe máy điện.
 *        Nhiệm vụ: Gọi hàm dựng Vehicle với dung lượng mặc định 3.5 kWh và loại VEHICLE_MOTORBIKE.
 */
ElectricMotorbike::ElectricMotorbike(const string& plate, const string& mdl, float cap, float pct)
    : Vehicle(plate, mdl, cap > 0.0f ? cap : 3.5f, pct, VEHICLE_MOTORBIKE) {}

/**
 * @brief Chức năng: Trả về tên hiển thị của Xe máy điện.
 *        Nhiệm vụ: Cung cấp nhãn tiếng Việt "Xe máy điện".
 */
string ElectricMotorbike::getVehicleTypeName() const {
    return "Xe máy điện";
}

/**
 * @brief Chức năng: Xác định khả năng đổi pin của Xe máy điện.
 *        Nhiệm vụ: Trả về true (cho phép đổi pin nhanh tại SwapStation).
 */
bool ElectricMotorbike::canSwapBattery() const {
    return true;
}

/**
 * @brief Chức năng: Xác định khả năng sạc điện của Xe máy điện.
 *        Nhiệm vụ: Trả về true (cho phép sạc tại ChargingStation).
 */
bool ElectricMotorbike::canChargeAtStation() const {
    return true;
}

/**
 * @brief Chức năng: Nhân bản đối tượng ElectricMotorbike.
 *        Nhiệm vụ: Cấp phát bản sao động phục vụ sao chép sâu trong Customer.
 */
Vehicle* ElectricMotorbike::clone() const {
    return new ElectricMotorbike(*this);
}

// =====================================================================
// CÀI ĐẶT LỚP USER & ADMIN
// =====================================================================

/**
 * @brief Chức năng: Khởi tạo tài khoản người dùng mặc định.
 *        Nhiệm vụ: Đặt các trường chuỗi rỗng và vai trò mặc định ROLE_CUSTOMER.
 */
User::User() : id(""), username(""), password(""), role(ROLE_CUSTOMER) {}

/**
 * @brief Chức năng: Khởi tạo tài khoản người dùng có tham số.
 *        Nhiệm vụ: Gán id, username, password và vai trò r.
 */
User::User(const string& id, const string& user, const string& pass, UserRole r)
    : id(id), username(user), password(pass), role(r) {}

/**
 * @brief Chức năng: Lấy mã người dùng.
 *        Nhiệm vụ: Trả về id.
 */
string User::getId() const { return id; }

/**
 * @brief Chức năng: Lấy tên đăng nhập.
 *        Nhiệm vụ: Trả về username.
 */
string User::getUsername() const { return username; }

/**
 * @brief Chức năng: Lấy mật khẩu tài khoản.
 *        Nhiệm vụ: Trả về password.
 */
string User::getPassword() const { return password; }

/**
 * @brief Chức năng: Lấy vai trò tài khoản.
 *        Nhiệm vụ: Trả về role.
 */
UserRole User::getRole() const { return role; }

/**
 * @brief Chức năng: Xác thực mật khẩu nhập vào.
 *        Nhiệm vụ: So sánh pass với mật khẩu lưu trong đối tượng.
 */
bool User::checkPassword(const string& pass) const {
    return password == pass;
}

/**
 * @brief Chức năng: Đổi mật khẩu tài khoản.
 *        Nhiệm vụ: Lưu mật khẩu mới nếu newPass không rỗng.
 */
void User::setPassword(const string& newPass) {
    if (!newPass.empty()) {
        password = newPass;
    }
}

/**
 * @brief Chức năng: So sánh bằng hai đối tượng User.
 *        Nhiệm vụ: Kiểm tra sự trùng khớp mã id.
 */
bool User::operator==(const User& other) const {
    return id == other.id;
}

/**
 * @brief Chức năng: Khởi tạo tài khoản Admin mặc định.
 *        Nhiệm vụ: Gọi User với vai trò ROLE_ADMIN.
 */
Admin::Admin() : User("", "", "", ROLE_ADMIN) {}

/**
 * @brief Chức năng: Khởi tạo tài khoản Admin có đủ thông tin đăng nhập.
 *        Nhiệm vụ: Gọi User với id, username, password và vai trò ROLE_ADMIN.
 */
Admin::Admin(const string& id, const string& user, const string& pass)
    : User(id, user, pass, ROLE_ADMIN) {}

/**
 * @brief Chức năng: Lấy tên vai trò của Quản trị viên.
 *        Nhiệm vụ: Trả về chuỗi "Admin".
 */
string Admin::getRoleName() const {
    return "Admin";
}

// =====================================================================
// CÀI ĐẶT LỚP CUSTOMER & NẠP CHỒNG TOÁN TỬ
// =====================================================================

/**
 * @brief Chức năng: Khởi tạo phương tiện đa hình thuộc sở hữu khách hàng.
 *        Nhiệm vụ: Xóa vehicle cũ nếu tồn tại và cấp phát ElectricCar hoặc ElectricMotorbike.
 */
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

/**
 * @brief Chức năng: Khởi tạo khách hàng mặc định.
 *        Nhiệm vụ: Khởi gán hồ sơ rỗng, số dư 0 và tạo phương tiện ElectricCar mặc định.
 */
Customer::Customer()
    : User("", "", "", ROLE_CUSTOMER), name(""), phone(""), balance(0.0f), vehicle(nullptr)
{
    createVehicle("", "", 75.0f, 30.0f, VEHICLE_CAR);
}

/**
 * @brief Chức năng: Khởi tạo khách hàng với đầy đủ dữ liệu hồ sơ và xe.
 *        Nhiệm vụ: Gán thông tin User, họ tên, SĐT, số dư và tạo đối tượng Vehicle tương ứng.
 */
Customer::Customer(const string& id, const string& user, const string& pass,
                   const string& n, const string& p, const string& lp,
                   const string& cm, float cap, float bal, float batPct, VehicleType vType)
    : User(id, user, pass, ROLE_CUSTOMER),
      name(n), phone(p), balance(bal), vehicle(nullptr)
{
    createVehicle(lp, cm, cap, batPct, vType);
}

/**
 * @brief Chức năng: Hàm dựng sao chép sâu cho đối tượng Customer.
 *        Nhiệm vụ: Sao chép toàn bộ thuộc tính và gọi vehicle->clone() để tránh chia sẻ con trỏ.
 */
Customer::Customer(const Customer& other)
    : User(other.id, other.username, other.password, other.role),
      name(other.name), phone(other.phone), balance(other.balance),
      vehicle(other.vehicle ? other.vehicle->clone() : nullptr) {}

/**
 * @brief Chức năng: Toán tử gán sao chép sâu cho đối tượng Customer.
 *        Nhiệm vụ: Giải phóng vehicle hiện tại, sao chép dữ liệu và nhân bản vehicle từ other.
 */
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

/**
 * @brief Chức năng: Hàm hủy giải phóng con trỏ phương tiện của Customer.
 *        Nhiệm vụ: Giải phóng vehicle nếu khác nullptr và đặt về nullptr.
 */
Customer::~Customer() {
    if (vehicle) {
        delete vehicle;
        vehicle = nullptr;
    }
}

/**
 * @brief Chức năng: Lấy họ tên khách hàng.
 *        Nhiệm vụ: Trả về name.
 */
string Customer::getName() const { return name; }

/**
 * @brief Chức năng: Lấy số điện thoại khách hàng.
 *        Nhiệm vụ: Trả về phone.
 */
string Customer::getPhone() const { return phone; }

/**
 * @brief Chức năng: Lấy biển số xe của khách hàng.
 *        Nhiệm vụ: Trả về biển số từ vehicle hoặc chuỗi rỗng nếu chưa có xe.
 */
string Customer::getLicensePlate() const { return vehicle ? vehicle->getLicensePlate() : ""; }

/**
 * @brief Chức năng: Lấy tên dòng xe của khách hàng.
 *        Nhiệm vụ: Trả về model từ vehicle hoặc chuỗi rỗng nếu chưa có xe.
 */
string Customer::getCarModel() const { return vehicle ? vehicle->getModel() : ""; }

/**
 * @brief Chức năng: Lấy dung lượng pin tối đa của xe.
 *        Nhiệm vụ: Trả về batteryCapacity từ vehicle (mặc định 75.0f).
 */
float Customer::getBatteryCapacity() const { return vehicle ? vehicle->getBatteryCapacity() : 75.0f; }

/**
 * @brief Chức năng: Lấy số dư ví điện tử của khách hàng.
 *        Nhiệm vụ: Trả về balance.
 */
float Customer::getBalance() const { return balance; }

/**
 * @brief Chức năng: Lấy phần trăm pin hiện tại của xe.
 *        Nhiệm vụ: Trả về batteryPercent từ vehicle (mặc định 30.0f).
 */
float Customer::getBatteryPercent() const { return vehicle ? vehicle->getBatteryPercent() : 30.0f; }

/**
 * @brief Chức năng: Lấy mã phân loại phương tiện của khách hàng.
 *        Nhiệm vụ: Trả về type từ vehicle (mặc định VEHICLE_CAR).
 */
VehicleType Customer::getVehicleType() const { return vehicle ? vehicle->getType() : VEHICLE_CAR; }

/**
 * @brief Chức năng: Lấy tên tiếng Việt của loại phương tiện.
 *        Nhiệm vụ: Gọi đa hình vehicle->getVehicleTypeName().
 */
string Customer::getVehicleTypeName() const { return vehicle ? vehicle->getVehicleTypeName() : "Ô tô điện"; }

/**
 * @brief Chức năng: Lấy con trỏ chỉ đọc tới đối tượng phương tiện.
 *        Nhiệm vụ: Trả về con trỏ const Vehicle* để kiểm tra tương thích tại trạm.
 */
const Vehicle* Customer::getVehicle() const { return vehicle; }

/**
 * @brief Chức năng: Cập nhật họ tên khách hàng.
 *        Nhiệm vụ: Gán chuỗi n vào name.
 */
void Customer::setName(const string& n) { name = n; }

/**
 * @brief Chức năng: Cập nhật số điện thoại.
 *        Nhiệm vụ: Gán chuỗi p vào phone.
 */
void Customer::setPhone(const string& p) { phone = p; }

/**
 * @brief Chức năng: Cập nhật biển số xe.
 *        Nhiệm vụ: Gọi setLicensePlate trên đối tượng vehicle.
 */
void Customer::setLicensePlate(const string& lp) { if (vehicle) vehicle->setLicensePlate(lp); }

/**
 * @brief Chức năng: Cập nhật dòng xe.
 *        Nhiệm vụ: Gọi setModel trên đối tượng vehicle.
 */
void Customer::setCarModel(const string& cm) { if (vehicle) vehicle->setModel(cm); }

/**
 * @brief Chức năng: Cập nhật dung lượng pin tối đa.
 *        Nhiệm vụ: Gọi setBatteryCapacity trên đối tượng vehicle.
 */
void Customer::setBatteryCapacity(float cap) { if (vehicle) vehicle->setBatteryCapacity(cap); }

/**
 * @brief Chức năng: Đặt lại số dư ví điện tử.
 *        Nhiệm vụ: Cập nhật balance nếu bal không âm.
 */
void Customer::setBalance(float bal) { if (bal >= 0.0f) balance = bal; }

/**
 * @brief Chức năng: Cập nhật phần trăm pin hiện tại của xe.
 *        Nhiệm vụ: Gọi setBatteryPercent trên đối tượng vehicle.
 */
void Customer::setBatteryPercent(float pct) { if (vehicle) vehicle->setBatteryPercent(pct); }

/**
 * @brief Chức năng: Thay đổi loại phương tiện của khách hàng.
 *        Nhiệm vụ: Tạo lại đúng lớp dẫn xuất ElectricCar/ElectricMotorbike khi loại xe thay đổi.
 */
void Customer::setVehicleType(VehicleType vType) {
    if (!vehicle) {
        createVehicle("", "", 75.0f, 30.0f, vType);
    } else if (vehicle->getType() != vType) {
        createVehicle(vehicle->getLicensePlate(), vehicle->getModel(),
                      vehicle->getBatteryCapacity(), vehicle->getBatteryPercent(), vType);
    }
}

/**
 * @brief Chức năng: Khấu trừ số dư ví sau thanh toán.
 *        Nhiệm vụ: Trừ amount khỏi balance và giới hạn tối thiểu là 0.
 */
void Customer::deductBalance(float amount) {
    if (balance >= amount) {
        balance -= amount;
    } else {
        balance = 0;
    }
}

/**
 * @brief Chức năng: Cộng thêm tiền vào ví khách hàng.
 *        Nhiệm vụ: Tăng balance thêm amount nếu amount > 0.
 */
void Customer::addBalance(float amount) {
    if (amount > 0) {
        balance += amount;
    }
}

/**
 * @brief Chức năng: Lấy tên vai trò của Khách hàng.
 *        Nhiệm vụ: Trả về chuỗi "Customer".
 */
string Customer::getRoleName() const {
    return "Customer";
}

/**
 * @brief Chức năng: So sánh bằng hai khách hàng.
 *        Nhiệm vụ: Khớp theo mã id hoặc trùng biển số xe không rỗng.
 */
bool Customer::operator==(const Customer& other) const {
    return id == other.id || (!getLicensePlate().empty() && getLicensePlate() == other.getLicensePlate());
}

/**
 * @brief Chức năng: So sánh khách hàng với mã ID hoặc biển số.
 *        Nhiệm vụ: Trả về true nếu id hoặc licensePlate bằng idOrPlate.
 */
bool Customer::operator==(const string& idOrPlate) const {
    return id == idOrPlate || getLicensePlate() == idOrPlate;
}

/**
 * @brief Chức năng: So sánh nhỏ hơn theo số dư ví.
 *        Nhiệm vụ: Ưu tiên so sánh balance, nếu bằng nhau so sánh theo id để đảm bảo thứ tự xác định.
 */
bool Customer::operator<(const Customer& other) const {
    if (balance != other.balance) return balance < other.balance;
    return id < other.id;
}

/**
 * @brief Chức năng: So sánh lớn hơn theo số dư ví.
 *        Nhiệm vụ: Ưu tiên so sánh balance, nếu bằng nhau so sánh theo id.
 */
bool Customer::operator>(const Customer& other) const {
    if (balance != other.balance) return balance > other.balance;
    return id > other.id;
}

/**
 * @brief Chức năng: Xuất thông tin tóm tắt khách hàng ra luồng ostream.
 *        Nhiệm vụ: In mã, tên, phương tiện, mức pin và số dư ví.
 */
ostream& operator<<(ostream& os, const Customer& c) {
    os << "[" << c.id << "] " << c.name
       << " | Xe: " << c.getVehicleTypeName() << " " << c.getCarModel()
       << " (" << c.getLicensePlate() << ")"
       << " | Pin: " << c.getBatteryPercent() << "%/" << c.getBatteryCapacity() << "kWh"
       << " | Vi: " << c.balance << " VND";
    return os;
}

// =====================================================================
// CÀI ĐẶT LỚP CHARGING PORT
// =====================================================================

/**
 * @brief Chức năng: Khởi tạo cổng sạc mặc định.
 *        Nhiệm vụ: Gán thông số chuẩn AC 22 kW, trạng thái trống và đơn giá 3.500 VND/kWh.
 */
ChargingPort::ChargingPort()
    : portId(""), type(AC_STANDARD), powerKW(22.0f), status(AVAILABLE), pricePerKWh(3500.0f), currentSessionId("") {}

/**
 * @brief Chức năng: Khởi tạo cổng sạc theo thông số cụ thể.
 *        Nhiệm vụ: Lưu toàn bộ thuộc tính cấu hình và trạng thái cổng sạc.
 */
ChargingPort::ChargingPort(const string& id, PortType t, float pwr, float price,
                           PortStatus st, const string& sessId)
    : portId(id), type(t), powerKW(pwr), status(st), pricePerKWh(price), currentSessionId(sessId) {}

/**
 * @brief Chức năng: Lấy mã cổng sạc.
 *        Nhiệm vụ: Trả về portId.
 */
string ChargingPort::getPortId() const { return portId; }

/**
 * @brief Chức năng: Lấy loại cổng sạc.
 *        Nhiệm vụ: Trả về type.
 */
PortType ChargingPort::getType() const { return type; }

/**
 * @brief Chức năng: Lấy công suất sạc (kW).
 *        Nhiệm vụ: Trả về powerKW.
 */
float ChargingPort::getPowerKW() const { return powerKW; }

/**
 * @brief Chức năng: Lấy trạng thái cổng sạc.
 *        Nhiệm vụ: Trả về status.
 */
PortStatus ChargingPort::getStatus() const { return status; }

/**
 * @brief Chức năng: Lấy đơn giá điện (VND/kWh).
 *        Nhiệm vụ: Trả về pricePerKWh.
 */
float ChargingPort::getPricePerKWh() const { return pricePerKWh; }

/**
 * @brief Chức năng: Lấy mã phiên sạc hiện tại của cổng.
 *        Nhiệm vụ: Trả về currentSessionId.
 */
string ChargingPort::getCurrentSessionId() const { return currentSessionId; }

/**
 * @brief Chức năng: Cập nhật trạng thái hoạt động của cổng.
 *        Nhiệm vụ: Gán newStatus cho thuộc tính status.
 */
void ChargingPort::setStatus(PortStatus newStatus) { status = newStatus; }

/**
 * @brief Chức năng: Cập nhật đơn giá điện của cổng.
 *        Nhiệm vụ: Gán newPrice cho thuộc tính pricePerKWh.
 */
void ChargingPort::setPricePerKWh(float newPrice) { pricePerKWh = newPrice; }

/**
 * @brief Chức năng: Gán mã phiên sạc hiện hành cho cổng.
 *        Nhiệm vụ: Cập nhật currentSessionId.
 */
void ChargingPort::setCurrentSessionId(const string& sessId) { currentSessionId = sessId; }

/**
 * @brief Chức năng: So sánh bằng hai cổng sạc theo portId.
 *        Nhiệm vụ: Trả về true nếu portId trùng nhau.
 */
bool ChargingPort::operator==(const ChargingPort& other) const {
    return portId == other.portId;
}

/**
 * @brief Chức năng: So sánh cổng sạc với chuỗi mã cổng.
 *        Nhiệm vụ: Trả về true nếu portId == pId.
 */
bool ChargingPort::operator==(const string& pId) const {
    return portId == pId;
}

// =====================================================================
// CÀI ĐẶT LỚP STATION BASE, CHARGING STATION & SWAP STATION
// =====================================================================

/**
 * @brief Chức năng: Khởi tạo trạm dịch vụ cơ sở mặc định.
 *        Nhiệm vụ: Đặt toàn bộ trường văn bản rỗng, đồng hồ 0 kWh và tọa độ (0, 0).
 */
StationBase::StationBase() : stationId(""), name(""), address(""), meter(0.0f), latitude(0.0), longitude(0.0) {}

/**
 * @brief Chức năng: Khởi tạo trạm dịch vụ cơ sở với dữ liệu đầy đủ.
 *        Nhiệm vụ: Gán mã, tên, địa chỉ, sản lượng đồng hồ điện và tọa độ GPS.
 */
StationBase::StationBase(const string& id, const string& n, const string& addr, float totalKWh,
                         double lat, double lon)
    : stationId(id), name(n), address(addr), meter(totalKWh), latitude(lat), longitude(lon) {}

/**
 * @brief Chức năng: Lấy mã trạm.
 *        Nhiệm vụ: Trả về stationId.
 */
string StationBase::getStationId() const { return stationId; }

/**
 * @brief Chức năng: Lấy tên trạm.
 *        Nhiệm vụ: Trả về name.
 */
string StationBase::getName() const { return name; }

/**
 * @brief Chức năng: Lấy địa chỉ trạm.
 *        Nhiệm vụ: Trả về address.
 */
string StationBase::getAddress() const { return address; }

/**
 * @brief Chức năng: Lấy tổng sản lượng kWh của trạm.
 *        Nhiệm vụ: Gọi meter.getTotalKWh().
 */
float StationBase::getTotalKWh() const { return meter.getTotalKWh(); }

/**
 * @brief Chức năng: Lấy vĩ độ GPS của trạm.
 *        Nhiệm vụ: Trả về latitude.
 */
double StationBase::getLatitude() const { return latitude; }

/**
 * @brief Chức năng: Lấy kinh độ GPS của trạm.
 *        Nhiệm vụ: Trả về longitude.
 */
double StationBase::getLongitude() const { return longitude; }

/**
 * @brief Chức năng: Kiểm tra trạm đã có tọa độ GPS hợp lệ hay chưa.
 *        Nhiệm vụ: Trả về true nếu latitude hoặc longitude khác 0.
 */
bool StationBase::hasCoordinates() const { return (latitude != 0.0 || longitude != 0.0); }

/**
 * @brief Chức năng: Cập nhật tên trạm.
 *        Nhiệm vụ: Gán chuỗi n cho name.
 */
void StationBase::setName(const string& n) { name = n; }

/**
 * @brief Chức năng: Cập nhật địa chỉ trạm.
 *        Nhiệm vụ: Gán chuỗi addr cho address.
 */
void StationBase::setAddress(const string& addr) { address = addr; }

/**
 * @brief Chức năng: Đặt lại chỉ số kWh đồng hồ điện.
 *        Nhiệm vụ: Chuyển tiếp cho meter.setTotalKWh(kwh).
 */
void StationBase::setTotalKWh(float kwh) { meter.setTotalKWh(kwh); }

/**
 * @brief Chức năng: Cộng dồn kWh vào đồng hồ điện.
 *        Nhiệm vụ: Chuyển tiếp cho meter.addKWh(kwh).
 */
void StationBase::addMeterKWh(float kwh) { meter.addKWh(kwh); }

/**
 * @brief Chức năng: Cập nhật tọa độ GPS của trạm.
 *        Nhiệm vụ: Gán cặp (lat, lon) vào latitude và longitude.
 */
void StationBase::setCoordinates(double lat, double lon) { latitude = lat; longitude = lon; }

/**
 * @brief Chức năng: So sánh bằng hai trạm dịch vụ theo stationId.
 *        Nhiệm vụ: Trả về true nếu cùng mã trạm.
 */
bool StationBase::operator==(const StationBase& other) const {
    return stationId == other.stationId;
}

/**
 * @brief Chức năng: So sánh trạm với chuỗi mã trạm.
 *        Nhiệm vụ: Trả về true nếu stationId == stId.
 */
bool StationBase::operator==(const string& stId) const {
    return stationId == stId;
}

// --- ChargingStation ---

/**
 * @brief Chức năng: Khởi tạo trạm sạc điện mặc định.
 *        Nhiệm vụ: Kế thừa khởi tạo mặc định từ StationBase.
 */
ChargingStation::ChargingStation() : StationBase() {}

/**
 * @brief Chức năng: Khởi tạo trạm sạc điện có tham số.
 *        Nhiệm vụ: Gọi hàm dựng StationBase với mã, tên, địa chỉ, kWh và tọa độ.
 */
ChargingStation::ChargingStation(const string& id, const string& n, const string& addr, float totalKWh,
                                 double lat, double lon)
    : StationBase(id, n, addr, totalKWh, lat, lon) {}

/**
 * @brief Chức năng: Lấy danh sách cổng sạc (chỉ đọc).
 *        Nhiệm vụ: Trả về tham chiếu hằng tới mảng ports.
 */
const MyVector<ChargingPort>& ChargingStation::getPorts() const { return ports; }

/**
 * @brief Chức năng: Lấy danh sách cổng sạc (có thể ghi).
 *        Nhiệm vụ: Trả về tham chiếu tới mảng ports.
 */
MyVector<ChargingPort>& ChargingStation::getPorts() { return ports; }

/**
 * @brief Chức năng: Bổ sung một cổng sạc mới vào trạm.
 *        Nhiệm vụ: Đưa port vào cuối danh sách ports.
 */
void ChargingStation::addPort(const ChargingPort& port) {
    ports.push_back(port);
}

/**
 * @brief Chức năng: Xóa cổng sạc khỏi trạm theo mã portId.
 *        Nhiệm vụ: Tìm cổng khớp portId, xóa khỏi mảng ports và trả về true nếu thành công.
 */
bool ChargingStation::removePort(const string& portId) {
    for (auto it = ports.begin(); it != ports.end(); ++it) {
        if (*it == portId) {
            ports.erase(it);
            return true;
        }
    }
    return false;
}

/**
 * @brief Chức năng: Tìm kiếm cổng sạc theo mã portId trong trạm.
 *        Nhiệm vụ: Duyệt danh sách ports và trả về con trỏ tới cổng phù hợp (hoặc nullptr).
 */
ChargingPort* ChargingStation::getPortById(const string& portId) {
    for (auto& p : ports) {
        if (p == portId) return &p;
    }
    return nullptr;
}

/**
 * @brief Chức năng: Lấy tên phân loại của trạm sạc điện.
 *        Nhiệm vụ: Trả về chuỗi "Trạm Sạc Điện".
 */
string ChargingStation::getStationCategory() const {
    return "Trạm Sạc Điện";
}

/**
 * @brief Chức năng: Kiểm tra xe v có tương thích với trạm sạc điện hay không.
 *        Nhiệm vụ: Gọi đa hình v.canChargeAtStation().
 */
bool ChargingStation::isVehicleSupported(const Vehicle& v) const {
    return v.canChargeAtStation();
}

/**
 * @brief Chức năng: Tính tiền điện của phiên sạc.
 *        Nhiệm vụ: Trả về tích energyKWh * unitPrice.
 */
float ChargingStation::calculateServiceCost(float energyKWh, float unitPrice) const {
    return energyKWh * unitPrice;
}

/**
 * @brief Chức năng: Đếm số cổng sạc đang trống.
 *        Nhiệm vụ: Duyệt ports và đếm các cổng có trạng thái AVAILABLE.
 */
int ChargingStation::getAvailableUnits() const {
    int avail = 0;
    for (size_t i = 0; i < ports.size(); ++i) {
        if (ports[i].getStatus() == AVAILABLE) avail++;
    }
    return avail;
}

/**
 * @brief Chức năng: Lấy tổng số cổng sạc thuộc trạm.
 *        Nhiệm vụ: Trả về kích thước mảng ports.
 */
int ChargingStation::getTotalUnits() const {
    return (int)ports.size();
}

/**
 * @brief Chức năng: Xác định mã trạng thái ghim bản đồ của trạm sạc.
 *        Nhiệm vụ: Trả về 0 (có cổng trống), 1 (đang bận), hoặc 2 (bảo trì / chưa có cổng).
 */
int ChargingStation::getMapStatusCode() const {
    int avail = 0, occ = 0;
    for (size_t i = 0; i < ports.size(); ++i) {
        if (ports[i].getStatus() == AVAILABLE) avail++;
        else if (ports[i].getStatus() == OCCUPIED) occ++;
    }
    if (avail > 0) return 0;
    if (occ > 0) return 1;
    return 2;
}

/**
 * @brief Chức năng: Tạo dòng tóm tắt trạng thái cổng sạc cho danh sách bản đồ.
 *        Nhiệm vụ: Ghép mã trạm cùng tỷ lệ cổng trống trên tổng số cổng.
 */
string ChargingStation::getMapStatusSummary() const {
    return "[" + stationId + "] " + to_string(getAvailableUnits()) + "/" + to_string(getTotalUnits()) + " cổng trống";
}

/**
 * @brief Chức năng: Xuất thông tin tóm tắt trạm sạc ra luồng ostream.
 *        Nhiệm vụ: In mã trạm, tên, địa chỉ, số cổng và tổng kWh.
 */
ostream& operator<<(ostream& os, const ChargingStation& st) {
    os << "[" << st.stationId << "] " << st.name << " - " << st.address
       << " | So cong: " << st.ports.size()
       << " | Dong ho dien: " << st.getTotalKWh() << " kWh";
    return os;
}

// --- SwapStation (Tủ đổi pin xe máy) ---

/**
 * @brief Chức năng: Khởi tạo tủ đổi pin mặc định.
 *        Nhiệm vụ: Thiết lập 10 ngăn, 8 pin sẵn sàng và phí đổi 25.000 VND.
 */
SwapStation::SwapStation()
    : StationBase(), totalSlots(10), availableBatteries(8), swapFee(25000.0f) {}

/**
 * @brief Chức năng: Khởi tạo tủ đổi pin với thông số và tọa độ cụ thể.
 *        Nhiệm vụ: Chuẩn hóa totalSlots > 0, availableBatteries trong [0, totalSlots] và swapFee > 0.
 */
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

/**
 * @brief Chức năng: Lấy tổng số ngăn chứa pin của tủ.
 *        Nhiệm vụ: Trả về totalSlots.
 */
int SwapStation::getTotalSlots() const { return totalSlots; }

/**
 * @brief Chức năng: Lấy số pin đầy sẵn sàng đổi trong tủ.
 *        Nhiệm vụ: Trả về availableBatteries.
 */
int SwapStation::getAvailableBatteries() const { return availableBatteries; }

/**
 * @brief Chức năng: Lấy phí đổi pin mỗi lượt (VND).
 *        Nhiệm vụ: Trả về swapFee.
 */
float SwapStation::getSwapFee() const { return swapFee; }

/**
 * @brief Chức năng: Cập nhật tổng số ngăn của tủ đổi pin.
 *        Nhiệm vụ: Lưu slots > 0 và kẹp availableBatteries không vượt quá totalSlots.
 */
void SwapStation::setTotalSlots(int slots) {
    if (slots > 0) {
        totalSlots = slots;
        if (availableBatteries > totalSlots) availableBatteries = totalSlots;
    }
}

/**
 * @brief Chức năng: Cập nhật số lượng pin đầy hiện có.
 *        Nhiệm vụ: Kẹp giá trị avail vào khoảng hợp lệ [0, totalSlots].
 */
void SwapStation::setAvailableBatteries(int avail) {
    if (avail < 0) avail = 0;
    if (avail > totalSlots) avail = totalSlots;
    availableBatteries = avail;
}

/**
 * @brief Chức năng: Cập nhật phí đổi pin cố định.
 *        Nhiệm vụ: Ghi nhận fee mới nếu dương.
 */
void SwapStation::setSwapFee(float fee) {
    if (fee > 0.0f) swapFee = fee;
}

/**
 * @brief Chức năng: Trừ 1 viên pin đầy khi khách thực hiện đổi pin.
 *        Nhiệm vụ: Kiểm tra còn pin khả dụng, giảm availableBatteries và trả về true/false.
 */
bool SwapStation::consumeOneBattery() {
    if (availableBatteries > 0) {
        availableBatteries--;
        return true;
    }
    return false;
}

/**
 * @brief Chức năng: Bổ sung/nạp đầy lại toàn bộ pin trong tủ.
 *        Nhiệm vụ: Đặt availableBatteries bằng tổng số ngăn totalSlots.
 */
void SwapStation::restockAllBatteries() {
    availableBatteries = totalSlots;
}

/**
 * @brief Chức năng: Lấy tên loại tủ đổi pin xe máy.
 *        Nhiệm vụ: Trả về chuỗi "Tủ Đổi Pin Xe Máy".
 */
string SwapStation::getStationCategory() const {
    return "Tủ Đổi Pin Xe Máy";
}

/**
 * @brief Chức năng: Kiểm tra xe v có được phép đổi pin hay không.
 *        Nhiệm vụ: Gọi đa hình v.canSwapBattery() (chỉ hỗ trợ xe máy điện).
 */
bool SwapStation::isVehicleSupported(const Vehicle& v) const {
    return v.canSwapBattery();
}

/**
 * @brief Chức năng: Tính phí dịch vụ cho một lượt đổi pin.
 *        Nhiệm vụ: Trả về đơn giá cố định (unitPrice nếu > 0, ngược lại swapFee).
 */
float SwapStation::calculateServiceCost(float energyKWh, float unitPrice) const {
    (void)energyKWh;
    return (unitPrice > 0.0f) ? unitPrice : swapFee;
}

/**
 * @brief Chức năng: Khẳng định đây là đối tượng tủ đổi pin.
 *        Nhiệm vụ: Trả về true cho các hàm xử lý đa hình StationBase.
 */
bool SwapStation::isSwapStation() const {
    return true;
}

/**
 * @brief Chức năng: Lấy số đơn vị sẵn sàng (pin đầy).
 *        Nhiệm vụ: Trả về availableBatteries.
 */
int SwapStation::getAvailableUnits() const {
    return availableBatteries;
}

/**
 * @brief Chức năng: Lấy tổng số đơn vị của tủ.
 *        Nhiệm vụ: Trả về totalSlots.
 */
int SwapStation::getTotalUnits() const {
    return totalSlots;
}

/**
 * @brief Chức năng: Trả về mã màu ghim bản đồ cho tủ đổi pin.
 *        Nhiệm vụ: Trả về mã 3 để hiển thị màu tím đặc trưng.
 */
int SwapStation::getMapStatusCode() const {
    return 3;
}

/**
 * @brief Chức năng: Tạo chuỗi mô tả ngắn số pin đầy của tủ trên bản đồ.
 *        Nhiệm vụ: Định dạng "Tủ đổi pin • X/Y pin đầy".
 */
string SwapStation::getMapStatusSummary() const {
    return "Tủ đổi pin • " + to_string(availableBatteries) + "/" + to_string(totalSlots) + " pin đầy";
}

/**
 * @brief Chức năng: Xuất thông tin tóm tắt tủ đổi pin ra luồng ostream.
 *        Nhiệm vụ: In mã tủ, tên, địa chỉ, số pin đầy và phí đổi.
 */
ostream& operator<<(ostream& os, const SwapStation& sw) {
    os << "[" << sw.stationId << "] " << sw.name << " - " << sw.address
       << " | Pin day: " << sw.availableBatteries << "/" << sw.totalSlots
       << " | Phi doi: " << sw.swapFee << " VND";
    return os;
}

// =====================================================================
// CÀI ĐẶT LỚP CHARGING SESSION & INVOICE
// =====================================================================

/**
 * @brief Chức năng: Khởi tạo phiên sạc mặc định rỗng.
 *        Nhiệm vụ: Đặt toàn bộ thời gian, điện năng, chi phí về 0 và isActive = false.
 */
ChargingSession::ChargingSession()
    : sessionId(""), customerId(""), stationId(""), portId(""),
      startTime(0), endTime(0), energyKWh(0.0f), cost(0.0f), isActive(false) {}

/**
 * @brief Chức năng: Khởi tạo một phiên sạc mới đang diễn ra.
 *        Nhiệm vụ: Gán khóa liên kết, mốc thời gian bắt đầu và bật cờ isActive = true.
 */
ChargingSession::ChargingSession(const string& sId, const string& cId, const string& stId,
                                 const string& pId, long long start)
    : sessionId(sId), customerId(cId), stationId(stId), portId(pId),
      startTime(start), endTime(0), energyKWh(0.0f), cost(0.0f), isActive(true) {}

/**
 * @brief Chức năng: Lấy mã phiên sạc.
 *        Nhiệm vụ: Trả về sessionId.
 */
string ChargingSession::getSessionId() const { return sessionId; }

/**
 * @brief Chức năng: Lấy mã khách hàng của phiên.
 *        Nhiệm vụ: Trả về customerId.
 */
string ChargingSession::getCustomerId() const { return customerId; }

/**
 * @brief Chức năng: Lấy mã trạm của phiên.
 *        Nhiệm vụ: Trả về stationId.
 */
string ChargingSession::getStationId() const { return stationId; }

/**
 * @brief Chức năng: Lấy mã cổng sạc của phiên.
 *        Nhiệm vụ: Trả về portId.
 */
string ChargingSession::getPortId() const { return portId; }

/**
 * @brief Chức năng: Lấy thời gian bắt đầu phiên.
 *        Nhiệm vụ: Trả về startTime.
 */
long long ChargingSession::getStartTime() const { return startTime; }

/**
 * @brief Chức năng: Lấy thời gian kết thúc phiên.
 *        Nhiệm vụ: Trả về endTime.
 */
long long ChargingSession::getEndTime() const { return endTime; }

/**
 * @brief Chức năng: Lấy sản lượng điện đã nạp (kWh).
 *        Nhiệm vụ: Trả về energyKWh.
 */
float ChargingSession::getEnergyKWh() const { return energyKWh; }

/**
 * @brief Chức năng: Lấy tổng chi phí phiên (VND).
 *        Nhiệm vụ: Trả về cost.
 */
float ChargingSession::getCost() const { return cost; }

/**
 * @brief Chức năng: Lấy trạng thái hoạt động của phiên.
 *        Nhiệm vụ: Trả về isActive.
 */
bool ChargingSession::getIsActive() const { return isActive; }

/**
 * @brief Chức năng: Gán thời gian kết thúc phiên.
 *        Nhiệm vụ: Cập nhật endTime.
 */
void ChargingSession::setEndTime(long long endT) { endTime = endT; }

/**
 * @brief Chức năng: Gán điện năng tiêu thụ của phiên.
 *        Nhiệm vụ: Cập nhật energyKWh.
 */
void ChargingSession::setEnergyKWh(float energy) { energyKWh = energy; }

/**
 * @brief Chức năng: Gán chi phí của phiên.
 *        Nhiệm vụ: Cập nhật cost.
 */
void ChargingSession::setCost(float c) { cost = c; }

/**
 * @brief Chức năng: Gán trạng thái hoạt động của phiên.
 *        Nhiệm vụ: Cập nhật isActive.
 */
void ChargingSession::setIsActive(bool active) { isActive = active; }

/**
 * @brief Chức năng: Hoàn tất phiên sạc hiện tại.
 *        Nhiệm vụ: Ghi nhận thời gian kết thúc, tổng điện năng, chi phí và tắt cờ isActive.
 */
void ChargingSession::endSession(long long endT, float energy, float totalCost) {
    endTime = endT;
    energyKWh = energy;
    cost = totalCost;
    isActive = false;
}

/**
 * @brief Chức năng: So sánh bằng hai phiên sạc theo sessionId.
 *        Nhiệm vụ: Trả về true nếu cùng mã phiên.
 */
bool ChargingSession::operator==(const ChargingSession& other) const {
    return sessionId == other.sessionId;
}

/**
 * @brief Chức năng: Khởi tạo hóa đơn mặc định rỗng.
 *        Nhiệm vụ: Gán chuỗi rỗng và giá trị số về 0.
 */
Invoice::Invoice() : invoiceId(""), sessionId(""), customerId(""), totalAmount(0.0f), date(0) {}

/**
 * @brief Chức năng: Khởi tạo hóa đơn có tham số đầy đủ.
 *        Nhiệm vụ: Gán mã hóa đơn, mã phiên, mã khách hàng, tổng tiền và ngày lập.
 */
Invoice::Invoice(const string& id, const string& sId, const string& cId, float amount, long long d)
    : invoiceId(id), sessionId(sId), customerId(cId), totalAmount(amount), date(d) {}

/**
 * @brief Chức năng: Lấy mã hóa đơn.
 *        Nhiệm vụ: Trả về invoiceId.
 */
string Invoice::getInvoiceId() const { return invoiceId; }

/**
 * @brief Chức năng: Lấy mã phiên sạc tương ứng.
 *        Nhiệm vụ: Trả về sessionId.
 */
string Invoice::getSessionId() const { return sessionId; }

/**
 * @brief Chức năng: Lấy mã khách hàng thanh toán.
 *        Nhiệm vụ: Trả về customerId.
 */
string Invoice::getCustomerId() const { return customerId; }

/**
 * @brief Chức năng: Lấy tổng số tiền thanh toán (VND).
 *        Nhiệm vụ: Trả về totalAmount.
 */
float Invoice::getTotalAmount() const { return totalAmount; }

/**
 * @brief Chức năng: Lấy thời điểm lập hóa đơn.
 *        Nhiệm vụ: Trả về date (Unix timestamp).
 */
long long Invoice::getDate() const { return date; }

/**
 * @brief Chức năng: So sánh bằng hai hóa đơn theo invoiceId.
 *        Nhiệm vụ: Trả về true nếu trùng mã hóa đơn.
 */
bool Invoice::operator==(const Invoice& other) const {
    return invoiceId == other.invoiceId;
}

/**
 * @brief Chức năng: So sánh hóa đơn với chuỗi mã hóa đơn.
 *        Nhiệm vụ: Trả về true nếu invoiceId == invId.
 */
bool Invoice::operator==(const string& invId) const {
    return invoiceId == invId;
}

/**
 * @brief Chức năng: So sánh nhỏ hơn giữa hai hóa đơn.
 *        Nhiệm vụ: So sánh totalAmount trước, nếu bằng nhau so sánh tiếp theo date.
 */
bool Invoice::operator<(const Invoice& other) const {
    if (totalAmount != other.totalAmount) return totalAmount < other.totalAmount;
    return date < other.date;
}

/**
 * @brief Chức năng: So sánh lớn hơn giữa hai hóa đơn.
 *        Nhiệm vụ: So sánh totalAmount trước, nếu bằng nhau so sánh tiếp theo date.
 */
bool Invoice::operator>(const Invoice& other) const {
    if (totalAmount != other.totalAmount) return totalAmount > other.totalAmount;
    return date > other.date;
}

/**
 * @brief Chức năng: Xuất thông tin tóm tắt hóa đơn ra luồng ostream.
 *        Nhiệm vụ: In mã hóa đơn, mã phiên, khách hàng, số tiền và thời điểm lập.
 */
ostream& operator<<(ostream& os, const Invoice& inv) {
    os << "[" << inv.invoiceId << "] Phien: " << inv.sessionId
       << " | KH: " << inv.customerId
       << " | Tong tien: " << inv.totalAmount << " VND"
       << " | Thoi gian: " << inv.date;
    return os;
}
