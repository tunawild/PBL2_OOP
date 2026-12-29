#include "raylib.h"
#include "DataManager.h"
#include "UI.h"

/**
 * @brief Chức năng: Điểm khởi chạy chính (Entry Point) của ứng dụng Quản lý Trạm sạc Xe điện (PBL2 - OOP).
 *        Nhiệm vụ: Khởi tạo Tầng Nghiệp vụ, nạp dữ liệu từ hệ thống tệp CSV trong thư mục Data,
 *        khởi tạo cửa sổ đồ họa Raylib, chạy vòng lặp giao diện 60 FPS và tự động lưu toàn bộ
 *        dữ liệu xuống CSV trước khi đóng ứng dụng.
 */
int main() {
    // 1. Khởi tạo các lớp quản lý nghiệp vụ thuộc Tầng Nghiệp vụ (Business Logic Layer)
    UserManager userManager;
    StationManager stationManager;
    SessionManager sessionManager;

    // 2. Nạp toàn bộ dữ liệu từ 7 tệp CSV trong thư mục Data/ vào các đối tượng OOP
    DataManager::loadAll(userManager, stationManager, sessionManager);

    // 3. Bật cờ cho phép thay đổi kích thước cửa sổ và khử răng cưa 4x (MSAA)
    //    Lưu ý: Không bật FLAG_WINDOW_MAXIMIZED trước InitWindow để tránh lệch OpenGL Viewport trên Windows.
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);

    // Khởi tạo cửa sổ cơ sở 1280x720, đặt kích thước tối thiểu 1024x600
    InitWindow(1280, 720, "EV Charging Station Management - PBL2 OOP");
    SetExitKey(KEY_NULL); // Không tự động thoát ứng dụng khi nhấn phím ESC
    SetWindowMinSize(1024, 600);

    // Phóng to cửa sổ sau khi khởi tạo để khớp tỷ lệ 1:1 với độ phân giải màn hình
    MaximizeWindow();
    SetTargetFPS(60);

    // 4. Khởi tạo Tầng Giao diện (Presentation / UI Layer) và nạp phông chữ tiếng Việt
    AppUI appUI(userManager, stationManager, sessionManager);
    appUI.Init();

    // 5. Vòng lặp ứng dụng chính (60 FPS)
    while (!WindowShouldClose()) {
        appUI.UpdateDrawFrame();
    }

    // 6. Tự động lưu toàn bộ dữ liệu xuống các tệp CSV và đóng tầng lưu trữ trước khi thoát
    DataManager::saveAll(userManager, stationManager, sessionManager);
    DataManager::shutdown();

    // 7. Giải phóng tài nguyên đồ họa và đóng cửa sổ
    CloseWindow();
    return 0;
}
