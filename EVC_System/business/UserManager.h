#pragma once
#include "Models.h"
#include <string>

using namespace std;

// =====================================================================
// TẦNG NGHIỆP VỤ (BUSINESS LOGIC LAYER) - QUẢN LÝ NGƯỜI DÙNG (USER MANAGER)
// =====================================================================

/**
 * @struct UserIdKey
 * @brief Chức năng: Functor trích xuất khóa chính mã người dùng cho IndexedStore.
 *        Nhiệm vụ: Trả về chuỗi u.getId() để lập chỉ mục bảng băm O(1).
 */
struct UserIdKey {
    /**
     * @brief Chức năng: Toán tử gọi hàm lấy khóa chính của đối tượng User.
     *        Nhiệm vụ: Trả về id của Admin hoặc Customer.
     */
    string operator()(const User& u) const { return u.getId(); }
};

/**
 * @class UserManager
 * @brief Chức năng: Lớp nghiệp vụ quản lý toàn bộ tài khoản Quản trị viên và Khách hàng.
 *        Nhiệm vụ: Xử lý đăng nhập/đăng xuất O(1) qua bảng băm username, thực hiện CRUD
 *        khách hàng, nạp tiền vào ví điện tử, sắp xếp theo số dư và giao tiếp tầng dữ liệu CSV.
 */
class UserManager {
private:
    IndexedStore<Admin, UserIdKey> adminStore;       // Danh sách Admin + chỉ mục ID O(1)
    IndexedStore<Customer, UserIdKey> customerStore; // Danh sách Customer + chỉ mục ID O(1)
    MyHashMap<size_t> customerUserIndex;             // Bảng băm username -> chỉ số Customer O(1)
    MyHashMap<size_t> adminUserIndex;                // Bảng băm username -> chỉ số Admin O(1)
    User* loggedInUser;                              // Con trỏ đa hình tới tài khoản đang đăng nhập

    /**
     * @brief Chức năng: Xây dựng lại bảng băm username -> chỉ số cho danh sách khách hàng.
     *        Nhiệm vụ: Đảm bảo chỉ mục đăng nhập chính xác sau khi nạp, xóa hoặc sắp xếp khách hàng.
     */
    void rebuildCustomerUserIndex();

    /**
     * @brief Chức năng: Xây dựng lại bảng băm username -> chỉ số cho danh sách quản trị viên.
     *        Nhiệm vụ: Đồng bộ chỉ mục đăng nhập của Admin sau khi thay đổi danh sách.
     */
    void rebuildAdminUserIndex();

    /**
     * @brief Chức năng: Cập nhật lại con trỏ loggedInUser sau khi mảng động có thể cấp phát lại.
     *        Nhiệm vụ: Tránh con trỏ treo (dangling pointer) khi thêm, xóa hoặc sắp xếp người dùng.
     */
    void refreshLoggedInPointer(const string& loggedInId, UserRole role);

public:
    /**
     * @brief Chức năng: Khởi tạo UserManager ở trạng thái chưa có ai đăng nhập.
     *        Nhiệm vụ: Gán loggedInUser = nullptr.
     */
    UserManager();

    /**
     * @brief Chức năng: Nạp toàn bộ danh sách Admin và Customer từ tầng dữ liệu CSV.
     *        Nhiệm vụ: Gọi CsvStorage::loadUsers, xây dựng các chỉ mục bảng băm O(1).
     */
    void loadData();

    /**
     * @brief Chức năng: Lưu toàn bộ danh sách Admin và Customer xuống tệp CSV.
     *        Nhiệm vụ: Gọi CsvStorage::saveUsers để ghi nhận trạng thái mới nhất.
     */
    void saveData();

    /**
     * @brief Chức năng: Xác thực thông tin đăng nhập của Admin hoặc Customer.
     *        Nhiệm vụ: Tra cứu username trong O(1), kiểm tra mật khẩu và gán loggedInUser nếu hợp lệ.
     */
    bool login(const string& username, const string& password);

    /**
     * @brief Chức năng: Đăng xuất người dùng hiện tại khỏi phiên làm việc.
     *        Nhiệm vụ: Đặt lại con trỏ loggedInUser về nullptr.
     */
    void logout();

    /**
     * @brief Chức năng: Lấy con trỏ đa hình tới người dùng đang đăng nhập.
     *        Nhiệm vụ: Trả về loggedInUser (hoặc nullptr nếu chưa đăng nhập).
     */
    User* getLoggedInUser();

    /**
     * @brief Chức năng: Lấy danh sách khách hàng hiện có trong hệ thống.
     *        Nhiệm vụ: Trả về tham chiếu tới mảng MyVector<Customer> nội bộ.
     */
    MyVector<Customer>& getCustomers();

    /**
     * @brief Chức năng: Lấy danh sách quản trị viên (chỉ đọc).
     *        Nhiệm vụ: Trả về tham chiếu hằng tới mảng MyVector<Admin> phục vụ lưu trữ.
     */
    const MyVector<Admin>& getAdmins() const;

    /**
     * @brief Chức năng: Tìm kiếm khách hàng theo mã định danh ID trong O(1).
     *        Nhiệm vụ: Tra cứu qua customerStore.findById và trả về con trỏ Customer*.
     */
    Customer* getCustomerById(const string& id);

    /**
     * @brief Chức năng: Thêm một tài khoản quản trị viên mới.
     *        Nhiệm vụ: Kiểm tra không rỗng, không trùng ID/username trong O(1) trước khi thêm vào kho.
     */
    bool addAdmin(const Admin& a);

    /**
     * @brief Chức năng: Kiểm tra mã quản trị viên đã tồn tại hay chưa.
     *        Nhiệm vụ: Tra cứu O(1) qua adminStore.contains(id).
     */
    bool adminIdExists(const string& id) const;

    /**
     * @brief Chức năng: Thêm một khách hàng mới vào hệ thống.
     *        Nhiệm vụ: Ghi vào customerStore, cập nhật chỉ mục username và bảo toàn con trỏ đăng nhập.
     */
    void addCustomer(const Customer& c);

    /**
     * @brief Chức năng: Cập nhật thông tin hồ sơ, phương tiện và mật khẩu cho khách hàng.
     *        Nhiệm vụ: Tìm khách hàng theo id và cập nhật các trường hợp lệ (kể cả chuyển đổi loại xe).
     */
    bool updateCustomer(const string& id, const string& name, const string& phone,
                        const string& licensePlate, const string& carModel,
                        float capacity, float batPct, const string& newPass = "",
                        int vehicleTypeInt = -1);

    /**
     * @brief Chức năng: Xóa một khách hàng khỏi hệ thống theo mã ID.
     *        Nhiệm vụ: Xóa khỏi customerStore, đồng bộ chỉ mục username và cập nhật lại con trỏ đăng nhập.
     */
    bool deleteCustomer(const string& id);

    /**
     * @brief Chức năng: Kiểm tra tên đăng nhập đã được sử dụng hay chưa.
     *        Nhiệm vụ: Tra cứu đồng thời cả adminUserIndex và customerUserIndex trong O(1).
     */
    bool usernameExists(const string& username);

    /**
     * @brief Chức năng: Sinh mã khách hàng tự tăng tiếp theo (VD: C06).
     *        Nhiệm vụ: Gọi customerStore.generateNextId("C").
     */
    string generateNextCustomerId();

    /**
     * @brief Chức năng: Thực hiện nghiệp vụ nạp tiền vào ví điện tử khách hàng.
     *        Nhiệm vụ: Xác nhận khách hàng tồn tại, số tiền > 0 và cộng vào số dư ví.
     */
    bool topupCustomerBalance(const string& customerId, float amount);

    /**
     * @brief Chức năng: Sắp xếp danh sách khách hàng theo số dư ví tăng hoặc giảm dần.
     *        Nhiệm vụ: Dùng MergeSort/InsertionSort O(n log n) ổn định và tái lập toàn bộ chỉ mục.
     */
    void sortCustomersByBalance(bool ascending);
};
