#pragma once
#include "DataManager.h"
#include "MapService.h"
#include "Theme.h"
#include "UIComponents.h"
#include "raylib.h"
#include <string>

using namespace std;

// =====================================================================
// TẦNG GIAO DIỆN (PRESENTATION / UI LAYER) - ĐIỀU PHỐI CHÍNH (APP UI)
// =====================================================================

/**
 * @namespace UIHelpers
 * @brief Chức năng: Cung cấp các hàm định dạng hiển thị dùng chung cho mọi màn hình giao diện.
 *        Nhiệm vụ: Định dạng tiền tệ VND có dấu chấm phân tách, định dạng thời gian dd/mm/yyyy HH:MM,
 *        lấy màu sắc và vẽ huy hiệu trạng thái cổng sạc.
 */
namespace UIHelpers {
    /**
     * @brief Chức năng: Định dạng số tiền sang chuỗi tiền tệ tiếng Việt có dấu chấm ngăn cách hàng nghìn.
     *        Nhiệm vụ: Chuyển giá trị float (VD: 1500000) thành chuỗi "1.500.000 VND".
     */
    string formatMoney(float amount);

    /**
     * @brief Chức năng: Định dạng mốc thời gian Unix timestamp thành chuỗi ngày giờ dễ đọc.
     *        Nhiệm vụ: Trả về chuỗi "dd/mm/yyyy HH:MM" hoặc "--:--" nếu timestamp không hợp lệ.
     */
    string formatTime(long long ts);

    /**
     * @brief Chức năng: Vẽ nhãn Badge thể hiện trạng thái hiện tại của một cổng sạc.
     *        Nhiệm vụ: Chọn đúng văn bản và bảng màu (Trống / Đang sạc / Bảo trì) rồi trả về chiều rộng chiếm chỗ.
     */
    float drawPortStatusBadge(float x, float y, PortStatus st);

    /**
     * @brief Chức năng: Ánh xạ trạng thái cổng sạc sang màu chủ đạo của hệ thống Theme.
     *        Nhiệm vụ: Trả về SUCCESS (Trống), DANGER (Đang sạc) hoặc WARNING (Bảo trì).
     */
    Color portStatusColor(PortStatus st);
}

/**
 * @enum AppState
 * @brief Chức năng: Liệt kê toàn bộ các trạng thái màn hình của ứng dụng.
 *        Nhiệm vụ: Làm chỉ số cho bảng con trỏ màn hình đa hình screens[STATE_COUNT] trong AppUI.
 */
enum AppState {
    STATE_LOGIN = 0,            // Màn hình Đăng nhập
    STATE_ADMIN_DASHBOARD,      // Màn hình Tổng quan Quản trị viên
    STATE_ADMIN_STATIONS,       // Màn hình Quản lý trạm sạc & tủ đổi pin
    STATE_ADMIN_MAP,            // Màn hình Bản đồ trạm sạc Đà Nẵng cho Admin
    STATE_ADMIN_CUSTOMERS,      // Màn hình Quản lý khách hàng & nạp ví
    STATE_ADMIN_INVOICES,       // Màn hình Lịch sử hóa đơn toàn hệ thống
    STATE_CUSTOMER_MENU,        // Màn hình Chính của Khách hàng (4 tab)
    STATE_CUSTOMER_CHARGING,    // Màn hình Theo dõi sạc trực tiếp
    STATE_CUSTOMER_RECEIPT,     // Màn hình Biên lai hóa đơn điện tử
    STATE_COUNT                 // Tổng số trạng thái màn hình
};

/**
 * @struct MapStationEntry
 * @brief Chức năng: Bản ghi tóm tắt một điểm dịch vụ (Trạm sạc hoặc Tủ đổi pin) trên màn hình Bản đồ.
 *        Nhiệm vụ: Lưu thông tin đã tổng hợp đa hình cùng khoảng cách Dijkstra (distKm) để sắp xếp và vẽ nhanh.
 */
struct MapStationEntry {
    string id;              // Mã trạm hoặc mã tủ đổi pin
    string name;            // Tên điểm dịch vụ
    string address;         // Địa chỉ
    double lat;             // Vĩ độ GPS
    double lon;             // Kinh độ GPS
    double distKm;          // Độ dài đường đi ngắn nhất theo Dijkstra (km)
    bool isSwap;            // true nếu là tủ đổi pin, false nếu là trạm sạc điện
    int availCount;         // Số cổng trống hoặc số pin đầy khả dụng
    int totalCount;         // Tổng số cổng hoặc tổng số ngăn
    string statusSummary;   // Chuỗi tóm tắt trạng thái
    Color pinColor;         // Màu ghim hiển thị trên bản đồ
};

/**
 * @enum MapPickMode
 * @brief Chức năng: Định nghĩa các chế độ chọn tọa độ bằng tâm ngắm bàn phím trên bản đồ Đà Nẵng.
 *        Nhiệm vụ: Phân biệt đang đặt vị trí xuất phát hay đang chọn vị trí thêm/sửa trạm sạc và tủ đổi pin.
 */
enum MapPickMode {
    MAP_PICK_NONE = 0,          // Chế độ xem bản đồ bình thường
    MAP_PICK_USER_LOC,          // Đặt điểm xuất phát mới của người dùng
    MAP_PICK_ADD_STATION,       // Chọn tọa độ khi thêm trạm sạc mới
    MAP_PICK_EDIT_STATION,      // Chọn lại tọa độ khi sửa trạm sạc
    MAP_PICK_ADD_SWAP,          // Chọn tọa độ khi thêm tủ đổi pin mới
    MAP_PICK_EDIT_SWAP          // Chọn lại tọa độ khi sửa tủ đổi pin
};

/**
 * @class IScreen
 * @brief Chức năng: Giao diện lớp cơ sở trừu tượng cho mọi màn hình ứng dụng (State / Strategy Pattern).
 *        Nhiệm vụ: Đóng gói đa hình việc vẽ màn hình, xử lý phím tắt riêng và cung cấp gợi ý thanh đáy,
 *        giúp loại bỏ hoàn toàn các khối switch(currentState) rườm rà trong vòng lặp chính.
 */
class IScreen {
public:
    /**
     * @brief Chức năng: Hàm hủy ảo cho lớp cơ sở trừu tượng IScreen.
     *        Nhiệm vụ: Đảm bảo giải phóng đúng lớp màn hình dẫn xuất khi AppUI kết thúc.
     */
    virtual ~IScreen() = default;

    /**
     * @brief Chức năng: Vẽ toàn bộ giao diện và xử lý tương tác của màn hình hiện tại (thuần ảo).
     *        Nhiệm vụ: Được AppUI::UpdateDrawFrame gọi đa hình mỗi khung hình.
     */
    virtual void draw() = 0;

    /**
     * @brief Chức năng: Xử lý các phím tắt bàn phím đặc thù của màn hình (F1-F5, F10, Esc...).
     *        Nhiệm vụ: Mặc định không làm gì; các màn hình dẫn xuất ghi đè khi có phím tắt riêng.
     */
    virtual void handleShortcuts() {}

    /**
     * @brief Chức năng: Trả về chuỗi hướng dẫn phím tắt phù hợp với màn hình hiện tại (thuần ảo).
     *        Nhiệm vụ: Hiển thị trên thanh hướng dẫn ở đáy cửa sổ.
     */
    virtual string getHelpText() const = 0;

    /**
     * @brief Chức năng: Cho biết màn hình hiện tại có đang sử dụng chế độ điều khiển bàn phím của Bản đồ không.
     *        Nhiệm vụ: Giúp AppUI quản lý chính xác trạng thái tâm ngắm chọn tọa độ trên bản đồ.
     */
    virtual bool usesMapKeyboard() const { return false; }
};

class AppUI;
class UIAdmin;
class UICustomer;
class UIMap;
class AdminScreenBase;
class AdminDashboardScreen;
class AdminStationsScreen;
class AdminMapScreen;
class AdminCustomersScreen;
class AdminInvoicesScreen;
class CustomerMenuScreen;
class CustomerChargingScreen;
class CustomerReceiptScreen;

/**
 * @class LoginScreen
 * @brief Chức năng: Lớp màn hình Đăng nhập kế thừa từ IScreen.
 *        Nhiệm vụ: Điều phối vẽ giao diện đăng nhập và hiển thị gợi ý phím tắt cho màn hình đăng nhập.
 */
class LoginScreen : public IScreen {
private:
    AppUI& app; // Tham chiếu tới bộ điều phối giao diện chính

public:
    /**
     * @brief Chức năng: Khởi tạo màn hình Đăng nhập gắn với AppUI.
     *        Nhiệm vụ: Lưu tham chiếu app để gọi hàm vẽ đăng nhập.
     */
    explicit LoginScreen(AppUI& a);

    /**
     * @brief Chức năng: Vẽ màn hình Đăng nhập.
     *        Nhiệm vụ: Chuyển tiếp tới AppUI::DrawLogin().
     */
    void draw() override;

    /**
     * @brief Chức năng: Cung cấp chuỗi hướng dẫn phím tắt cho màn hình Đăng nhập.
     *        Nhiệm vụ: Trả về gợi ý phím Tab/Mũi tên, Enter/Space và Ctrl+Backspace.
     */
    string getHelpText() const override;
};

/**
 * @class AppUI
 * @brief Chức năng: Lớp điều phối trung tâm của Tầng Giao diện (Presentation Layer).
 *        Nhiệm vụ: Quản lý vòng đời cửa sổ đồ họa, nắm giữ tham chiếu tới Tầng Nghiệp vụ
 *        (UserManager, StationManager, SessionManager), quản lý bảng màn hình đa hình IScreen*,
 *        lưu trạng thái các biểu mẫu/hộp thoại và ủy quyền vẽ chi tiết cho UIAdmin, UICustomer và UIMap.
 */
class AppUI {
    friend class LoginScreen;
    friend class UIAdmin;
    friend class UICustomer;
    friend class UIMap;
    friend class AdminScreenBase;
    friend class AdminDashboardScreen;
    friend class AdminStationsScreen;
    friend class AdminMapScreen;
    friend class AdminCustomersScreen;
    friend class AdminInvoicesScreen;
    friend class CustomerMenuScreen;
    friend class CustomerChargingScreen;
    friend class CustomerReceiptScreen;

private:
    UserManager& um;                    // Tham chiếu quản lý người dùng (Tầng Nghiệp vụ)
    StationManager& sm;                 // Tham chiếu quản lý trạm sạc & tủ đổi pin (Tầng Nghiệp vụ)
    SessionManager& sem;                // Tham chiếu quản lý phiên sạc & hóa đơn (Tầng Nghiệp vụ)

    AppState currentState;              // Trạng thái màn hình đang hiển thị
    IScreen* screens[STATE_COUNT];      // Bảng con trỏ đa hình tới các đối tượng màn hình
    Texture2D loginBgTexture;           // Ảnh nền tòa nhà Bách Khoa cho màn hình đăng nhập
    UI::ToastManager toast;             // Hàng đợi thông báo nổi tự động ẩn

    /**
     * @brief Chức năng: Tự động lưu toàn bộ dữ liệu hệ thống xuống các tệp CSV sau mỗi thay đổi.
     *        Nhiệm vụ: Gọi DataManager::saveAll để tránh mất dữ liệu khi đóng ứng dụng đột ngột.
     */
    void autoSave() {
        DataManager::saveAll(um, sm, sem);
    }

    // --- Trạng thái Màn hình Đăng nhập ---
    char loginUsername[64];
    char loginPassword[64];
    bool showLoginPassword;
    bool loginError;
    string loginErrorMsg;
    string errLoginUser;
    string errLoginPass;

    // --- Trạng thái Cuộn Danh Sách ---
    float scrollAdminDashboard;
    float scrollAdminStations;
    float scrollAdminCustomers;
    float scrollAdminInvoices;
    float scrollCustomerStations;
    float scrollCustomerInvoices;

    // --- Trạng thái Sắp xếp ---
    int customerBalanceSortState;       // 0: mặc định, 1: tăng dần, -1: giảm dần

    // --- Trạng thái Biểu mẫu Thêm / Sửa Trạm sạc ---
    char newStationName[128];
    char newStationAddress[128];
    double newStationLat;
    double newStationLon;
    bool newStationHasCoords;
    string stationStatusMsg;
    bool showAddStationForm;
    string errStationName;
    string errStationAddress;
    string errStationLocation;

    bool showEditStationForm;
    string editStationId;
    char editStationName[128];
    char editStationAddress[128];
    double editStationLat;
    double editStationLon;
    bool editStationHasCoords;

    // --- Trạng thái Biểu mẫu Thêm / Sửa Tủ Đổi Pin ---
    bool showAddSwapForm;
    bool showEditSwapForm;
    string editSwapStationId;
    char swapStationName[128];
    char swapStationAddress[128];
    char swapStationSlots[32];
    char swapStationFee[32];
    double swapStationLat;
    double swapStationLon;
    bool swapStationHasCoords;
    string errSwapName;
    string errSwapAddress;
    string errSwapSlots;
    string errSwapFee;
    string errSwapLocation;

    // --- Trạng thái Biểu mẫu Thêm / Sửa Cổng sạc ---
    string targetStationIdForPort;
    int selectedPortType;
    char newPortPower[32];
    char newPortPrice[32];
    bool showAddPortForm;
    string errPortPower;
    string errPortPrice;

    bool showEditPortPriceForm;
    string editPortStationId;
    string editPortId;
    char editPortPriceBuf[32];

    // --- Trạng thái Quản lý & Biểu mẫu Khách hàng ---
    char customerSearch[128];
    bool showAddCustomerForm;
    char newCustUsername[64];
    char newCustPassword[64];
    char newCustName[64];
    char newCustPhone[32];
    char newCustPlate[32];
    char newCustCarModel[32];
    char newCustBattery[32];
    char newCustBalance[32];
    int newCustVehicleType;
    string customerStatusMsg;
    string errCustUsername;
    string errCustPassword;
    string errCustName;
    string errCustBattery;
    string errCustBalance;

    bool showEditCustomerForm;
    string editCustId;
    char editCustName[64];
    char editCustPhone[32];
    char editCustPlate[32];
    char editCustCarModel[32];
    char editCustBattery[32];
    char editCustBatPct[32];
    char editCustPassword[64];
    int editCustVehicleType;

    // --- Trạng thái Hóa đơn & Nạp tiền ---
    char invoiceSearch[128];
    bool showTopupModal;
    string topupTargetCustomerId;
    char adminTopupAmount[32];
    string adminTopupMsg;

    // --- Trạng thái Giao diện Khách hàng ---
    int customerTab;                    // 0: Trạm sạc/Đổi pin, 1: Hóa đơn, 2: Tài khoản, 3: Bản đồ
    string customerErrorMsg;
    string customerSuccessMsg;

    // --- Biểu mẫu Cập nhật Hồ sơ & Đổi Mật khẩu Khách hàng ---
    char custProfileName[64];
    char custProfilePhone[32];
    char custProfilePlate[32];
    char custProfileCarModel[32];
    char custProfileBattery[32];
    int custProfileVehicleType;
    char custOldPassword[64];
    char custNewPassword[64];
    string errProfileName;
    string errProfileBattery;
    string errOldPass;
    string errNewPass;

    // --- Hộp thoại chọn cổng sạc & nhập % pin hiện tại mỗi lần bắt đầu sạc ---
    bool showStartChargeModal;
    string chargeTargetStationId;
    string chargeTargetPortId;
    char chargeInputBatPct[32];
    string errChargeBatPct;
    float scrollChargePorts;

    // --- Bộ đếm thời gian mượt 60 FPS cho tiến trình sạc 5 giây ---
    string chargeAnimSessionId;
    double chargeAnimStartTime;
    double chargeAnimOffsetSec;

    // --- Dữ liệu Biên lai Hóa đơn ---
    string receiptInvoiceId;
    string receiptStationName;
    string receiptPortId;
    float receiptKWh;
    float receiptCost;
    float receiptRemainingBal;
    float receiptFinalBatPct;
    string receiptStopReason;

    // --- Trạng thái Bản đồ Offline Đà Nẵng ---
    double mapCenterLat;
    double mapCenterLon;
    float mapZoom;
    MapPickMode mapPickMode;
    bool mapPickReturnToStations;
    bool mapPickOpenedFromForm;
    bool showMapAddStationModal;
    bool mapAddIsSwap;

    UserLocation userLocation;
    string selectedMapStationId;
    bool selectedMapIsSwap;
    RouteResult activeRoute;
    char mapSearch[128];
    float scrollMapList;

    /**
     * @enum ConfirmAction
     * @brief Chức năng: Phân biệt hành động đang chờ xác nhận trong hộp thoại ConfirmModal.
     *        Nhiệm vụ: Bảo vệ các thao tác xóa trạm/cổng/tủ/khách hàng và đăng xuất khỏi nhấn nhầm.
     */
    enum ConfirmAction {
        CONFIRM_NONE = 0,
        CONFIRM_LOGOUT,
        CONFIRM_DELETE_STATION,
        CONFIRM_DELETE_PORT,
        CONFIRM_DELETE_SWAP,
        CONFIRM_DELETE_CUSTOMER
    };
    ConfirmAction pendingConfirm;
    string confirmTitle;
    string confirmMessage;
    string confirmOkLabel;
    string confirmTargetId1;
    string confirmTargetId2;

public:
    /**
     * @brief Chức năng: Khởi tạo AppUI, liên kết với Tầng Nghiệp vụ và cấp phát 9 màn hình đa hình.
     *        Nhiệm vụ: Đặt giá trị mặc định cho toàn bộ bộ đệm nhập liệu và các biến trạng thái UI.
     */
    AppUI(UserManager& u, StationManager& s, SessionManager& se);

    /**
     * @brief Chức năng: Hàm hủy giải phóng toàn bộ tài nguyên giao diện theo nguyên lý RAII.
     *        Nhiệm vụ: Thu hồi các con trỏ IScreen*, giải phóng phông chữ tiếng Việt và ảnh nền Texture2D.
     */
    ~AppUI();

    /**
     * @brief Chức năng: Khởi tạo tài nguyên đồ họa sau khi mở cửa sổ Raylib.
     *        Nhiệm vụ: Nạp bộ phông tiếng Việt, nạp ảnh nền màn hình đăng nhập và focus sẵn ô tên đăng nhập.
     */
    void Init();

    /**
     * @brief Chức năng: Cập nhật logic tương tác và vẽ toàn bộ một khung hình ứng dụng (60 FPS).
     *        Nhiệm vụ: Quản lý phím tắt, gọi đa hình màn hình hiện tại, vẽ các Modal, thanh hướng dẫn và Toast.
     */
    void UpdateDrawFrame();

    /**
     * @brief Chức năng: Vẽ văn bản tiếng Việt nhanh tại tọa độ (posX, posY).
     *        Nhiệm vụ: Gói gọi Theme::Text nét thường phục vụ tiện ích vẽ văn bản.
     */
    void DrawTextUI(const string& text, float posX, float posY, float fontSize, Color color);

    /**
     * @brief Chức năng: Vẽ văn bản tiếng Việt căn giữa theo chiều ngang cửa sổ tại tung độ posY.
     *        Nhiệm vụ: Tính hoành độ căn giữa và gọi Theme::Text nét đậm.
     */
    void DrawTextUICentered(const string& text, float posY, float fontSize, Color color);

private:
    /**
     * @brief Chức năng: Vẽ và xử lý tương tác của màn hình Đăng nhập hệ thống.
     *        Nhiệm vụ: Hiển thị ảnh nền Bách Khoa, biểu mẫu đăng nhập, xác thực qua UserManager và điều hướng theo vai trò.
     */
    void DrawLogin();

    /**
     * @brief Chức năng: Chuyển sang chế độ tâm ngắm bản đồ để chọn tọa độ đặt/sửa trạm sạc hoặc tủ đổi pin.
     *        Nhiệm vụ: Lưu chế độ chọn, căn bản đồ về vị trí khởi tạo, khóa điều hướng mũi tên UI và xóa bộ đệm phím.
     */
    void BeginPickStationLocation(MapPickMode mode, bool returnToStations, bool openedFromForm,
                                  bool hasInitialCoords = false, double initLat = 0.0, double initLon = 0.0);

    /**
     * @brief Chức năng: Vẽ và xử lý kết quả hộp thoại xác nhận thao tác nguy hiểm (Đăng xuất / Xóa).
     *        Nhiệm vụ: Thực thi thao tác tương ứng qua Tầng Nghiệp vụ và tự động lưu CSV khi người dùng đồng ý.
     */
    void DrawConfirmModal();

    /**
     * @brief Chức năng: Mở hộp thoại xác nhận cho một hành động cụ thể.
     *        Nhiệm vụ: Gán mã hành động, tiêu đề, thông điệp, nhãn nút xác nhận và mã đối tượng mục tiêu.
     */
    void AskConfirm(ConfirmAction action, const string& title, const string& msg,
                    const string& okLabel, const string& id1 = "", const string& id2 = "");

    /**
     * @brief Chức năng: Đóng toàn bộ biểu mẫu thêm/sửa trạm sạc, tủ đổi pin và cổng sạc.
     *        Nhiệm vụ: Đặt lại cờ hiển thị và xóa sạch các thông báo lỗi trường nhập liệu.
     */
    void ClearStationForms();

    /**
     * @brief Chức năng: Mở hộp thoại yêu cầu khách hàng nhập % pin hiện tại trước khi bắt đầu sạc.
     *        Nhiệm vụ: Lưu mã trạm/cổng sạc đích, làm trống ô nhập % pin, dọn bộ đệm phím và đặt Focus vào ô nhập.
     */
    void OpenStartChargeModal(const string& stationId, const string& portId);

    /**
     * @brief Chức năng: Nạp dữ liệu hiện tại của khách hàng c vào các bộ đệm ô nhập trang Hồ sơ.
     *        Nhiệm vụ: Đồng bộ họ tên, SĐT, biển số, dòng xe, dung lượng pin và loại xe lên form.
     */
    void loadCustomerProfileFields(Customer* c);

    /**
     * @brief Chức năng: Gói gọi thanh cuộn dọc cho một khung nhìn nội dung.
     *        Nhiệm vụ: Chuyển tiếp tới UI::ScrollArea.
     */
    void DrawVerticalScrollbar(Rectangle viewArea, float contentHeight, float& scrollOffset);
};
