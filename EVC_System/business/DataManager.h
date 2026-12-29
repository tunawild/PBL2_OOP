#pragma once
#include "UserManager.h"
#include "StationManager.h"
#include "SessionManager.h"

// =====================================================================
// TẦNG NGHIỆP VỤ (BUSINESS LOGIC LAYER) - ĐIỀU PHỐI DỮ LIỆU TỔNG THỂ
// =====================================================================

/**
 * @class DataManager
 * @brief Chức năng: Lớp điều phối đồng bộ nạp và lưu toàn bộ dữ liệu giữa Tầng Nghiệp vụ và Tầng Dữ liệu CSV.
 *        Nhiệm vụ: Khởi tạo CsvStorage, kích hoạt loadData cho 3 Manager, đồng bộ chỉ số đồng hồ điện
 *        từ lịch sử phiên sạc, lưu toàn bộ 7 tệp CSV và đóng tầng lưu trữ khi kết thúc chương trình.
 */
class DataManager {
public:
    /**
     * @brief Chức năng: Nạp toàn bộ dữ liệu hệ thống từ các tệp CSV trong thư mục Data vào bộ nhớ nghiệp vụ.
     *        Nhiệm vụ: Khởi tạo CsvStorage, nạp User/Station/Session và đồng bộ chỉ số đồng hồ điện các trạm.
     */
    static void loadAll(UserManager& um, StationManager& sm, SessionManager& sem);

    /**
     * @brief Chức năng: Lưu đồng bộ toàn bộ dữ liệu hiện tại của 3 Manager xuống 7 tệp CSV.
     *        Nhiệm vụ: Gọi CsvStorage::saveAll để đảm bảo tính nhất quán dữ liệu trên đĩa.
     */
    static void saveAll(UserManager& um, StationManager& sm, SessionManager& sem);

    /**
     * @brief Chức năng: Đóng tầng lưu trữ dữ liệu trước khi thoát ứng dụng.
     *        Nhiệm vụ: Gọi CsvStorage::shutdown().
     */
    static void shutdown();
};
