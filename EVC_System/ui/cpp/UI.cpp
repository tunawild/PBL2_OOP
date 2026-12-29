#include "UI.h"
#include "UIAdmin.h"
#include "UICustomer.h"
#include "UIMap.h"
#include <cstring>
#include <iostream>
#include <algorithm>
#include <ctime>
#include <cmath>
#include <cstdlib>

using namespace std;
using namespace Theme;

// =====================================================================
// CÁC HÀM TIỆN ÍCH ĐỊNH DẠNG CHUỖI TIẾNG VIỆT, TIỀN TỆ & THỜI GIAN
// =====================================================================

namespace UIHelpers {

    /**
     * @brief Chức năng: Chuyển đổi số tiền float sang chuỗi có dấu chấm phân cách hàng nghìn kèm đơn vị VND.
     *        Nhiệm vụ: Làm tròn về số nguyên gần nhất, chèn dấu '.' sau mỗi 3 chữ số và giữ dấu âm nếu có.
     */
    string formatMoney(float amount) {
        long long val = (long long)llround(amount);
        bool neg = (val < 0);
        if (neg) val = -val;
        string s = to_string(val);
        int n = (int)s.length();
        string res = "";
        int count = 0;
        for (int i = n - 1; i >= 0; --i) {
            res = s[i] + res;
            count++;
            if (count == 3 && i != 0) {
                res = "." + res;
                count = 0;
            }
        }
        return (neg ? "-" : "") + res + " VND";
    }

    /**
     * @brief Chức năng: Định dạng Unix timestamp sang chuỗi ngày giờ địa phương dd/mm/yyyy HH:MM.
     *        Nhiệm vụ: Trả về "--:--" nếu mốc thời gian không dương hoặc không chuyển đổi được.
     */
    string formatTime(long long ts) {
        if (ts <= 0) return "--:--";
        time_t t = (time_t)ts;
        struct tm* tm_info = localtime(&t);
        if (!tm_info) return "--:--";
        char buf[32];
        strftime(buf, sizeof(buf), "%d/%m/%Y %H:%M", tm_info);
        return string(buf);
    }

    /**
     * @brief Chức năng: Vẽ huy hiệu trạng thái cổng sạc tại vị trí (x, y).
     *        Nhiệm vụ: Hiển thị nhãn Trống / Đang sạc / Bảo trì tương ứng màu sắc ngữ nghĩa.
     */
    float drawPortStatusBadge(float x, float y, PortStatus st) {
        float fs = S(13.5f);
        switch (st) {
            case AVAILABLE:   return UI::Badge(x, y, "Trống", SUCCESS, SUCCESS_SOFT, fs);
            case OCCUPIED:    return UI::Badge(x, y, "Đang sạc", DANGER, DANGER_SOFT, fs);
            case MAINTENANCE: return UI::Badge(x, y, "Bảo trì", WARNING, WARNING_SOFT, fs);
            default:          return UI::Badge(x, y, "Lỗi", DANGER, DANGER_SOFT, fs);
        }
    }

    /**
     * @brief Chức năng: Lấy màu đại diện cho một trạng thái cổng sạc.
     *        Nhiệm vụ: Ánh xạ AVAILABLE -> SUCCESS, OCCUPIED -> DANGER, MAINTENANCE -> WARNING.
     */
    Color portStatusColor(PortStatus st) {
        switch (st) {
            case AVAILABLE:   return SUCCESS;
            case OCCUPIED:    return DANGER;
            case MAINTENANCE: return WARNING;
            default:          return DANGER;
        }
    }

}

// =====================================================================
// CÀI ĐẶT MÀN HÌNH ĐĂNG NHẬP (LOGIN SCREEN)
// =====================================================================

/**
 * @brief Chức năng: Khởi tạo màn hình Đăng nhập liên kết với AppUI.
 *        Nhiệm vụ: Lưu tham chiếu app.
 */
LoginScreen::LoginScreen(AppUI& a) : app(a) {}

/**
 * @brief Chức năng: Vẽ giao diện màn hình Đăng nhập.
 *        Nhiệm vụ: Gọi phương thức AppUI::DrawLogin().
 */
void LoginScreen::draw() {
    app.DrawLogin();
}

/**
 * @brief Chức năng: Cung cấp chuỗi hướng dẫn phím tắt trên màn hình Đăng nhập.
 *        Nhiệm vụ: Hướng dẫn chuyển ô nhập, nhấn đăng nhập và xóa nhanh nội dung ô nhập.
 */
string LoginScreen::getHelpText() const {
    return "↑↓ / Tab: Chuyển ô  •  Enter / Space: Chọn & Đăng nhập  •  Ctrl+Backspace: Xóa nhanh ô nhập";
}

// =====================================================================
// CÀI ĐẶT CONSTRUCTOR, DESTRUCTOR (RAII) VÀ KHỞI TẠO APP UI
// =====================================================================

/**
 * @brief Chức năng: Khởi tạo AppUI, liên kết với 3 lớp quản lý nghiệp vụ và khởi tạo 9 đối tượng màn hình đa hình.
 *        Nhiệm vụ: Xóa sạch toàn bộ bộ đệm ký tự biểu mẫu và đặt các giá trị mặc định ban đầu.
 */
AppUI::AppUI(UserManager& u, StationManager& s, SessionManager& se)
    : um(u), sm(s), sem(se), currentState(STATE_LOGIN),
      showLoginPassword(false), loginError(false), loginErrorMsg(""), errLoginUser(""), errLoginPass(""),
      scrollAdminDashboard(0.0f), scrollAdminStations(0.0f), scrollAdminCustomers(0.0f),
      scrollAdminInvoices(0.0f), scrollCustomerStations(0.0f), scrollCustomerInvoices(0.0f),
      customerBalanceSortState(0),
      newStationLat(0.0), newStationLon(0.0), newStationHasCoords(false), stationStatusMsg(""),
      showAddStationForm(false), errStationName(""), errStationAddress(""), errStationLocation(""),
      showEditStationForm(false), editStationId(""), editStationLat(0.0), editStationLon(0.0), editStationHasCoords(false),
      showAddSwapForm(false), showEditSwapForm(false), editSwapStationId(""),
      swapStationLat(0.0), swapStationLon(0.0), swapStationHasCoords(false),
      errSwapName(""), errSwapAddress(""), errSwapSlots(""), errSwapFee(""), errSwapLocation(""),
      targetStationIdForPort(""), selectedPortType(0), showAddPortForm(false), errPortPower(""), errPortPrice(""),
      showEditPortPriceForm(false), editPortStationId(""), editPortId(""),
      showAddCustomerForm(false), newCustVehicleType(0), customerStatusMsg(""),
      errCustUsername(""), errCustPassword(""), errCustName(""), errCustBattery(""), errCustBalance(""),
      showEditCustomerForm(false), editCustId(""), editCustVehicleType(0),
      showTopupModal(false), topupTargetCustomerId(""), adminTopupMsg(""),
      customerTab(0), customerErrorMsg(""), customerSuccessMsg(""),
      custProfileVehicleType(0),
      errProfileName(""), errProfileBattery(""), errOldPass(""), errNewPass(""),
      showStartChargeModal(false), chargeTargetStationId(""), chargeTargetPortId(""), errChargeBatPct(""),
      scrollChargePorts(0.0f),
      chargeAnimSessionId(""), chargeAnimStartTime(0.0), chargeAnimOffsetSec(0.0),
      receiptInvoiceId(""), receiptStationName(""), receiptPortId(""), receiptKWh(0.0f), receiptCost(0.0f),
      receiptRemainingBal(0.0f), receiptFinalBatPct(0.0f), receiptStopReason(""),
      mapCenterLat(16.0520), mapCenterLon(108.2020), mapZoom(1.0f),
      mapPickMode(MAP_PICK_NONE), mapPickReturnToStations(false), mapPickOpenedFromForm(false),
      showMapAddStationModal(false), mapAddIsSwap(false),
      selectedMapStationId(""), selectedMapIsSwap(false),
      scrollMapList(0.0f),
      pendingConfirm(CONFIRM_NONE), confirmTitle(""), confirmMessage(""), confirmOkLabel(""),
      confirmTargetId1(""), confirmTargetId2("")
{
    loginBgTexture.id = 0;

    // Khởi tạo bảng màn hình đa hình (OOP6 Polymorphism) từ các module UI riêng biệt
    screens[STATE_LOGIN]             = new LoginScreen(*this);
    screens[STATE_ADMIN_DASHBOARD]   = new AdminDashboardScreen(*this);
    screens[STATE_ADMIN_STATIONS]    = new AdminStationsScreen(*this);
    screens[STATE_ADMIN_MAP]         = new AdminMapScreen(*this);
    screens[STATE_ADMIN_CUSTOMERS]   = new AdminCustomersScreen(*this);
    screens[STATE_ADMIN_INVOICES]    = new AdminInvoicesScreen(*this);
    screens[STATE_CUSTOMER_MENU]     = new CustomerMenuScreen(*this);
    screens[STATE_CUSTOMER_CHARGING] = new CustomerChargingScreen(*this);
    screens[STATE_CUSTOMER_RECEIPT]  = new CustomerReceiptScreen(*this);

    auto zeroBuf = [](char* buf, size_t n) { memset(buf, 0, n); };
    zeroBuf(mapSearch, sizeof(mapSearch));
    zeroBuf(loginUsername, sizeof(loginUsername));
    zeroBuf(loginPassword, sizeof(loginPassword));
    zeroBuf(newStationName, sizeof(newStationName));
    zeroBuf(newStationAddress, sizeof(newStationAddress));
    zeroBuf(editStationName, sizeof(editStationName));
    zeroBuf(editStationAddress, sizeof(editStationAddress));
    zeroBuf(swapStationName, sizeof(swapStationName));
    zeroBuf(swapStationAddress, sizeof(swapStationAddress));
    zeroBuf(swapStationSlots, sizeof(swapStationSlots));
    zeroBuf(swapStationFee, sizeof(swapStationFee));
    zeroBuf(newPortPower, sizeof(newPortPower));
    zeroBuf(newPortPrice, sizeof(newPortPrice));
    zeroBuf(editPortPriceBuf, sizeof(editPortPriceBuf));
    zeroBuf(customerSearch, sizeof(customerSearch));
    zeroBuf(newCustUsername, sizeof(newCustUsername));
    zeroBuf(newCustPassword, sizeof(newCustPassword));
    zeroBuf(newCustName, sizeof(newCustName));
    zeroBuf(newCustPhone, sizeof(newCustPhone));
    zeroBuf(newCustPlate, sizeof(newCustPlate));
    zeroBuf(newCustCarModel, sizeof(newCustCarModel));
    zeroBuf(newCustBattery, sizeof(newCustBattery));
    zeroBuf(newCustBalance, sizeof(newCustBalance));
    zeroBuf(editCustName, sizeof(editCustName));
    zeroBuf(editCustPhone, sizeof(editCustPhone));
    zeroBuf(editCustPlate, sizeof(editCustPlate));
    zeroBuf(editCustCarModel, sizeof(editCustCarModel));
    zeroBuf(editCustBattery, sizeof(editCustBattery));
    zeroBuf(editCustBatPct, sizeof(editCustBatPct));
    zeroBuf(editCustPassword, sizeof(editCustPassword));
    zeroBuf(invoiceSearch, sizeof(invoiceSearch));
    zeroBuf(adminTopupAmount, sizeof(adminTopupAmount));
    zeroBuf(custProfileName, sizeof(custProfileName));
    zeroBuf(custProfilePhone, sizeof(custProfilePhone));
    zeroBuf(custProfilePlate, sizeof(custProfilePlate));
    zeroBuf(custProfileCarModel, sizeof(custProfileCarModel));
    zeroBuf(custProfileBattery, sizeof(custProfileBattery));
    zeroBuf(custOldPassword, sizeof(custOldPassword));
    zeroBuf(custNewPassword, sizeof(custNewPassword));
    zeroBuf(chargeInputBatPct, sizeof(chargeInputBatPct));

    strcpy(newPortPower, "22");
    strcpy(newPortPrice, "3500");
    strcpy(swapStationSlots, "10");
    strcpy(swapStationFee, "25000");
    strcpy(newCustBattery, "80");
    strcpy(newCustBalance, "500000");
    strcpy(adminTopupAmount, "100000");
}

/**
 * @brief Chức năng: Hàm hủy giải phóng toàn bộ màn hình đa hình, phông chữ và texture nền.
 *        Nhiệm vụ: Bảo đảm giải phóng đầy đủ tài nguyên CPU/GPU theo nguyên lý RAII.
 */
AppUI::~AppUI() {
    for (int i = 0; i < STATE_COUNT; ++i) {
        delete screens[i];
        screens[i] = nullptr;
    }
    Theme::UnloadFonts();
    if (loginBgTexture.id != 0) {
        UnloadTexture(loginBgTexture);
        loginBgTexture.id = 0;
    }
}

/**
 * @brief Chức năng: Khởi tạo tài nguyên đồ họa sau khi tạo cửa sổ Raylib.
 *        Nhiệm vụ: Tải phông tiếng Việt, nạp ảnh nền màn hình đăng nhập và đặt Focus vào ô tên đăng nhập.
 */
void AppUI::Init() {
    Theme::LoadFonts();

    if (FileExists("assets/login_bg.png")) {
        loginBgTexture = LoadTexture("assets/login_bg.png");
    } else if (FileExists("assets/login_bg.jpg")) {
        loginBgTexture = LoadTexture("assets/login_bg.jpg");
    }
    if (loginBgTexture.id != 0) {
        SetTextureFilter(loginBgTexture, TEXTURE_FILTER_BILINEAR);
    }

    UI::FocusTextBox(loginUsername);
}

/**
 * @brief Chức năng: Đóng tất cả các biểu mẫu quản lý trạm sạc, tủ đổi pin và cổng sạc.
 *        Nhiệm vụ: Đặt toàn bộ cờ hiển thị form về false và xóa các thông điệp lỗi nhập liệu.
 */
void AppUI::ClearStationForms() {
    showAddStationForm = false;
    showEditStationForm = false;
    showAddSwapForm = false;
    showEditSwapForm = false;
    showAddPortForm = false;
    showEditPortPriceForm = false;
    showMapAddStationModal = false;
    newStationHasCoords = false;
    editStationHasCoords = false;
    swapStationHasCoords = false;
    errStationName = errStationAddress = errStationLocation = "";
    errSwapName = errSwapAddress = errSwapSlots = errSwapFee = errSwapLocation = "";
    errPortPower = errPortPrice = "";
}

/**
 * @brief Chức năng: Chuyển sang màn hình Bản đồ Admin ở chế độ tâm ngắm chọn tọa độ trạm.
 *        Nhiệm vụ: Ghi nhớ điểm quay về, căn tọa độ trung tâm bản đồ, khóa điều hướng mũi tên UI và dọn hàng đợi phím.
 */
void AppUI::BeginPickStationLocation(MapPickMode mode, bool returnToStations, bool openedFromForm,
                                     bool hasInitialCoords, double initLat, double initLon) {
    mapPickMode = mode;
    mapPickReturnToStations = returnToStations;
    mapPickOpenedFromForm = openedFromForm;
    if (hasInitialCoords && MapService::isInDaNang(initLat, initLon)) {
        mapCenterLat = initLat;
        mapCenterLon = initLon;
        if (mapZoom < 1.35f) mapZoom = 1.35f;
    } else if (currentState != STATE_ADMIN_MAP) {
        mapCenterLat = 16.0580;
        mapCenterLon = 108.2020;
        mapZoom = 1.05f;
    }
    currentState = STATE_ADMIN_MAP;
    UI::SetArrowNavEnabled(false);
    UI::ConsumeActivation();
    while (GetKeyPressed() != 0) {}
    while (GetCharPressed() != 0) {}
}

/**
 * @brief Chức năng: Chuẩn bị và kích hoạt hộp thoại xác nhận hành động nguy hiểm.
 *        Nhiệm vụ: Lưu thông tin ngữ cảnh xác nhận và đặt lại Focus bàn phím vào các nút của hộp thoại.
 */
void AppUI::AskConfirm(ConfirmAction action, const string& title, const string& msg,
                       const string& okLabel, const string& id1, const string& id2) {
    pendingConfirm = action;
    confirmTitle = title;
    confirmMessage = msg;
    confirmOkLabel = okLabel;
    confirmTargetId1 = id1;
    confirmTargetId2 = id2;
    UI::ResetFocus();
}

/**
 * @brief Chức năng: Mở hộp thoại cho phép khách hàng chọn cổng sạc và nhập % pin hiện tại trước mỗi lần sạc điện.
 *        Nhiệm vụ: Lưu mã trạm/cổng sạc mặc định, xóa trắng bộ đệm % pin, đặt lại vị trí cuộn cổng, đặt Focus và dọn phím tồn.
 */
void AppUI::OpenStartChargeModal(const string& stationId, const string& portId) {
    chargeTargetStationId = stationId;
    chargeTargetPortId = portId;
    memset(chargeInputBatPct, 0, sizeof(chargeInputBatPct));
    errChargeBatPct = "";
    scrollChargePorts = 0.0f;
    showStartChargeModal = true;
    UI::ResetFocus();
    UI::FocusTextBox(chargeInputBatPct);
    UI::ConsumeActivation();
    while (GetKeyPressed() != 0) {}
    while (GetCharPressed() != 0) {}
}

/**
 * @brief Chức năng: Đổ thông tin khách hàng c vào các ô nhập trên tab Tài khoản & Xe.
 *        Nhiệm vụ: Sao chép an toàn các trường hồ sơ, định dạng dung lượng pin và xóa bộ đệm đổi mật khẩu.
 */
void AppUI::loadCustomerProfileFields(Customer* c) {
    if (!c) return;
    strncpy(custProfileName, c->getName().c_str(), sizeof(custProfileName) - 1);
    strncpy(custProfilePhone, c->getPhone().c_str(), sizeof(custProfilePhone) - 1);
    strncpy(custProfilePlate, c->getLicensePlate().c_str(), sizeof(custProfilePlate) - 1);
    strncpy(custProfileCarModel, c->getCarModel().c_str(), sizeof(custProfileCarModel) - 1);
    snprintf(custProfileBattery, sizeof(custProfileBattery), "%.1f", c->getBatteryCapacity());
    custProfileVehicleType = (int)c->getVehicleType();
    memset(custOldPassword, 0, sizeof(custOldPassword));
    memset(custNewPassword, 0, sizeof(custNewPassword));
    errProfileName = errProfileBattery = errOldPass = errNewPass = "";
}

/**
 * @brief Chức năng: Vẽ thanh cuộn dọc cho vùng viewArea.
 *        Nhiệm vụ: Ủy quyền xử lý cho UI::ScrollArea.
 */
void AppUI::DrawVerticalScrollbar(Rectangle viewArea, float contentHeight, float& scrollOffset) {
    UI::ScrollArea(viewArea, contentHeight, scrollOffset);
}

/**
 * @brief Chức năng: Vẽ văn bản tiếng Việt nét thường tại tọa độ (posX, posY).
 *        Nhiệm vụ: Gọi Theme::Text với FontWeight::REGULAR.
 */
void AppUI::DrawTextUI(const string& text, float posX, float posY, float fontSize, Color color) {
    Theme::Text(text, posX, posY, fontSize, color, Theme::REGULAR);
}

/**
 * @brief Chức năng: Vẽ văn bản tiếng Việt nét đậm căn giữa theo chiều ngang cửa sổ.
 *        Nhiệm vụ: Đo bề rộng chữ để tính posX căn giữa rồi gọi Theme::Text.
 */
void AppUI::DrawTextUICentered(const string& text, float posY, float fontSize, Color color) {
    float tw = Theme::TextWidth(text, fontSize, Theme::BOLD);
    float posX = ((float)GetScreenWidth() - tw) / 2.0f;
    Theme::Text(text, posX, posY, fontSize, color, Theme::BOLD);
}

// =====================================================================
// VÒNG LẶP VẼ CHÍNH - ĐIỀU PHỐI ĐA HÌNH QUA ISCREEN* (OOP6 POLYMORPHISM)
// =====================================================================

/**
 * @brief Chức năng: Điều phối toàn bộ chu kỳ cập nhật và vẽ một khung hình đồ họa.
 *        Nhiệm vụ: Quản lý khóa đầu vào khi mở Modal/tâm ngắm, gọi đa hình screen->handleShortcuts()
 *        và screen->draw(), vẽ các hộp thoại nổi, thanh hướng dẫn phím tắt và thông báo Toast.
 */
void AppUI::UpdateDrawFrame() {
    BeginDrawing();
    ClearBackground(Theme::BG);

    if (showMapAddStationModal && currentState != STATE_ADMIN_MAP) {
        showMapAddStationModal = false;
    }
    if (showStartChargeModal && currentState != STATE_CUSTOMER_MENU) {
        showStartChargeModal = false;
    }

    IScreen* screen = screens[currentState];
    bool modalOpen = (showTopupModal || showMapAddStationModal || showStartChargeModal || pendingConfirm != CONFIRM_NONE);
    if (modalOpen || !screen->usesMapKeyboard()) {
        mapPickMode = MAP_PICK_NONE;
    }
    bool isPickingMap = (mapPickMode != MAP_PICK_NONE);

    UI::SetArrowNavEnabled(!isPickingMap);
    UI::SetInputEnabled(!isPickingMap);
    UI::BeginFrame();

    UI::SetInputEnabled(!modalOpen && !isPickingMap);
    if (!modalOpen && !isPickingMap) {
        screen->handleShortcuts();
    }

    screens[currentState]->draw();

    UI::SetInputEnabled(true);

    if (showTopupModal) UIAdmin::DrawTopupModal(*this);
    if (showMapAddStationModal) UIAdmin::DrawMapAddStationModal(*this);
    if (showStartChargeModal) UICustomer::DrawStartChargeModal(*this);
    if (pendingConfirm != CONFIRM_NONE) DrawConfirmModal();

    string helpText;
    if (pendingConfirm != CONFIRM_NONE) {
        helpText = "←→ / Tab: Chọn nút  •  Enter / Space: Xác nhận  •  Esc: Hủy bỏ";
    } else if (showTopupModal) {
        helpText = "↑↓←→ / Tab: Chọn mệnh giá hoặc ô nhập  •  Enter: Nạp tiền  •  Esc: Đóng hộp thoại";
    } else if (showMapAddStationModal) {
        helpText = "↑↓←→ / Tab: Chuyển ô nhập & nút  •  Enter: Tiếp tục / Xác nhận  •  Esc: Đóng hộp thoại";
    } else if (showStartChargeModal) {
        helpText = "↑↓←→ / Tab: Chọn cổng sạc & nhập % pin  •  Enter / Space: Chọn cổng / Xác nhận sạc  •  Esc: Hủy bỏ";
    } else {
        helpText = screens[currentState]->getHelpText();
    }
    UI::DrawHelpBar(helpText);

    toast.Draw();
    UI::EndFrame();
    EndDrawing();
}

// =====================================================================
// HỘP THOẠI XÁC NHẬN THAO TÁC NGUY HIỂM (XÓA / ĐĂNG XUẤT)
// =====================================================================

/**
 * @brief Chức năng: Hiển thị hộp thoại xác nhận và thực thi hành động sau khi người dùng xác nhận.
 *        Nhiệm vụ: Xử lý Đăng xuất, Xóa trạm sạc, Xóa cổng sạc, Xóa tủ đổi pin và Xóa khách hàng
 *        có kiểm tra ràng buộc nghiệp vụ rồi tự động lưu CSV.
 */
void AppUI::DrawConfirmModal() {
    bool isDanger = (pendingConfirm != CONFIRM_LOGOUT);
    int res = UI::Dialog(confirmTitle, confirmMessage, confirmOkLabel, "Hủy bỏ", isDanger);
    if (res == 1) {
        switch (pendingConfirm) {
            case CONFIRM_LOGOUT: {
                um.logout();
                currentState = STATE_LOGIN;
                memset(loginUsername, 0, sizeof(loginUsername));
                memset(loginPassword, 0, sizeof(loginPassword));
                loginError = false;
                loginErrorMsg = errLoginUser = errLoginPass = "";
                autoSave();
                UI::FocusTextBox(loginUsername);
                toast.Show("Đã đăng xuất.", UI::TOAST_INFO);
                break;
            }
            case CONFIRM_DELETE_STATION: {
                if (sm.deleteStation(confirmTargetId1)) {
                    autoSave();
                    stationStatusMsg = "Đã xóa trạm sạc " + confirmTargetId1 + " thành công!";
                    toast.Show(stationStatusMsg, UI::TOAST_SUCCESS);
                } else {
                    stationStatusMsg = "Không thể xóa trạm vì đang có cổng đang phục vụ sạc!";
                    toast.Show(stationStatusMsg, UI::TOAST_ERROR);
                }
                break;
            }
            case CONFIRM_DELETE_PORT: {
                if (sm.deletePort(confirmTargetId1, confirmTargetId2)) {
                    autoSave();
                    stationStatusMsg = "Đã xóa cổng " + confirmTargetId2 + " (Trạm " + confirmTargetId1 + ") thành công!";
                    toast.Show(stationStatusMsg, UI::TOAST_SUCCESS);
                } else {
                    stationStatusMsg = "Không thể xóa cổng sạc đang phục vụ xe!";
                    toast.Show(stationStatusMsg, UI::TOAST_ERROR);
                }
                break;
            }
            case CONFIRM_DELETE_SWAP: {
                if (sm.deleteSwapStation(confirmTargetId1)) {
                    autoSave();
                    stationStatusMsg = "Đã xóa tủ đổi pin " + confirmTargetId1 + " thành công!";
                    toast.Show(stationStatusMsg, UI::TOAST_SUCCESS);
                }
                break;
            }
            case CONFIRM_DELETE_CUSTOMER: {
                if (sem.getActiveSession(confirmTargetId1) != nullptr) {
                    customerStatusMsg = "Không thể xóa khách hàng đang có phiên sạc hoạt động!";
                    toast.Show(customerStatusMsg, UI::TOAST_ERROR);
                } else if (sem.hasCustomerHistory(confirmTargetId1)) {
                    customerStatusMsg = "Không thể xóa khách hàng đã có lịch sử phiên sạc / hóa đơn!";
                    toast.Show(customerStatusMsg, UI::TOAST_ERROR);
                } else if (um.deleteCustomer(confirmTargetId1)) {
                    autoSave();
                    customerStatusMsg = "Đã xóa khách hàng " + confirmTargetId1 + " thành công!";
                    toast.Show(customerStatusMsg, UI::TOAST_SUCCESS);
                }
                break;
            }
            default: break;
        }
        pendingConfirm = CONFIRM_NONE;
    } else if (res == 2) {
        pendingConfirm = CONFIRM_NONE;
    }
}

// =====================================================================
// MÀN HÌNH ĐĂNG NHẬP HỆ THỐNG
// =====================================================================

/**
 * @brief Chức năng: Vẽ và xử lý tương tác cho màn hình Đăng nhập.
 *        Nhiệm vụ: Hiển thị ảnh nền thương hiệu Bách Khoa bên trái, thẻ nhập tài khoản/mật khẩu
 *        bên phải, kiểm tra rỗng, gọi UserManager::login và điều hướng tới Dashboard hoặc Menu khách hàng.
 */
void AppUI::DrawLogin() {
    float screenW = (float)GetScreenWidth();
    float screenH = (float)GetScreenHeight();

    float splitX = screenW * 0.50f;
    Color rightBg = Color{ 244, 247, 252, 255 };

    float fadeW = S(220.0f);
    float fadeStart = splitX - S(90.0f);
    float fadeEnd = fadeStart + fadeW;

    if (loginBgTexture.id != 0) {
        float tw = (float)loginBgTexture.width;
        float th = (float)loginBgTexture.height;
        float scale = fmaxf(fadeEnd / tw, screenH / th);
        float sw = fadeEnd / scale;
        float sh = screenH / scale;
        float sx = (tw - sw) / 2.0f;
        float sy = (th - sh) / 2.0f;

        DrawTexturePro(loginBgTexture, Rectangle{ sx, sy, sw, sh },
                       Rectangle{ 0, 0, fadeEnd, screenH }, Vector2{ 0, 0 }, 0.0f, WHITE);
        DrawRectangleGradientV(0, (int)(screenH * 0.52f), (int)fadeEnd, (int)(screenH * 0.48f) + 2,
                               Color{ 8, 15, 32, 0 }, Color{ 8, 15, 32, 225 });
    } else {
        DrawRectangleGradientV(0, 0, (int)fadeEnd, (int)screenH, PRIMARY, PRIMARY_DARK);
    }

    DrawRectangleGradientH((int)fadeStart, 0, (int)fadeW, (int)screenH,
                           Color{ rightBg.r, rightBg.g, rightBg.b, 0 }, rightBg);
    DrawRectangleGradientH((int)(fadeStart + fadeW * 0.45f), 0, (int)(fadeW * 0.55f), (int)screenH,
                           Color{ rightBg.r, rightBg.g, rightBg.b, 0 }, Color{ rightBg.r, rightBg.g, rightBg.b, 220 });
    DrawRectangle((int)fadeEnd - 1, 0, (int)(screenW - fadeEnd + 2), (int)screenH, rightBg);

    float availH = screenH - UI::HelpBarHeight();
    float leftPad = S(38.0f);
    float bottomY = availH - S(195.0f);

    Rectangle pillBadge = { leftPad, bottomY, S(216.0f), S(32.0f) };
    Theme::RoundRect(pillBadge, S(16.0f), PRIMARY);
    Theme::TextCenteredIn("PBL2 QUẢN LÝ TRẠM SẠC", pillBadge, S(13.0f), WHITE, BOLD);

    Theme::Text("TRẠM SẠC BÁCH KHOA", leftPad, bottomY + S(44.0f), S(35.0f), WHITE, BOLD);
    Theme::Text("54 Nguyễn Lương Bằng, P. Hòa Khánh Bắc,", leftPad, bottomY + S(92.0f), S(16.0f), WHITE, BOLD);
    Theme::Text("Q. Liên Chiểu, TP. Đà Nẵng", leftPad, bottomY + S(118.0f), S(15.0f), Color{ 226, 232, 240, 255 }, REGULAR);
    Theme::RoundRect(Rectangle{ leftPad, bottomY + S(150.0f), S(74.0f), S(4.5f) }, S(2.2f), PRIMARY_HOVER);

    float rightW = screenW - splitX;
    bool hasErrBanner = loginError && !loginErrorMsg.empty();

    float cardW = fmaxf(S(460.0f), screenW * 0.36f);
    if (cardW > rightW - S(48.0f)) cardW = rightW - S(48.0f);
    float cardH = hasErrBanner ? S(548.0f) : S(508.0f);

    float cardX = floorf(splitX + (rightW - cardW) * 0.46f);
    float cardY = floorf((availH - cardH) / 2.0f);
    if (cardY < S(24.0f)) cardY = S(24.0f);

    float haloPad = S(12.0f);
    Rectangle outerHalo = { cardX - haloPad, cardY - haloPad, cardW + 2.0f * haloPad, cardH + 2.0f * haloPad };
    Theme::Shadow(outerHalo, S(22.0f), 1.25f);
    Theme::RoundRect(outerHalo, S(22.0f), Color{ 255, 255, 255, 155 });
    Theme::RoundRectLines(outerHalo, S(22.0f), 1.2f, Color{ 226, 232, 240, 220 });

    Rectangle cardRect = { cardX, cardY, cardW, cardH };
    Theme::RoundRect(cardRect, S(16.0f), SURFACE);
    Theme::RoundRectLines(cardRect, S(16.0f), 1.2f, BORDER_SOFT);

    float padX = S(38.0f);
    float formX = cardX + padX;
    float formW = cardW - 2.0f * padX;
    float cy = cardY + S(38.0f);

    Theme::Text("Đăng nhập hệ thống", formX, cy, S(28.0f), TEXT, BOLD);
    cy += S(38.0f);
    Theme::Text("Trạm Sạc Xe Điện Bách Khoa – Đà Nẵng", formX, cy, S(15.5f), TEXT_SECONDARY, REGULAR);
    cy += S(40.0f);

    Theme::Text("Tên đăng nhập", formX, cy, S(15.5f), TEXT, BOLD);
    cy += S(25.0f);
    bool enterUser = UI::TextBox(Rectangle{ formX, cy, formW, S(48.0f) }, loginUsername, sizeof(loginUsername),
                                 "Nhập tên đăng nhập (vd: admin, khach1)",
                                 UI::TB_NONE, false, !errLoginUser.empty(), S(16.0f));
    cy += S(52.0f);
    if (!errLoginUser.empty()) UI::FieldError(formX, cy, errLoginUser);
    cy += S(16.0f);

    Theme::Text("Mật khẩu", formX, cy, S(15.5f), TEXT, BOLD);
    cy += S(25.0f);
    bool enterPass = UI::TextBox(Rectangle{ formX, cy, formW, S(48.0f) }, loginPassword, sizeof(loginPassword),
                                 "Nhập mật khẩu",
                                 UI::TB_PASSWORD, showLoginPassword, !errLoginPass.empty(), S(16.0f));
    cy += S(52.0f);
    if (!errLoginPass.empty()) {
        UI::FieldError(formX, cy, errLoginPass);
        cy += S(16.0f);
    } else {
        cy += S(6.0f);
    }

    UI::Checkbox(formX, cy, showLoginPassword, "Hiện mật khẩu", 15.0f);
    cy += S(38.0f);

    bool clickedLogin = UI::Button(Rectangle{ formX, cy, formW, S(50.0f) }, "Đăng nhập", UI::BTN_PRIMARY, false, S(17.5f));

    if (enterUser && strlen(loginPassword) == 0) {
        UI::FocusTextBox(loginPassword);
    } else if (clickedLogin || enterPass || (enterUser && strlen(loginPassword) > 0)) {
        errLoginUser = errLoginPass = loginErrorMsg = "";
        loginError = false;

        if (strlen(loginUsername) == 0) {
            errLoginUser = "Vui lòng nhập tên đăng nhập!";
            loginError = true;
            loginErrorMsg = "Vui lòng điền đầy đủ thông tin đăng nhập.";
        }
        if (strlen(loginPassword) == 0) {
            errLoginPass = "Vui lòng nhập mật khẩu!";
            loginError = true;
            loginErrorMsg = "Vui lòng điền đầy đủ thông tin đăng nhập.";
        }

        if (!loginError) {
            UI::ClearFocus();
            UI::ResetFocus();
            if (um.login(loginUsername, loginPassword)) {
                if (um.getLoggedInUser()->getRole() == ROLE_ADMIN) {
                    currentState = STATE_ADMIN_DASHBOARD;
                    toast.Show("Xin chào, Quản trị viên (" + um.getLoggedInUser()->getUsername() + ")!", UI::TOAST_SUCCESS);
                } else {
                    Customer* c = (Customer*)um.getLoggedInUser();
                    loadCustomerProfileFields(c);
                    toast.Show("Xin chào, " + c->getName() + "!", UI::TOAST_SUCCESS);
                    if (c && sem.getActiveSession(c->getId()) != nullptr) {
                        currentState = STATE_CUSTOMER_CHARGING;
                    } else {
                        customerTab = 0;
                        currentState = STATE_CUSTOMER_MENU;
                    }
                }
            } else {
                loginError = true;
                loginErrorMsg = "Sai tên đăng nhập hoặc mật khẩu!";
                toast.Show(loginErrorMsg, UI::TOAST_ERROR);
            }
        }
    }

    if (hasErrBanner) {
        Rectangle errRect = { formX, cy + S(60.0f), formW, S(36.0f) };
        Theme::RoundRect(errRect, S(8.0f), DANGER_SOFT);
        Theme::RoundRectLines(errRect, S(8.0f), 1.2f, DANGER);
        Theme::TextCenteredIn(loginErrorMsg, errRect, S(14.5f), DANGER, BOLD);
    }

    Rectangle footRect = { cardX, cardY + cardH - S(38.0f), cardW, S(24.0f) };
    Theme::TextCenteredIn("Đồ án PBL2: Lập trình hướng đối tượng (OOP) • Khoa CNTT", footRect, S(13.5f), TEXT_MUTED, REGULAR);
}
