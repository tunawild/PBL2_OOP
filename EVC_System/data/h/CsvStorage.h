#pragma once
#include "Models.h"
#include <stdexcept>
#include <string>

using namespace std;

// =====================================================================
// TẦNG DỮ LIỆU (DATA LAYER) - LỚP TRUY XUẤT TỆP CSV (CSV STORAGE)
// Lưu trữ dữ liệu bằng hệ thống tệp CSV UTF-8 phân tách cột bằng ký tự '|'
// trong thư mục Data (admins, customers, stations, ports, swap_stations, sessions, invoices).
// =====================================================================

/**
 * @class CsvException
 * @brief Chức năng: Lớp ngoại lệ chuyên biệt cho các lỗi đọc/ghi dữ liệu tệp CSV.
 *        Nhiệm vụ: Kế thừa std::runtime_error để tách biệt luồng xử lý lỗi IO/CSV tập trung.
 */
class CsvException : public runtime_error {
public:
    /**
     * @brief Chức năng: Khởi tạo ngoại lệ CsvException kèm thông điệp mô tả lỗi.
     *        Nhiệm vụ: Truyền nội dung lỗi msg lên lớp cơ sở std::runtime_error.
     */
    explicit CsvException(const string& msg) : runtime_error(msg) {}
};

/**
 * @class CsvStorage
 * @brief Chức năng: Lớp truy xuất dữ liệu (Data Access Layer) đọc và ghi toàn bộ 7 tệp CSV.
 *        Nhiệm vụ: Đảm bảo thư mục Data/ sẵn sàng, phân tích từng dòng CSV để điền trực tiếp
 *        dữ liệu vào các đối tượng OOP (Admin, Customer, ChargingStation, ChargingPort,
 *        SwapStation, ChargingSession, Invoice) và lưu lại an toàn không bị dạng số mũ.
 */
class CsvStorage {
public:
    /**
     * @brief Chức năng: Khởi tạo tầng lưu trữ tệp CSV.
     *        Nhiệm vụ: Tạo thư mục Data/ nếu chưa tồn tại và kiểm tra trạng thái sẵn sàng lưu trữ.
     */
    static bool initialize();

    /**
     * @brief Chức năng: Đóng trạng thái quản lý lưu trữ CSV trước khi thoát ứng dụng.
     *        Nhiệm vụ: Đặt lại cờ khởi tạo và xóa thông báo lỗi tạm thời.
     */
    static void shutdown();

    /**
     * @brief Chức năng: Kiểm tra tầng lưu trữ CSV đã sẵn sàng hoạt động hay chưa.
     *        Nhiệm vụ: Trả về true nếu thư mục lưu trữ đã được khởi tạo thành công.
     */
    static bool isReady();

    /**
     * @brief Chức năng: Lấy thông báo lỗi đọc/ghi CSV gần nhất.
     *        Nhiệm vụ: Hỗ trợ tầng Nghiệp vụ ghi log hoặc hiển thị nguyên nhân lỗi khi thao tác thất bại.
     */
    static string getLastError();

    /**
     * @brief Chức năng: Đọc danh sách Admin và Customer từ Data/admins.csv và Data/customers.csv.
     *        Nhiệm vụ: Phân tích từng dòng CSV và nạp đầy đủ đối tượng vào mảng admins và customers.
     */
    static bool loadUsers(MyVector<Admin>& admins, MyVector<Customer>& customers);

    /**
     * @brief Chức năng: Lưu danh sách Admin và Customer xuống Data/admins.csv và Data/customers.csv.
     *        Nhiệm vụ: Ghi toàn bộ bản ghi theo định dạng UTF-8 phân tách '|' và định dạng số cố định.
     */
    static bool saveUsers(const MyVector<Admin>& admins, const MyVector<Customer>& customers);

    /**
     * @brief Chức năng: Đọc danh sách Trạm sạc, Cổng sạc và Tủ đổi pin từ các tệp CSV.
     *        Nhiệm vụ: Đọc stations.csv, ánh xạ ports.csv vào đúng trạm bằng bảng băm O(1)
     *        và đọc swap_stations.csv kèm tọa độ GPS (nếu có).
     */
    static bool loadStations(MyVector<ChargingStation>& stations, MyVector<SwapStation>& swapStations);

    /**
     * @brief Chức năng: Lưu danh sách Trạm sạc, Cổng sạc và Tủ đổi pin xuống các tệp CSV.
     *        Nhiệm vụ: Ghi đồng bộ 3 tệp stations.csv, ports.csv và swap_stations.csv.
     */
    static bool saveStations(const MyVector<ChargingStation>& stations, const MyVector<SwapStation>& swapStations);

    /**
     * @brief Chức năng: Đọc lịch sử Phiên sạc và Hóa đơn từ Data/sessions.csv và Data/invoices.csv.
     *        Nhiệm vụ: Chuyển từng dòng dữ liệu thành đối tượng ChargingSession và Invoice hợp lệ.
     */
    static bool loadSessionsAndInvoices(MyVector<ChargingSession>& sessions, MyVector<Invoice>& invoices);

    /**
     * @brief Chức năng: Lưu danh sách Phiên sạc và Hóa đơn xuống tệp CSV.
     *        Nhiệm vụ: Ghi đồng bộ 2 tệp sessions.csv và invoices.csv.
     */
    static bool saveSessionsAndInvoices(const MyVector<ChargingSession>& sessions, const MyVector<Invoice>& invoices);

    /**
     * @brief Chức năng: Lưu toàn bộ 7 tệp CSV dữ liệu hệ thống trong một lần gọi.
     *        Nhiệm vụ: Gọi tuần tự saveUsers, saveStations và saveSessionsAndInvoices nhằm đảm bảo
     *        toàn bộ trạng thái bộ nhớ được đồng bộ xuống đĩa.
     */
    static bool saveAll(const MyVector<Admin>& admins,
                        const MyVector<Customer>& customers,
                        const MyVector<ChargingStation>& stations,
                        const MyVector<SwapStation>& swapStations,
                        const MyVector<ChargingSession>& sessions,
                        const MyVector<Invoice>& invoices);
};
