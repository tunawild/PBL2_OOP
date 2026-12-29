#pragma once
#include "DataStructures.h"
#include <string>
#include <iostream>

using namespace std;

// =====================================================================
// TẦNG DỮ LIỆU (DATA LAYER) - CÁC LỚP THỰC THỂ HƯỚNG ĐỐI TƯỢNG (MODELS)
// Bao gồm: ElectricMeter, Vehicle (ElectricCar, ElectricMotorbike),
//          User (Admin, Customer), ChargingPort, StationBase
//          (ChargingStation, SwapStation), ChargingSession và Invoice.
// =====================================================================

/**
 * @enum UserRole
 * @brief Chức năng: Định nghĩa phân quyền tài khoản trong hệ thống.
 *        Nhiệm vụ: Phân biệt vai trò Quản trị viên (ROLE_ADMIN) và Khách hàng (ROLE_CUSTOMER).
 */
enum UserRole {
    ROLE_ADMIN,     // Quản trị viên hệ thống
    ROLE_CUSTOMER   // Khách hàng sử dụng dịch vụ sạc / đổi pin
};

/**
 * @enum PortType
 * @brief Chức năng: Định nghĩa phân loại công suất của cổng sạc điện.
 *        Nhiệm vụ: Phân biệt 3 chuẩn sạc gồm AC Standard, DC Fast và DC Supercharge.
 */
enum PortType {
    AC_STANDARD = 0,    // Sạc tiêu chuẩn AC (~11-22kW)
    DC_FAST = 1,        // Sạc nhanh DC (~50-60kW)
    DC_SUPERCHARGE = 2  // Sạc siêu nhanh DC Supercharge (~150-250kW)
};

/**
 * @enum PortStatus
 * @brief Chức năng: Định nghĩa trạng thái hoạt động hiện tại của cổng sạc.
 *        Nhiệm vụ: Theo dõi cổng đang trống, đang phục vụ sạc hay tạm ngưng bảo trì.
 */
enum PortStatus {
    AVAILABLE = 0,      // Cổng trống, sẵn sàng phục vụ
    OCCUPIED = 1,       // Cổng đang có xe kết nối và sạc
    MAINTENANCE = 2     // Cổng đang bảo trì hoặc gặp sự cố kỹ thuật
};

/**
 * @enum VehicleType
 * @brief Chức năng: Định nghĩa loại phương tiện điện của khách hàng.
 *        Nhiệm vụ: Phân biệt Ô tô điện (chỉ sạc tại cổng) và Xe máy điện (sạc hoặc đổi pin nhanh).
 */
enum VehicleType {
    VEHICLE_CAR = 0,        // Ô tô điện
    VEHICLE_MOTORBIKE = 1   // Xe máy điện
};

// =====================================================================
// LỚP ĐỒNG HỒ ĐIỆN (ELECTRIC METER)
// =====================================================================

/**
 * @class ElectricMeter
 * @brief Chức năng: Mô phỏng đồng hồ đo tổng sản lượng điện tiêu thụ của một trạm.
 *        Nhiệm vụ: Lưu trữ, cập nhật và cộng dồn số kWh phát ra sau mỗi phiên sạc hoặc đổi pin.
 */
class ElectricMeter {
private:
    float totalKWh;     // Tổng lượng điện tiêu thụ (kWh)

public:
    /**
     * @brief Chức năng: Khởi tạo đồng hồ điện với chỉ số ban đầu.
     *        Nhiệm vụ: Gán giá trị initialKWh (mặc định 0.0f nếu âm).
     */
    ElectricMeter(float initialKWh = 0.0f);

    /**
     * @brief Chức năng: Đọc chỉ số điện năng tích lũy hiện tại.
     *        Nhiệm vụ: Trả về tổng số kWh đã ghi nhận.
     */
    float getTotalKWh() const;

    /**
     * @brief Chức năng: Thiết lập lại chỉ số điện năng của đồng hồ.
     *        Nhiệm vụ: Cập nhật totalKWh khi nạp từ CSV hoặc đồng bộ dữ liệu (chỉ nhận giá trị >= 0).
     */
    void setTotalKWh(float kwh);

    /**
     * @brief Chức năng: Cộng dồn sản lượng điện mới vào đồng hồ.
     *        Nhiệm vụ: Tăng totalKWh thêm lượng kwh dương sau khi kết thúc giao dịch.
     */
    void addKWh(float kwh);
};

// =====================================================================
// CÂY KẾ THỪA PHƯƠNG TIỆN (VEHICLE -> ELECTRIC CAR / ELECTRIC MOTORBIKE)
// =====================================================================

/**
 * @class Vehicle
 * @brief Chức năng: Lớp cơ sở trừu tượng biểu diễn phương tiện điện của khách hàng.
 *        Nhiệm vụ: Đóng gói thông số kỹ thuật chung (biển số, dòng xe, dung lượng pin, % pin)
 *        và khai báo các hành vi đa hình về khả năng sạc điện, đổi pin và nhân bản đối tượng.
 */
class Vehicle {
protected:
    string licensePlate;    // Biển số phương tiện
    string model;           // Tên dòng xe (VF8, Evo200...)
    float batteryCapacity;  // Dung lượng pin tối đa (kWh)
    float batteryPercent;   // Phần trăm pin hiện tại (0% - 100%)
    VehicleType type;       // Loại phương tiện (Ô tô / Xe máy)

public:
    /**
     * @brief Chức năng: Khởi tạo đối tượng phương tiện cơ sở.
     *        Nhiệm vụ: Gán biển số, dòng xe, dung lượng pin (>0), % pin (kẹp trong [0, 100]) và loại xe.
     */
    Vehicle(const string& plate, const string& mdl, float cap, float pct, VehicleType t);

    /**
     * @brief Chức năng: Hàm hủy ảo cho lớp cơ sở đa hình Vehicle.
     *        Nhiệm vụ: Đảm bảo giải phóng đúng lớp dẫn xuất khi xóa qua con trỏ Vehicle*.
     */
    virtual ~Vehicle() = default;

    /**
     * @brief Chức năng: Lấy biển số xe.
     *        Nhiệm vụ: Trả về chuỗi biển số hiện tại của phương tiện.
     */
    string getLicensePlate() const;

    /**
     * @brief Chức năng: Lấy tên dòng xe.
     *        Nhiệm vụ: Trả về chuỗi mô tả mẫu xe.
     */
    string getModel() const;

    /**
     * @brief Chức năng: Lấy dung lượng pin tối đa của xe.
     *        Nhiệm vụ: Trả về giá trị dung lượng pin tính bằng kWh.
     */
    float getBatteryCapacity() const;

    /**
     * @brief Chức năng: Lấy mức phần trăm pin hiện tại của xe.
     *        Nhiệm vụ: Trả về giá trị từ 0.0f đến 100.0f.
     */
    float getBatteryPercent() const;

    /**
     * @brief Chức năng: Lấy mã phân loại phương tiện.
     *        Nhiệm vụ: Trả về enum VehicleType (VEHICLE_CAR hoặc VEHICLE_MOTORBIKE).
     */
    VehicleType getType() const;

    /**
     * @brief Chức năng: Cập nhật biển số xe.
     *        Nhiệm vụ: Gán biển số mới cho phương tiện.
     */
    void setLicensePlate(const string& plate);

    /**
     * @brief Chức năng: Cập nhật tên dòng xe.
     *        Nhiệm vụ: Gán tên dòng xe mới cho phương tiện.
     */
    void setModel(const string& mdl);

    /**
     * @brief Chức năng: Cập nhật dung lượng pin tối đa.
     *        Nhiệm vụ: Ghi nhận dung lượng mới nếu cap > 0.
     */
    void setBatteryCapacity(float cap);

    /**
     * @brief Chức năng: Cập nhật phần trăm pin hiện tại.
     *        Nhiệm vụ: Kẹp giá trị pct vào đoạn [0, 100] trước khi lưu.
     */
    void setBatteryPercent(float pct);

    /**
     * @brief Chức năng: Trả về tên loại phương tiện tiếng Việt (thuần ảo).
     *        Nhiệm vụ: Buộc lớp dẫn xuất cung cấp nhãn hiển thị phù hợp trên giao diện.
     */
    virtual string getVehicleTypeName() const = 0;

    /**
     * @brief Chức năng: Kiểm tra phương tiện có hỗ trợ đổi pin tại tủ đổi pin không (thuần ảo).
     *        Nhiệm vụ: Phân tách nghiệp vụ giữa ô tô điện và xe máy điện qua đa hình.
     */
    virtual bool canSwapBattery() const = 0;

    /**
     * @brief Chức năng: Kiểm tra phương tiện có hỗ trợ sạc tại trạm sạc điện không (thuần ảo).
     *        Nhiệm vụ: Xác định khả năng sử dụng cổng sạc tại ChargingStation.
     */
    virtual bool canChargeAtStation() const = 0;

    /**
     * @brief Chức năng: Nhân bản sâu đối tượng phương tiện (Prototype Pattern).
     *        Nhiệm vụ: Tạo bản sao động đúng kiểu thực tế để Customer thực hiện sao chép sâu an toàn.
     */
    virtual Vehicle* clone() const = 0;
};

/**
 * @class ElectricCar
 * @brief Chức năng: Thực thể Ô tô điện kế thừa từ lớp trừu tượng Vehicle.
 *        Nhiệm vụ: Cài đặt đặc trưng của ô tô điện (chỉ hỗ trợ sạc tại trạm sạc, không đổi pin tủ).
 */
class ElectricCar : public Vehicle {
public:
    /**
     * @brief Chức năng: Khởi tạo đối tượng Ô tô điện.
     *        Nhiệm vụ: Gán thông số mặc định (dung lượng 75 kWh, pin 30%) và loại VEHICLE_CAR.
     */
    ElectricCar(const string& plate = "", const string& mdl = "", float cap = 75.0f, float pct = 30.0f);

    /**
     * @brief Chức năng: Lấy tên hiển thị loại phương tiện Ô tô điện.
     *        Nhiệm vụ: Trả về chuỗi "Ô tô điện".
     */
    virtual string getVehicleTypeName() const override;

    /**
     * @brief Chức năng: Xác định khả năng đổi pin của ô tô điện.
     *        Nhiệm vụ: Luôn trả về false vì ô tô điện không đổi pin tại tủ xe máy.
     */
    virtual bool canSwapBattery() const override;

    /**
     * @brief Chức năng: Xác định khả năng sạc tại trạm sạc của ô tô điện.
     *        Nhiệm vụ: Luôn trả về true.
     */
    virtual bool canChargeAtStation() const override;

    /**
     * @brief Chức năng: Tạo bản sao động của đối tượng ElectricCar.
     *        Nhiệm vụ: Cấp phát mới một ElectricCar giống hệt đối tượng hiện tại.
     */
    virtual Vehicle* clone() const override;
};

/**
 * @class ElectricMotorbike
 * @brief Chức năng: Thực thể Xe máy điện kế thừa từ lớp trừu tượng Vehicle.
 *        Nhiệm vụ: Cài đặt đặc trưng của xe máy điện (hỗ trợ cả sạc điện và đổi pin nhanh tại tủ).
 */
class ElectricMotorbike : public Vehicle {
public:
    /**
     * @brief Chức năng: Khởi tạo đối tượng Xe máy điện.
     *        Nhiệm vụ: Gán thông số mặc định (dung lượng 3.5 kWh, pin 30%) và loại VEHICLE_MOTORBIKE.
     */
    ElectricMotorbike(const string& plate = "", const string& mdl = "", float cap = 3.5f, float pct = 30.0f);

    /**
     * @brief Chức năng: Lấy tên hiển thị loại phương tiện Xe máy điện.
     *        Nhiệm vụ: Trả về chuỗi "Xe máy điện".
     */
    virtual string getVehicleTypeName() const override;

    /**
     * @brief Chức năng: Xác định khả năng đổi pin của xe máy điện.
     *        Nhiệm vụ: Luôn trả về true để cho phép giao dịch tại SwapStation.
     */
    virtual bool canSwapBattery() const override;

    /**
     * @brief Chức năng: Xác định khả năng sạc tại trạm sạc của xe máy điện.
     *        Nhiệm vụ: Luôn trả về true.
     */
    virtual bool canChargeAtStation() const override;

    /**
     * @brief Chức năng: Tạo bản sao động của đối tượng ElectricMotorbike.
     *        Nhiệm vụ: Cấp phát mới một ElectricMotorbike giống hệt đối tượng hiện tại.
     */
    virtual Vehicle* clone() const override;
};

// =====================================================================
// CÂY KẾ THỪA NGƯỜI DÙNG (USER -> ADMIN / CUSTOMER)
// =====================================================================

/**
 * @class User
 * @brief Chức năng: Lớp cơ sở trừu tượng đại diện cho mọi tài khoản đăng nhập hệ thống.
 *        Nhiệm vụ: Quản lý mã định danh, tên đăng nhập, mật khẩu, vai trò và cung cấp
 *        phương thức xác thực mật khẩu dùng chung cho Admin và Customer.
 */
class User {
protected:
    string id;          // Mã định danh người dùng (Khóa chính)
    string username;    // Tên đăng nhập duy nhất
    string password;    // Mật khẩu tài khoản
    UserRole role;      // Vai trò phân quyền

public:
    /**
     * @brief Chức năng: Hàm khởi tạo mặc định tài khoản rỗng.
     *        Nhiệm vụ: Gán chuỗi rỗng cho thông tin đăng nhập và vai trò mặc định ROLE_CUSTOMER.
     */
    User();

    /**
     * @brief Chức năng: Hàm khởi tạo tài khoản với đầy đủ thông tin đăng nhập.
     *        Nhiệm vụ: Gán id, username, password và vai trò r cho đối tượng.
     */
    User(const string& id, const string& user, const string& pass, UserRole r);

    /**
     * @brief Chức năng: Hàm hủy ảo cho lớp cơ sở đa hình User.
     *        Nhiệm vụ: Đảm bảo giải phóng đúng tài nguyên khi thao tác qua con trỏ User*.
     */
    virtual ~User() = default;

    /**
     * @brief Chức năng: Lấy mã định danh người dùng.
     *        Nhiệm vụ: Trả về thuộc tính id.
     */
    string getId() const;

    /**
     * @brief Chức năng: Lấy tên đăng nhập của tài khoản.
     *        Nhiệm vụ: Trả về thuộc tính username.
     */
    string getUsername() const;

    /**
     * @brief Chức năng: Lấy mật khẩu của tài khoản (phục vụ lưu CSV).
     *        Nhiệm vụ: Trả về thuộc tính password.
     */
    string getPassword() const;

    /**
     * @brief Chức năng: Lấy vai trò phân quyền của tài khoản.
     *        Nhiệm vụ: Trả về enum UserRole.
     */
    UserRole getRole() const;

    /**
     * @brief Chức năng: Kiểm tra mật khẩu người dùng nhập vào có khớp hay không.
     *        Nhiệm vụ: So sánh chuỗi pass với mật khẩu đang lưu và trả về kết quả đúng/sai.
     */
    bool checkPassword(const string& pass) const;

    /**
     * @brief Chức năng: Cập nhật mật khẩu mới cho tài khoản.
     *        Nhiệm vụ: Ghi đè mật khẩu nếu chuỗi newPass không rỗng.
     */
    void setPassword(const string& newPass);

    /**
     * @brief Chức năng: Toán tử so sánh bằng hai người dùng.
     *        Nhiệm vụ: Trả về true nếu hai đối tượng User có cùng mã id.
     */
    bool operator==(const User& other) const;

    /**
     * @brief Chức năng: Trả về tên vai trò dạng chuỗi (thuần ảo).
     *        Nhiệm vụ: Cho phép lấy nhãn vai trò đa hình từ con trỏ User*.
     */
    virtual string getRoleName() const = 0;
};

/**
 * @class Admin
 * @brief Chức năng: Thực thể Quản trị viên kế thừa từ User.
 *        Nhiệm vụ: Đại diện cho tài khoản điều hành quản lý trạm sạc, tủ đổi pin, khách hàng và hóa đơn.
 */
class Admin : public User {
public:
    /**
     * @brief Chức năng: Khởi tạo đối tượng Admin mặc định.
     *        Nhiệm vụ: Gọi hàm dựng User với vai trò ROLE_ADMIN.
     */
    Admin();

    /**
     * @brief Chức năng: Khởi tạo đối tượng Admin có mã, tên đăng nhập và mật khẩu.
     *        Nhiệm vụ: Gán thông tin tài khoản quản trị và cố định vai trò ROLE_ADMIN.
     */
    Admin(const string& id, const string& user, const string& pass);

    /**
     * @brief Chức năng: Lấy tên vai trò của Quản trị viên.
     *        Nhiệm vụ: Trả về chuỗi "Admin".
     */
    virtual string getRoleName() const override;
};

/**
 * @class Customer
 * @brief Chức năng: Thực thể Khách hàng kế thừa từ User và sở hữu một phương tiện Vehicle* đa hình.
 *        Nhiệm vụ: Lưu trữ hồ sơ cá nhân, ví điện tử (nạp/trừ tiền), quản lý bộ nhớ phương tiện theo
 *        Rule of Three và cung cấp các toán tử so sánh phục vụ tìm kiếm/sắp xếp theo số dư.
 */
class Customer : public User {
private:
    string name;            // Họ và tên khách hàng
    string phone;           // Số điện thoại liên hệ
    float balance;          // Số dư ví điện tử (VND)
    Vehicle* vehicle;       // Con trỏ đa hình tới ElectricCar hoặc ElectricMotorbike

    /**
     * @brief Chức năng: Khởi tạo hoặc thay thế đối tượng phương tiện đa hình.
     *        Nhiệm vụ: Giải phóng vehicle cũ (nếu có) và cấp phát ElectricCar hoặc ElectricMotorbike theo vType.
     */
    void createVehicle(const string& license, const string& model, float cap, float pct, VehicleType vType);

public:
    /**
     * @brief Chức năng: Khởi tạo khách hàng mặc định.
     *        Nhiệm vụ: Gán thông tin rỗng, số dư 0 và tạo sẵn một đối tượng ElectricCar mặc định.
     */
    Customer();

    /**
     * @brief Chức năng: Khởi tạo khách hàng đầy đủ thông tin hồ sơ, ví và phương tiện.
     *        Nhiệm vụ: Thiết lập toàn bộ thuộc tính người dùng, số dư và phương tiện tương ứng.
     */
    Customer(const string& id, const string& user, const string& pass,
             const string& name, const string& phone, const string& license,
             const string& carModel, float capacity, float bal,
             float batPct = 30.0f, VehicleType vType = VEHICLE_CAR);

    /**
     * @brief Chức năng: Hàm khởi tạo sao chép sâu khách hàng (Deep Copy).
     *        Nhiệm vụ: Sao chép toàn bộ thuộc tính và nhân bản con trỏ vehicle qua clone().
     */
    Customer(const Customer& other);

    /**
     * @brief Chức năng: Toán tử gán sao chép sâu cho khách hàng.
     *        Nhiệm vụ: Giải phóng vehicle cũ, sao chép thông tin và nhân bản vehicle từ other.
     */
    Customer& operator=(const Customer& other);

    /**
     * @brief Chức năng: Hàm hủy giải phóng phương tiện động của khách hàng.
     *        Nhiệm vụ: Thu hồi vùng nhớ con trỏ vehicle để chống rò rỉ bộ nhớ.
     */
    virtual ~Customer() override;

    /**
     * @brief Chức năng: Lấy họ và tên khách hàng.
     *        Nhiệm vụ: Trả về thuộc tính name.
     */
    string getName() const;

    /**
     * @brief Chức năng: Lấy số điện thoại khách hàng.
     *        Nhiệm vụ: Trả về thuộc tính phone.
     */
    string getPhone() const;

    /**
     * @brief Chức năng: Lấy biển số xe của khách hàng.
     *        Nhiệm vụ: Ủy quyền truy xuất từ đối tượng vehicle.
     */
    string getLicensePlate() const;

    /**
     * @brief Chức năng: Lấy tên dòng xe của khách hàng.
     *        Nhiệm vụ: Ủy quyền truy xuất từ đối tượng vehicle.
     */
    string getCarModel() const;

    /**
     * @brief Chức năng: Lấy dung lượng pin tối đa của xe (kWh).
     *        Nhiệm vụ: Ủy quyền truy xuất từ đối tượng vehicle (mặc định 75 kWh nếu rỗng).
     */
    float getBatteryCapacity() const;

    /**
     * @brief Chức năng: Lấy số dư ví điện tử hiện tại (VND).
     *        Nhiệm vụ: Trả về thuộc tính balance.
     */
    float getBalance() const;

    /**
     * @brief Chức năng: Lấy phần trăm pin hiện tại của xe.
     *        Nhiệm vụ: Ủy quyền truy xuất từ đối tượng vehicle.
     */
    float getBatteryPercent() const;

    /**
     * @brief Chức năng: Lấy loại phương tiện của khách hàng.
     *        Nhiệm vụ: Trả về VehicleType từ đối tượng vehicle.
     */
    VehicleType getVehicleType() const;

    /**
     * @brief Chức năng: Lấy tên hiển thị loại phương tiện tiếng Việt.
     *        Nhiệm vụ: Gọi đa hình vehicle->getVehicleTypeName().
     */
    string getVehicleTypeName() const;

    /**
     * @brief Chức năng: Lấy con trỏ chỉ đọc tới đối tượng phương tiện.
     *        Nhiệm vụ: Cho phép các lớp trạm kiểm tra tương thích phương tiện theo đa hình.
     */
    const Vehicle* getVehicle() const;

    /**
     * @brief Chức năng: Cập nhật họ và tên khách hàng.
     *        Nhiệm vụ: Gán giá trị mới cho thuộc tính name.
     */
    void setName(const string& n);

    /**
     * @brief Chức năng: Cập nhật số điện thoại liên hệ.
     *        Nhiệm vụ: Gán giá trị mới cho thuộc tính phone.
     */
    void setPhone(const string& p);

    /**
     * @brief Chức năng: Cập nhật biển số phương tiện.
     *        Nhiệm vụ: Chuyển tiếp giá trị mới vào đối tượng vehicle.
     */
    void setLicensePlate(const string& lp);

    /**
     * @brief Chức năng: Cập nhật tên dòng xe.
     *        Nhiệm vụ: Chuyển tiếp giá trị mới vào đối tượng vehicle.
     */
    void setCarModel(const string& cm);

    /**
     * @brief Chức năng: Cập nhật dung lượng pin tối đa của xe.
     *        Nhiệm vụ: Chuyển tiếp giá trị mới vào đối tượng vehicle.
     */
    void setBatteryCapacity(float cap);

    /**
     * @brief Chức năng: Thiết lập số dư ví điện tử.
     *        Nhiệm vụ: Cập nhật balance nếu giá trị bal >= 0.
     */
    void setBalance(float bal);

    /**
     * @brief Chức năng: Cập nhật phần trăm pin hiện tại của xe.
     *        Nhiệm vụ: Chuyển tiếp giá trị pct vào đối tượng vehicle.
     */
    void setBatteryPercent(float pct);

    /**
     * @brief Chức năng: Chuyển đổi loại phương tiện giữa Ô tô điện và Xe máy điện.
     *        Nhiệm vụ: Giữ nguyên thông số hiện có và tái tạo lớp dẫn xuất Vehicle tương ứng.
     */
    void setVehicleType(VehicleType vType);

    /**
     * @brief Chức năng: Trừ tiền thanh toán khỏi ví điện tử.
     *        Nhiệm vụ: Giảm balance theo số tiền amount và không để âm số dư.
     */
    void deductBalance(float amount);

    /**
     * @brief Chức năng: Nạp thêm tiền vào ví điện tử.
     *        Nhiệm vụ: Cộng thêm amount (nếu > 0) vào số dư balance.
     */
    void addBalance(float amount);

    /**
     * @brief Chức năng: Lấy tên vai trò của Khách hàng.
     *        Nhiệm vụ: Trả về chuỗi "Customer".
     */
    virtual string getRoleName() const override;

    /**
     * @brief Chức năng: So sánh bằng hai khách hàng theo mã ID hoặc biển số xe.
     *        Nhiệm vụ: Hỗ trợ tìm kiếm và kiểm tra trùng lặp khách hàng.
     */
    bool operator==(const Customer& other) const;

    /**
     * @brief Chức năng: So sánh khách hàng với một chuỗi mã ID hoặc biển số xe.
     *        Nhiệm vụ: Cho phép tìm nhanh đối tượng Customer từ chuỗi định danh.
     */
    bool operator==(const string& idOrPlate) const;

    /**
     * @brief Chức năng: So sánh nhỏ hơn giữa hai khách hàng theo số dư ví.
     *        Nhiệm vụ: Phục vụ sắp xếp danh sách khách hàng tăng/giảm dần bằng MyVector::sort.
     */
    bool operator<(const Customer& other) const;

    /**
     * @brief Chức năng: So sánh lớn hơn giữa hai khách hàng theo số dư ví.
     *        Nhiệm vụ: Phục vụ sắp xếp danh sách khách hàng tăng/giảm dần bằng MyVector::sort.
     */
    bool operator>(const Customer& other) const;

    /**
     * @brief Chức năng: Nạp chồng toán tử xuất luồng << cho đối tượng Customer.
     *        Nhiệm vụ: In tóm tắt mã, tên, phương tiện, mức pin và số dư ví ra luồng đầu ra.
     */
    friend ostream& operator<<(ostream& os, const Customer& c);
};

// =====================================================================
// LỚP CỔNG SẠC ĐIỆN (CHARGING PORT)
// =====================================================================

/**
 * @class ChargingPort
 * @brief Chức năng: Biểu diễn một trụ/cổng sạc cụ thể thuộc một trạm sạc điện.
 *        Nhiệm vụ: Lưu thông số kỹ thuật (mã cổng, loại cổng, công suất, đơn giá),
 *        theo dõi trạng thái phục vụ và liên kết mã phiên sạc hiện hành.
 */
class ChargingPort {
private:
    string portId;              // Mã cổng sạc trong trạm (VD: P01, P02)
    PortType type;              // Loại cổng sạc (AC, DC Fast, DC Supercharge)
    float powerKW;              // Công suất tối đa của cổng (kW)
    PortStatus status;          // Trạng thái hiện tại (Trống / Đang sạc / Bảo trì)
    float pricePerKWh;          // Đơn giá điện tại cổng (VND/kWh)
    string currentSessionId;    // Mã phiên sạc đang hoạt động (rỗng nếu không có)

public:
    /**
     * @brief Chức năng: Khởi tạo cổng sạc với thông số mặc định.
     *        Nhiệm vụ: Gán loại AC_STANDARD, công suất 22 kW, trạng thái AVAILABLE và giá 3500 VND/kWh.
     */
    ChargingPort();

    /**
     * @brief Chức năng: Khởi tạo cổng sạc với đầy đủ thông số cấu hình.
     *        Nhiệm vụ: Gán mã cổng, loại, công suất, đơn giá, trạng thái và mã phiên hiện tại.
     */
    ChargingPort(const string& id, PortType type, float pwr, float price,
                 PortStatus st = AVAILABLE, const string& sessId = "");

    /**
     * @brief Chức năng: Lấy mã cổng sạc.
     *        Nhiệm vụ: Trả về thuộc tính portId.
     */
    string getPortId() const;

    /**
     * @brief Chức năng: Lấy loại chuẩn sạc của cổng.
     *        Nhiệm vụ: Trả về enum PortType.
     */
    PortType getType() const;

    /**
     * @brief Chức năng: Lấy công suất sạc tối đa của cổng (kW).
     *        Nhiệm vụ: Trả về thuộc tính powerKW.
     */
    float getPowerKW() const;

    /**
     * @brief Chức năng: Lấy trạng thái hoạt động hiện tại của cổng.
     *        Nhiệm vụ: Trả về enum PortStatus.
     */
    PortStatus getStatus() const;

    /**
     * @brief Chức năng: Lấy đơn giá điện hiện hành tại cổng (VND/kWh).
     *        Nhiệm vụ: Trả về thuộc tính pricePerKWh.
     */
    float getPricePerKWh() const;

    /**
     * @brief Chức năng: Lấy mã phiên sạc đang gắn với cổng.
     *        Nhiệm vụ: Trả về thuộc tính currentSessionId.
     */
    string getCurrentSessionId() const;

    /**
     * @brief Chức năng: Thay đổi trạng thái cổng sạc.
     *        Nhiệm vụ: Chuyển giữa Trống, Đang sạc và Bảo trì.
     */
    void setStatus(PortStatus newStatus);

    /**
     * @brief Chức năng: Cập nhật đơn giá điện cho cổng sạc.
     *        Nhiệm vụ: Ghi nhận đơn giá mới pricePerKWh.
     */
    void setPricePerKWh(float newPrice);

    /**
     * @brief Chức năng: Gán hoặc xóa mã phiên sạc đang hoạt động trên cổng.
     *        Nhiệm vụ: Cập nhật currentSessionId khi bắt đầu hoặc kết thúc sạc.
     */
    void setCurrentSessionId(const string& sessId);

    /**
     * @brief Chức năng: Toán tử so sánh bằng hai cổng sạc.
     *        Nhiệm vụ: Trả về true nếu cùng portId.
     */
    bool operator==(const ChargingPort& other) const;

    /**
     * @brief Chức năng: Toán tử so sánh cổng sạc với chuỗi mã cổng.
     *        Nhiệm vụ: Hỗ trợ tìm và xóa cổng sạc trong danh sách cổng của trạm.
     */
    bool operator==(const string& pId) const;
};

// =====================================================================
// CÂY KẾ THỪA TRẠM DỊCH VỤ (STATION BASE -> CHARGING STATION / SWAP STATION)
// =====================================================================

/**
 * @class StationBase
 * @brief Chức năng: Lớp cơ sở trừu tượng cho mọi điểm dịch vụ năng lượng trong hệ thống.
 *        Nhiệm vụ: Quản lý thông tin chung (mã trạm, tên, địa chỉ, đồng hồ điện, tọa độ GPS)
 *        và định nghĩa giao diện đa hình dùng chung cho nghiệp vụ tính tiền, kiểm tra xe và bản đồ.
 */
class StationBase {
protected:
    string stationId;       // Mã trạm duy nhất (VD: ST01, SW01)
    string name;            // Tên trạm
    string address;         // Địa chỉ đặt trạm
    ElectricMeter meter;    // Đồng hồ đo tổng kWh của trạm
    double latitude;        // Vĩ độ GPS (WGS84)
    double longitude;       // Kinh độ GPS (WGS84)

public:
    /**
     * @brief Chức năng: Hàm khởi tạo mặc định trạm dịch vụ rỗng.
     *        Nhiệm vụ: Khởi gán chuỗi rỗng, đồng hồ điện 0 kWh và tọa độ (0, 0).
     */
    StationBase();

    /**
     * @brief Chức năng: Khởi tạo trạm dịch vụ với thông tin và tọa độ đầy đủ.
     *        Nhiệm vụ: Gán mã trạm, tên, địa chỉ, sản lượng đồng hồ điện và tọa độ GPS.
     */
    StationBase(const string& id, const string& n, const string& addr, float totalKWh = 0.0f,
                double lat = 0.0, double lon = 0.0);

    /**
     * @brief Chức năng: Hàm hủy ảo cho lớp cơ sở StationBase.
     *        Nhiệm vụ: Đảm bảo hủy an toàn khi quản lý đa hình qua con trỏ/tham chiếu StationBase.
     */
    virtual ~StationBase() = default;

    /**
     * @brief Chức năng: Lấy mã trạm.
     *        Nhiệm vụ: Trả về thuộc tính stationId.
     */
    string getStationId() const;

    /**
     * @brief Chức năng: Lấy tên trạm.
     *        Nhiệm vụ: Trả về thuộc tính name.
     */
    string getName() const;

    /**
     * @brief Chức năng: Lấy địa chỉ trạm.
     *        Nhiệm vụ: Trả về thuộc tính address.
     */
    string getAddress() const;

    /**
     * @brief Chức năng: Lấy tổng sản lượng điện đã cấp của trạm (kWh).
     *        Nhiệm vụ: Đọc chỉ số từ đối tượng thành phần ElectricMeter.
     */
    float getTotalKWh() const;

    /**
     * @brief Chức năng: Lấy vĩ độ GPS của trạm.
     *        Nhiệm vụ: Trả về giá trị latitude.
     */
    double getLatitude() const;

    /**
     * @brief Chức năng: Lấy kinh độ GPS của trạm.
     *        Nhiệm vụ: Trả về giá trị longitude.
     */
    double getLongitude() const;

    /**
     * @brief Chức năng: Kiểm tra trạm đã được gán tọa độ GPS hay chưa.
     *        Nhiệm vụ: Trả về true nếu latitude hoặc longitude khác 0.0.
     */
    bool hasCoordinates() const;

    /**
     * @brief Chức năng: Cập nhật tên trạm.
     *        Nhiệm vụ: Ghi nhận tên mới cho trạm.
     */
    void setName(const string& n);

    /**
     * @brief Chức năng: Cập nhật địa chỉ trạm.
     *        Nhiệm vụ: Ghi nhận địa chỉ mới cho trạm.
     */
    void setAddress(const string& addr);

    /**
     * @brief Chức năng: Đặt lại tổng chỉ số đồng hồ điện của trạm.
     *        Nhiệm vụ: Chuyển tiếp vào ElectricMeter::setTotalKWh.
     */
    void setTotalKWh(float kwh);

    /**
     * @brief Chức năng: Cộng thêm điện năng tiêu thụ vào đồng hồ điện của trạm.
     *        Nhiệm vụ: Chuyển tiếp vào ElectricMeter::addKWh sau mỗi phiên sạc/đổi pin.
     */
    void addMeterKWh(float kwh);

    /**
     * @brief Chức năng: Cập nhật tọa độ GPS của trạm trên bản đồ.
     *        Nhiệm vụ: Lưu cặp (lat, lon) vào latitude và longitude.
     */
    void setCoordinates(double lat, double lon);

    /**
     * @brief Chức năng: So sánh bằng hai trạm theo mã stationId.
     *        Nhiệm vụ: Phục vụ kiểm tra trùng lặp trạm.
     */
    bool operator==(const StationBase& other) const;

    /**
     * @brief Chức năng: So sánh trạm với một chuỗi mã trạm.
     *        Nhiệm vụ: Hỗ trợ tìm kiếm nhanh trạm theo stationId.
     */
    bool operator==(const string& stId) const;

    /**
     * @brief Chức năng: Lấy tên phân loại trạm dịch vụ (thuần ảo).
     *        Nhiệm vụ: Phân biệt Trạm Sạc Điện và Tủ Đổi Pin Xe Máy.
     */
    virtual string getStationCategory() const = 0;

    /**
     * @brief Chức năng: Kiểm tra trạm có phục vụ loại phương tiện v không (thuần ảo).
     *        Nhiệm vụ: Thực thi quy tắc tương thích đa hình giữa trạm và xe.
     */
    virtual bool isVehicleSupported(const Vehicle& v) const = 0;

    /**
     * @brief Chức năng: Tính chi phí dịch vụ cho một giao dịch (thuần ảo).
     *        Nhiệm vụ: Tính theo kWh * đơn giá (Trạm sạc) hoặc phí cố định (Tủ đổi pin).
     */
    virtual float calculateServiceCost(float energyKWh, float unitPrice) const = 0;

    /**
     * @brief Chức năng: Xác định đối tượng có phải tủ đổi pin hay không.
     *        Nhiệm vụ: Mặc định trả về false; SwapStation ghi đè trả về true.
     */
    virtual bool isSwapStation() const { return false; }

    /**
     * @brief Chức năng: Đếm số đơn vị sẵn sàng phục vụ (cổng trống hoặc pin đầy).
     *        Nhiệm vụ: Cung cấp thống kê đa hình cho màn hình Bản đồ và Tổng quan.
     */
    virtual int getAvailableUnits() const = 0;

    /**
     * @brief Chức năng: Lấy tổng số đơn vị của trạm (tổng cổng sạc hoặc tổng ngăn pin).
     *        Nhiệm vụ: Cung cấp mẫu số thống kê đa hình cho giao diện.
     */
    virtual int getTotalUnits() const = 0;

    /**
     * @brief Chức năng: Trả về mã trạng thái màu ghim trên bản đồ (0: trống, 1: bận, 2: bảo trì, 3: đổi pin).
     *        Nhiệm vụ: Giúp tầng giao diện tô màu marker thống nhất mà không cần ép kiểu.
     */
    virtual int getMapStatusCode() const = 0;

    /**
     * @brief Chức năng: Tạo chuỗi tóm tắt trạng thái trạm hiển thị trên danh sách bản đồ.
     *        Nhiệm vụ: Định dạng số cổng trống hoặc số pin đầy theo từng loại trạm.
     */
    virtual string getMapStatusSummary() const = 0;
};

/**
 * @class ChargingStation
 * @brief Chức năng: Thực thể Trạm sạc điện kế thừa từ StationBase.
 *        Nhiệm vụ: Quản lý danh sách các cổng sạc ChargingPort, phục vụ cả ô tô điện
 *        và xe máy điện, đồng thời tính chi phí theo điện năng tiêu thụ (kWh * đơn giá).
 */
class ChargingStation : public StationBase {
private:
    MyVector<ChargingPort> ports;   // Danh sách cổng sạc thuộc trạm

public:
    /**
     * @brief Chức năng: Khởi tạo trạm sạc điện mặc định.
     *        Nhiệm vụ: Gọi hàm dựng StationBase mặc định với danh sách cổng rỗng.
     */
    ChargingStation();

    /**
     * @brief Chức năng: Khởi tạo trạm sạc điện với đầy đủ thông tin và tọa độ.
     *        Nhiệm vụ: Chuyển tham số về lớp cơ sở StationBase.
     */
    ChargingStation(const string& id, const string& n, const string& addr, float totalKWh = 0.0f,
                    double lat = 0.0, double lon = 0.0);

    /**
     * @brief Chức năng: Lấy danh sách cổng sạc của trạm (chỉ đọc).
     *        Nhiệm vụ: Cho phép duyệt và xuất dữ liệu cổng sạc ra CSV hoặc giao diện.
     */
    const MyVector<ChargingPort>& getPorts() const;

    /**
     * @brief Chức năng: Lấy danh sách cổng sạc của trạm (có thể ghi).
     *        Nhiệm vụ: Cho phép cập nhật trực tiếp trạng thái hoặc thông tin các cổng sạc.
     */
    MyVector<ChargingPort>& getPorts();

    /**
     * @brief Chức năng: Thêm một cổng sạc mới vào trạm.
     *        Nhiệm vụ: Đưa đối tượng ChargingPort vào cuối mảng ports.
     */
    void addPort(const ChargingPort& port);

    /**
     * @brief Chức năng: Xóa một cổng sạc khỏi trạm theo mã portId.
     *        Nhiệm vụ: Tìm và xóa cổng khớp portId, trả về true nếu xóa thành công.
     */
    bool removePort(const string& portId);

    /**
     * @brief Chức năng: Tìm kiếm cổng sạc trong trạm theo mã portId.
     *        Nhiệm vụ: Trả về con trỏ tới ChargingPort tương ứng hoặc nullptr nếu không thấy.
     */
    ChargingPort* getPortById(const string& portId);

    /**
     * @brief Chức năng: Lấy tên loại trạm sạc điện.
     *        Nhiệm vụ: Trả về chuỗi "Trạm Sạc Điện".
     */
    virtual string getStationCategory() const override;

    /**
     * @brief Chức năng: Kiểm tra phương tiện v có thể sạc tại trạm này không.
     *        Nhiệm vụ: Trả về kết quả từ v.canChargeAtStation().
     */
    virtual bool isVehicleSupported(const Vehicle& v) const override;

    /**
     * @brief Chức năng: Tính chi phí cho một phiên sạc điện.
     *        Nhiệm vụ: Trả về tích energyKWh * unitPrice.
     */
    virtual float calculateServiceCost(float energyKWh, float unitPrice) const override;

    /**
     * @brief Chức năng: Đếm số cổng sạc đang ở trạng thái trống (AVAILABLE).
     *        Nhiệm vụ: Duyệt danh sách ports và cộng dồn số cổng khả dụng.
     */
    virtual int getAvailableUnits() const override;

    /**
     * @brief Chức năng: Lấy tổng số cổng sạc của trạm.
     *        Nhiệm vụ: Trả về ports.size().
     */
    virtual int getTotalUnits() const override;

    /**
     * @brief Chức năng: Xác định mã màu trạng thái của trạm sạc trên bản đồ.
     *        Nhiệm vụ: Trả về 0 nếu có cổng trống, 1 nếu đang bận toàn bộ, 2 nếu bảo trì/chưa có cổng.
     */
    virtual int getMapStatusCode() const override;

    /**
     * @brief Chức năng: Tạo chuỗi tóm tắt số cổng trống trên tổng số cổng.
     *        Nhiệm vụ: Định dạng "[ID] X/Y cổng trống" để hiển thị trên thẻ bản đồ.
     */
    virtual string getMapStatusSummary() const override;

    /**
     * @brief Chức năng: Nạp chồng toán tử xuất luồng << cho ChargingStation.
     *        Nhiệm vụ: In thông tin mã trạm, tên, địa chỉ, số cổng và chỉ số đồng hồ điện.
     */
    friend ostream& operator<<(ostream& os, const ChargingStation& st);
};

/**
 * @class SwapStation
 * @brief Chức năng: Thực thể Tủ đổi pin nhanh dành riêng cho xe máy điện kế thừa từ StationBase.
 *        Nhiệm vụ: Quản lý số ngăn pin, số pin đầy sẵn sàng, phí đổi pin cố định mỗi lần
 *        và thao tác tiêu thụ/nạp đầy pin của tủ.
 */
class SwapStation : public StationBase {
private:
    int totalSlots;             // Tổng số ngăn chứa pin của tủ
    int availableBatteries;     // Số viên pin đầy sẵn sàng đổi
    float swapFee;              // Phí đổi pin cố định mỗi lượt (VND)

public:
    /**
     * @brief Chức năng: Khởi tạo tủ đổi pin với cấu hình mặc định.
     *        Nhiệm vụ: Đặt 10 ngăn, 8 pin sẵn sàng và phí đổi 25.000 VND.
     */
    SwapStation();

    /**
     * @brief Chức năng: Khởi tạo tủ đổi pin với đầy đủ thông tin và tọa độ.
     *        Nhiệm vụ: Ràng buộc slots > 0, 0 <= avail <= slots và swapFee > 0.
     */
    SwapStation(const string& id, const string& n, const string& addr,
                int slots = 10, int avail = 8, float fee = 25000.0f, float totalKWh = 0.0f,
                double lat = 0.0, double lon = 0.0);

    /**
     * @brief Chức năng: Lấy tổng số ngăn chứa pin của tủ.
     *        Nhiệm vụ: Trả về thuộc tính totalSlots.
     */
    int getTotalSlots() const;

    /**
     * @brief Chức năng: Lấy số lượng pin đầy hiện có trong tủ.
     *        Nhiệm vụ: Trả về thuộc tính availableBatteries.
     */
    int getAvailableBatteries() const;

    /**
     * @brief Chức năng: Lấy đơn giá phí đổi pin mỗi lần (VND).
     *        Nhiệm vụ: Trả về thuộc tính swapFee.
     */
    float getSwapFee() const;

    /**
     * @brief Chức năng: Cập nhật tổng số ngăn chứa pin của tủ.
     *        Nhiệm vụ: Ghi nhận slots > 0 và tự động giới hạn availableBatteries <= totalSlots.
     */
    void setTotalSlots(int slots);

    /**
     * @brief Chức năng: Thiết lập số pin đầy hiện có trong tủ.
     *        Nhiệm vụ: Kẹp giá trị avail vào đoạn [0, totalSlots].
     */
    void setAvailableBatteries(int avail);

    /**
     * @brief Chức năng: Cập nhật phí đổi pin mỗi lần.
     *        Nhiệm vụ: Gán giá trị mới nếu fee > 0.
     */
    void setSwapFee(float fee);

    /**
     * @brief Chức năng: Xuất một viên pin đầy khỏi tủ khi khách đổi pin.
     *        Nhiệm vụ: Giảm availableBatteries đi 1 và trả về true nếu còn pin, ngược lại false.
     */
    bool consumeOneBattery();

    /**
     * @brief Chức năng: Nạp đầy lại toàn bộ các ngăn pin của tủ.
     *        Nhiệm vụ: Đặt availableBatteries bằng totalSlots.
     */
    void restockAllBatteries();

    /**
     * @brief Chức năng: Lấy tên phân loại tủ đổi pin.
     *        Nhiệm vụ: Trả về chuỗi "Tủ Đổi Pin Xe Máy".
     */
    virtual string getStationCategory() const override;

    /**
     * @brief Chức năng: Kiểm tra phương tiện v có thể đổi pin tại tủ này không.
     *        Nhiệm vụ: Trả về kết quả từ v.canSwapBattery() (chỉ true với xe máy điện).
     */
    virtual bool isVehicleSupported(const Vehicle& v) const override;

    /**
     * @brief Chức năng: Tính chi phí dịch vụ đổi pin.
     *        Nhiệm vụ: Trả về mức phí cố định theo lượt (ưu tiên unitPrice nếu > 0, ngược lại swapFee).
     */
    virtual float calculateServiceCost(float energyKWh, float unitPrice) const override;

    /**
     * @brief Chức năng: Xác nhận đối tượng thuộc loại Tủ đổi pin.
     *        Nhiệm vụ: Ghi đè trả về true cho các xử lý đa hình trên bản đồ.
     */
    virtual bool isSwapStation() const override;

    /**
     * @brief Chức năng: Lấy số đơn vị khả dụng (pin đầy).
     *        Nhiệm vụ: Trả về availableBatteries.
     */
    virtual int getAvailableUnits() const override;

    /**
     * @brief Chức năng: Lấy tổng số đơn vị của tủ (tổng ngăn).
     *        Nhiệm vụ: Trả về totalSlots.
     */
    virtual int getTotalUnits() const override;

    /**
     * @brief Chức năng: Trả về mã màu ghim dành riêng cho tủ đổi pin trên bản đồ.
     *        Nhiệm vụ: Luôn trả về mã 3.
     */
    virtual int getMapStatusCode() const override;

    /**
     * @brief Chức năng: Tạo chuỗi tóm tắt trạng thái tủ đổi pin trên bản đồ.
     *        Nhiệm vụ: Định dạng "Tủ đổi pin • X/Y pin đầy".
     */
    virtual string getMapStatusSummary() const override;

    /**
     * @brief Chức năng: Nạp chồng toán tử xuất luồng << cho SwapStation.
     *        Nhiệm vụ: In thông tin mã tủ, tên, địa chỉ, số pin đầy và phí đổi.
     */
    friend ostream& operator<<(ostream& os, const SwapStation& sw);
};

// =====================================================================
// LỚP PHIÊN SẠC / ĐỔI PIN (CHARGING SESSION)
// =====================================================================

/**
 * @class ChargingSession
 * @brief Chức năng: Biểu diễn một phiên giao dịch sạc điện hoặc đổi pin của khách hàng.
 *        Nhiệm vụ: Ghi nhận khóa liên kết (khách hàng, trạm, cổng), mốc thời gian bắt đầu/kết thúc,
 *        điện năng tiêu thụ, tổng chi phí và trạng thái đang hoạt động.
 */
class ChargingSession {
private:
    string sessionId;       // Mã phiên duy nhất (Khóa chính)
    string customerId;      // Mã khách hàng thực hiện (Khóa ngoại)
    string stationId;       // Mã trạm sạc hoặc tủ đổi pin (Khóa ngoại)
    string portId;          // Mã cổng sạc hoặc "SWAP" nếu đổi pin
    long long startTime;    // Thời điểm bắt đầu (Unix timestamp)
    long long endTime;      // Thời điểm kết thúc (Unix timestamp)
    float energyKWh;        // Điện năng đã nạp trong phiên (kWh)
    float cost;             // Tổng chi phí của phiên (VND)
    bool isActive;          // true nếu đang sạc, false nếu đã hoàn tất

public:
    /**
     * @brief Chức năng: Khởi tạo phiên sạc mặc định rỗng.
     *        Nhiệm vụ: Đặt toàn bộ chỉ số về 0 và isActive = false.
     */
    ChargingSession();

    /**
     * @brief Chức năng: Khởi tạo phiên sạc mới bắt đầu hoạt động.
     *        Nhiệm vụ: Gán các khóa liên kết, thời gian bắt đầu và đánh dấu isActive = true.
     */
    ChargingSession(const string& sId, const string& cId, const string& stId,
                    const string& pId, long long start);

    /**
     * @brief Chức năng: Lấy mã phiên sạc.
     *        Nhiệm vụ: Trả về sessionId.
     */
    string getSessionId() const;

    /**
     * @brief Chức năng: Lấy mã khách hàng của phiên.
     *        Nhiệm vụ: Trả về customerId.
     */
    string getCustomerId() const;

    /**
     * @brief Chức năng: Lấy mã trạm thực hiện phiên.
     *        Nhiệm vụ: Trả về stationId.
     */
    string getStationId() const;

    /**
     * @brief Chức năng: Lấy mã cổng sạc hoặc "SWAP".
     *        Nhiệm vụ: Trả về portId.
     */
    string getPortId() const;

    /**
     * @brief Chức năng: Lấy mốc thời gian bắt đầu phiên.
     *        Nhiệm vụ: Trả về startTime (Unix timestamp).
     */
    long long getStartTime() const;

    /**
     * @brief Chức năng: Lấy mốc thời gian kết thúc phiên.
     *        Nhiệm vụ: Trả về endTime (Unix timestamp).
     */
    long long getEndTime() const;

    /**
     * @brief Chức năng: Lấy lượng điện năng tiêu thụ của phiên (kWh).
     *        Nhiệm vụ: Trả về energyKWh.
     */
    float getEnergyKWh() const;

    /**
     * @brief Chức năng: Lấy tổng chi phí của phiên (VND).
     *        Nhiệm vụ: Trả về cost.
     */
    float getCost() const;

    /**
     * @brief Chức năng: Kiểm tra phiên sạc có đang hoạt động hay không.
     *        Nhiệm vụ: Trả về isActive.
     */
    bool getIsActive() const;

    /**
     * @brief Chức năng: Thiết lập thời gian kết thúc phiên (phục vụ nạp CSV).
     *        Nhiệm vụ: Cập nhật thuộc tính endTime.
     */
    void setEndTime(long long endT);

    /**
     * @brief Chức năng: Thiết lập điện năng tiêu thụ (phục vụ nạp CSV).
     *        Nhiệm vụ: Cập nhật thuộc tính energyKWh.
     */
    void setEnergyKWh(float energy);

    /**
     * @brief Chức năng: Thiết lập chi phí phiên (phục vụ nạp CSV).
     *        Nhiệm vụ: Cập nhật thuộc tính cost.
     */
    void setCost(float c);

    /**
     * @brief Chức năng: Thiết lập trạng thái hoạt động của phiên (phục vụ nạp CSV).
     *        Nhiệm vụ: Cập nhật thuộc tính isActive.
     */
    void setIsActive(bool active);

    /**
     * @brief Chức năng: Chốt kết thúc một phiên sạc đang diễn ra.
     *        Nhiệm vụ: Lưu đồng thời endTime, energyKWh, cost và chuyển isActive sang false.
     */
    void endSession(long long endT, float energy, float totalCost);

    /**
     * @brief Chức năng: Toán tử so sánh bằng hai phiên sạc.
     *        Nhiệm vụ: Trả về true nếu cùng sessionId.
     */
    bool operator==(const ChargingSession& other) const;
};

// =====================================================================
// LỚP HÓA ĐƠN THANH TOÁN (INVOICE)
// =====================================================================

/**
 * @class Invoice
 * @brief Chức năng: Biểu diễn biên lai/hóa đơn thanh toán sau mỗi phiên sạc hoặc đổi pin.
 *        Nhiệm vụ: Lưu trữ thông tin thanh toán (mã hóa đơn, mã phiên, mã khách hàng, số tiền,
 *        thời điểm lập) và nạp chồng các toán tử so sánh phục vụ sắp xếp hiển thị.
 */
class Invoice {
private:
    string invoiceId;   // Mã hóa đơn duy nhất (Khóa chính)
    string sessionId;   // Mã phiên sạc tương ứng (Khóa ngoại)
    string customerId;  // Mã khách hàng thanh toán (Khóa ngoại)
    float totalAmount;  // Tổng số tiền thanh toán (VND)
    long long date;     // Thời điểm lập hóa đơn (Unix timestamp)

public:
    /**
     * @brief Chức năng: Khởi tạo hóa đơn mặc định rỗng.
     *        Nhiệm vụ: Đặt toàn bộ trường văn bản rỗng và số tiền/ngày lập về 0.
     */
    Invoice();

    /**
     * @brief Chức năng: Khởi tạo hóa đơn với đầy đủ dữ liệu thanh toán.
     *        Nhiệm vụ: Gán mã hóa đơn, mã phiên, mã khách hàng, tổng tiền và mốc thời gian lập.
     */
    Invoice(const string& id, const string& sId, const string& cId, float amount, long long d);

    /**
     * @brief Chức năng: Lấy mã hóa đơn.
     *        Nhiệm vụ: Trả về invoiceId.
     */
    string getInvoiceId() const;

    /**
     * @brief Chức năng: Lấy mã phiên sạc gắn với hóa đơn.
     *        Nhiệm vụ: Trả về sessionId.
     */
    string getSessionId() const;

    /**
     * @brief Chức năng: Lấy mã khách hàng thanh toán hóa đơn.
     *        Nhiệm vụ: Trả về customerId.
     */
    string getCustomerId() const;

    /**
     * @brief Chức năng: Lấy tổng số tiền trên hóa đơn (VND).
     *        Nhiệm vụ: Trả về totalAmount.
     */
    float getTotalAmount() const;

    /**
     * @brief Chức năng: Lấy thời điểm lập hóa đơn.
     *        Nhiệm vụ: Trả về date (Unix timestamp).
     */
    long long getDate() const;

    /**
     * @brief Chức năng: Toán tử so sánh bằng hai hóa đơn theo mã invoiceId.
     *        Nhiệm vụ: Hỗ trợ nhận diện trùng lặp hóa đơn.
     */
    bool operator==(const Invoice& other) const;

    /**
     * @brief Chức năng: Toán tử so sánh hóa đơn với chuỗi mã hóa đơn.
     *        Nhiệm vụ: Hỗ trợ tìm kiếm hóa đơn theo mã định danh.
     */
    bool operator==(const string& invId) const;

    /**
     * @brief Chức năng: Toán tử so sánh nhỏ hơn giữa hai hóa đơn.
     *        Nhiệm vụ: So sánh theo totalAmount (nếu bằng nhau thì so sánh theo thời gian date).
     */
    bool operator<(const Invoice& other) const;

    /**
     * @brief Chức năng: Toán tử so sánh lớn hơn giữa hai hóa đơn.
     *        Nhiệm vụ: So sánh theo totalAmount (nếu bằng nhau thì so sánh theo thời gian date).
     */
    bool operator>(const Invoice& other) const;

    /**
     * @brief Chức năng: Nạp chồng toán tử xuất luồng << cho đối tượng Invoice.
     *        Nhiệm vụ: In tóm tắt mã hóa đơn, mã phiên, khách hàng, tổng tiền và thời gian lập.
     */
    friend ostream& operator<<(ostream& os, const Invoice& inv);
};
