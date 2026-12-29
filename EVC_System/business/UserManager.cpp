#include "UserManager.h"
#include "CsvStorage.h"
#include <iostream>

using namespace std;

// =====================================================================
// CÀI ĐẶT LỚP USER MANAGER (TẦNG NGHIỆP VỤ NGƯỜI DÙNG)
// =====================================================================

/**
 * @brief Chức năng: Khởi tạo UserManager ở trạng thái chưa đăng nhập.
 *        Nhiệm vụ: Đặt loggedInUser về nullptr.
 */
UserManager::UserManager() : loggedInUser(nullptr) {}

/**
 * @brief Chức năng: Xây dựng lại chỉ mục bảng băm username cho danh sách khách hàng.
 *        Nhiệm vụ: Duyệt toàn bộ customerStore và ánh xạ username -> chỉ số trong mảng.
 */
void UserManager::rebuildCustomerUserIndex() {
    customerUserIndex.clear();
    const MyVector<Customer>& list = customerStore.raw();
    for (size_t i = 0; i < list.size(); ++i) {
        customerUserIndex.put(list[i].getUsername(), i);
    }
}

/**
 * @brief Chức năng: Xây dựng lại chỉ mục bảng băm username cho danh sách quản trị viên.
 *        Nhiệm vụ: Duyệt toàn bộ adminStore và ánh xạ username -> chỉ số trong mảng.
 */
void UserManager::rebuildAdminUserIndex() {
    adminUserIndex.clear();
    const MyVector<Admin>& list = adminStore.raw();
    for (size_t i = 0; i < list.size(); ++i) {
        adminUserIndex.put(list[i].getUsername(), i);
    }
}

/**
 * @brief Chức năng: Khôi phục con trỏ người dùng đang đăng nhập sau khi thay đổi mảng động.
 *        Nhiệm vụ: Tìm lại địa chỉ bộ nhớ mới của loggedInId theo đúng vai trò ROLE_ADMIN/ROLE_CUSTOMER.
 */
void UserManager::refreshLoggedInPointer(const string& loggedInId, UserRole role) {
    if (loggedInId.empty()) return;
    if (role == ROLE_ADMIN) {
        loggedInUser = adminStore.findById(loggedInId);
    } else {
        loggedInUser = customerStore.findById(loggedInId);
    }
}

/**
 * @brief Chức năng: Nạp dữ liệu Admin và Customer từ tệp CSV qua tầng dữ liệu.
 *        Nhiệm vụ: Xóa dữ liệu cũ trong RAM, gọi CsvStorage::loadUsers và lập chỉ mục tra cứu O(1).
 */
void UserManager::loadData() {
    adminStore.clear();
    customerStore.clear();
    customerUserIndex.clear();
    adminUserIndex.clear();

    MyVector<Admin> loadedAdmins;
    if (CsvStorage::loadUsers(loadedAdmins, customerStore.raw())) {
        for (size_t i = 0; i < loadedAdmins.size(); ++i) {
            addAdmin(loadedAdmins[i]);
        }
        customerStore.rebuildIndex();
        rebuildCustomerUserIndex();
    } else {
        cerr << "[UserManager] Không thể đọc dữ liệu người dùng từ CSV: "
             << CsvStorage::getLastError() << endl;
    }
}

/**
 * @brief Chức năng: Lưu dữ liệu Admin và Customer xuống tệp CSV.
 *        Nhiệm vụ: Ủy quyền cho CsvStorage::saveUsers ghi xuống Data/admins.csv và Data/customers.csv.
 */
void UserManager::saveData() {
    if (!CsvStorage::saveUsers(adminStore.raw(), customerStore.raw())) {
        cerr << "[UserManager] Không thể lưu dữ liệu người dùng xuống CSV: "
             << CsvStorage::getLastError() << endl;
    }
}

/**
 * @brief Chức năng: Kiểm tra mã Admin có tồn tại trong hệ thống hay không.
 *        Nhiệm vụ: Tra cứu O(1) qua adminStore.contains(id).
 */
bool UserManager::adminIdExists(const string& id) const {
    return adminStore.contains(id);
}

/**
 * @brief Chức năng: Thêm một tài khoản Admin mới.
 *        Nhiệm vụ: Chặn ID rỗng hoặc trùng ID/username, thêm vào kho và bảo toàn con trỏ đăng nhập.
 */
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

/**
 * @brief Chức năng: Thực hiện đăng nhập hệ thống bằng tên đăng nhập và mật khẩu.
 *        Nhiệm vụ: Tra cứu O(1) lần lượt trên nhóm Admin và nhóm Customer, đối chiếu mật khẩu và lưu phiên đăng nhập.
 */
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

/**
 * @brief Chức năng: Đăng xuất tài khoản hiện tại.
 *        Nhiệm vụ: Gán loggedInUser = nullptr.
 */
void UserManager::logout() {
    loggedInUser = nullptr;
}

/**
 * @brief Chức năng: Lấy con trỏ tới tài khoản đang đăng nhập.
 *        Nhiệm vụ: Trả về loggedInUser.
 */
User* UserManager::getLoggedInUser() {
    return loggedInUser;
}

/**
 * @brief Chức năng: Lấy danh sách toàn bộ khách hàng.
 *        Nhiệm vụ: Trả về tham chiếu tới mảng lưu trữ Customer.
 */
MyVector<Customer>& UserManager::getCustomers() {
    return customerStore.raw();
}

/**
 * @brief Chức năng: Lấy danh sách toàn bộ quản trị viên (chỉ đọc).
 *        Nhiệm vụ: Trả về tham chiếu hằng tới mảng lưu trữ Admin.
 */
const MyVector<Admin>& UserManager::getAdmins() const {
    return adminStore.raw();
}

/**
 * @brief Chức năng: Tìm kiếm khách hàng theo mã ID trong O(1).
 *        Nhiệm vụ: Trả về con trỏ Customer* tương ứng hoặc nullptr.
 */
Customer* UserManager::getCustomerById(const string& id) {
    return customerStore.findById(id);
}

/**
 * @brief Chức năng: Thêm một khách hàng mới vào hệ thống.
 *        Nhiệm vụ: Lưu vào customerStore, cập nhật customerUserIndex và khôi phục con trỏ đăng nhập nếu cần.
 */
void UserManager::addCustomer(const Customer& c) {
    string loggedInId = (loggedInUser && loggedInUser->getRole() == ROLE_CUSTOMER) ? loggedInUser->getId() : "";
    customerStore.add(c);
    customerUserIndex.put(c.getUsername(), customerStore.size() - 1);
    refreshLoggedInPointer(loggedInId, ROLE_CUSTOMER);
}

/**
 * @brief Chức năng: Cập nhật thông tin hồ sơ cá nhân, xe điện và mật khẩu của khách hàng.
 *        Nhiệm vụ: Tìm khách hàng theo id, thay đổi loại xe (nếu chỉ định), cập nhật thuộc tính và trả về true.
 */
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

/**
 * @brief Chức năng: Xóa khách hàng khỏi hệ thống theo mã ID.
 *        Nhiệm vụ: Xóa khỏi kho, tái lập bảng băm username và đồng bộ con trỏ đăng nhập.
 */
bool UserManager::deleteCustomer(const string& id) {
    string loggedInId = (loggedInUser && loggedInUser->getRole() == ROLE_CUSTOMER) ? loggedInUser->getId() : "";
    if (!customerStore.removeById(id)) return false;
    rebuildCustomerUserIndex();
    refreshLoggedInPointer(loggedInId, ROLE_CUSTOMER);
    return true;
}

/**
 * @brief Chức năng: Kiểm tra tên đăng nhập có bị trùng hay không.
 *        Nhiệm vụ: Tra cứu O(1) trên cả hai bảng băm adminUserIndex và customerUserIndex.
 */
bool UserManager::usernameExists(const string& username) {
    return adminUserIndex.contains(username) || customerUserIndex.contains(username);
}

/**
 * @brief Chức năng: Tạo mã khách hàng mới kế tiếp theo chuẩn Cxx.
 *        Nhiệm vụ: Gọi customerStore.generateNextId("C").
 */
string UserManager::generateNextCustomerId() {
    return customerStore.generateNextId("C");
}

/**
 * @brief Chức năng: Nạp tiền vào ví điện tử cho một khách hàng.
 *        Nhiệm vụ: Kiểm tra tồn tại khách hàng và số tiền > 0, sau đó cộng vào số dư ví.
 */
bool UserManager::topupCustomerBalance(const string& customerId, float amount) {
    Customer* c = customerStore.findById(customerId);
    if (!c || amount <= 0.0f) return false;
    c->addBalance(amount);
    return true;
}

/**
 * @brief Chức năng: Sắp xếp danh sách khách hàng theo số dư ví tăng/giảm dần.
 *        Nhiệm vụ: Chạy MergeSort/InsertionSort O(n log n), tái lập chỉ mục và cập nhật con trỏ đăng nhập.
 */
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
