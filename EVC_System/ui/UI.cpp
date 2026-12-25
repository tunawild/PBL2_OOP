#include "UI.h"
#include <cstring>
#include <iostream>
#include <algorithm>
#include <ctime>
#include <cmath>
#include <cstdlib>

using namespace std;
using namespace Theme;

// =====================================================================
// CAC HAM TIEN ICH DINH DANG CHUOI TIENG VIET & SO TIEN / THOI GIAN
// =====================================================================

namespace UIHelpers {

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

    string formatTime(long long ts) {
        if (ts <= 0) return "--:--";
        time_t t = (time_t)ts;
        struct tm* tm_info = localtime(&t);
        if (!tm_info) return "--:--";
        char buf[32];
        strftime(buf, sizeof(buf), "%d/%m/%Y %H:%M", tm_info);
        return string(buf);
    }

    float drawPortStatusBadge(float x, float y, PortStatus st) {
        float fs = S(13.5f);
        switch (st) {
            case AVAILABLE:   return UI::Badge(x, y, "Trống", SUCCESS, SUCCESS_SOFT, fs);
            case OCCUPIED:    return UI::Badge(x, y, "Đang sạc", DANGER, DANGER_SOFT, fs);
            case MAINTENANCE: return UI::Badge(x, y, "Bảo trì", WARNING, WARNING_SOFT, fs);
            default:          return UI::Badge(x, y, "Lỗi", DANGER, DANGER_SOFT, fs);
        }
    }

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
// OOP5 & OOP6: PHAN CAP KE THUA DA HINH CAC MAN HINH (ISCREEN)
// - IScreen (Truu tuong)
//   +-- LoginScreen
//   +-- AdminScreenBase (Ke thua nhieu muc: dung chung phim tat F1-F5, F10)
//   |     +-- AdminDashboardScreen, AdminStationsScreen, AdminMapScreen,
//   |         AdminCustomersScreen, AdminInvoicesScreen
//   +-- CustomerMenuScreen, CustomerChargingScreen, CustomerReceiptScreen
// =====================================================================

struct AppUI::Screens {

    class LoginScreen : public IScreen {
    private:
        AppUI& app;
    public:
        explicit LoginScreen(AppUI& a) : app(a) {}
        void draw() override { app.DrawLogin(); }
        string getHelpText() const override {
            return "↑↓ / Tab: Chuyển ô  •  Enter / Space: Chọn & Đăng nhập  •  Ctrl+Backspace: Xóa nhanh ô nhập";
        }
    };

    class AdminScreenBase : public IScreen {
    protected:
        AppUI& app;
    public:
        explicit AdminScreenBase(AppUI& a) : app(a) {}

        void handleShortcuts() override {
            if (IsKeyPressed(KEY_F1)) {
                app.currentState = STATE_ADMIN_DASHBOARD;
                UI::ResetFocus();
            } else if (IsKeyPressed(KEY_F2)) {
                app.currentState = STATE_ADMIN_STATIONS;
                app.ClearStationForms();
                app.stationStatusMsg = "";
                UI::ResetFocus();
            } else if (IsKeyPressed(KEY_F3)) {
                app.currentState = STATE_ADMIN_MAP;
                UI::ResetFocus();
            } else if (IsKeyPressed(KEY_F4)) {
                app.currentState = STATE_ADMIN_CUSTOMERS;
                app.showAddCustomerForm = false;
                app.showEditCustomerForm = false;
                app.customerStatusMsg = "";
                UI::ResetFocus();
            } else if (IsKeyPressed(KEY_F5)) {
                app.currentState = STATE_ADMIN_INVOICES;
                UI::ResetFocus();
            } else if (IsKeyPressed(KEY_F10)) {
                app.AskConfirm(CONFIRM_LOGOUT, "Xác nhận đăng xuất",
                               "Bạn có chắc chắn muốn đăng xuất khỏi tài khoản Quản trị viên không?",
                               "Đăng xuất");
            }
        }

        string getHelpText() const override {
            return "↑↓←→ / Tab: Di chuyển  •  Enter/Space: Chọn  •  PgUp/PgDn: Cuộn  •  F1-F5: Chuyển mục  •  F10: Đăng xuất  •  Esc: Đóng form";
        }
    };

    class AdminDashboardScreen : public AdminScreenBase {
    public:
        explicit AdminDashboardScreen(AppUI& a) : AdminScreenBase(a) {}
        void draw() override { app.DrawAdminDashboard(); }
    };

    class AdminStationsScreen : public AdminScreenBase {
    public:
        explicit AdminStationsScreen(AppUI& a) : AdminScreenBase(a) {}
        void draw() override { app.DrawAdminStations(); }
        void handleShortcuts() override {
            AdminScreenBase::handleShortcuts();
            if (IsKeyPressed(KEY_ESCAPE) &&
                (app.showAddStationForm || app.showEditStationForm || app.showAddSwapForm ||
                 app.showEditSwapForm || app.showAddPortForm || app.showEditPortPriceForm || app.showApiSyncPanel)) {
                app.ClearStationForms();
                app.showApiSyncPanel = false;
                UI::ResetFocus();
            }
        }
    };

    class AdminMapScreen : public AdminScreenBase {
    public:
        explicit AdminMapScreen(AppUI& a) : AdminScreenBase(a) {}
        void draw() override { app.DrawAdminMap(); }
        bool usesMapKeyboard() const override { return true; }
        string getHelpText() const override {
            return app.mapPickLocationMode
                ? "↑↓←→ / WASD: Di chuyển tâm ngắm  •  +/-: Zoom  •  Enter / Space: Đặt vị trí xuất phát  •  Esc: Hủy"
                : "WASD: Di chuyển bản đồ  •  +/-: Zoom  •  [/]: Đổi trạm  •  L: Định vị  •  P: Đặt vị trí  •  N: Gần nhất  •  ↑↓←→/Tab: Chọn nút";
        }
    };

    class AdminCustomersScreen : public AdminScreenBase {
    public:
        explicit AdminCustomersScreen(AppUI& a) : AdminScreenBase(a) {}
        void draw() override { app.DrawAdminCustomers(); }
        void handleShortcuts() override {
            AdminScreenBase::handleShortcuts();
            if (IsKeyPressed(KEY_ESCAPE) && (app.showAddCustomerForm || app.showEditCustomerForm)) {
                app.showAddCustomerForm = false;
                app.showEditCustomerForm = false;
                UI::ResetFocus();
            }
        }
    };

    class AdminInvoicesScreen : public AdminScreenBase {
    public:
        explicit AdminInvoicesScreen(AppUI& a) : AdminScreenBase(a) {}
        void draw() override { app.DrawAdminInvoices(); }
    };

    class CustomerMenuScreen : public IScreen {
    private:
        AppUI& app;
    public:
        explicit CustomerMenuScreen(AppUI& a) : app(a) {}
        void draw() override { app.DrawCustomerMenu(); }
        bool usesMapKeyboard() const override { return app.customerTab == 3; }

        void handleShortcuts() override {
            auto switchTab = [&](int tabIdx) {
                app.customerTab = tabIdx;
                app.customerErrorMsg = "";
                app.customerSuccessMsg = "";
                if (tabIdx == 2) app.loadCustomerProfileFields((Customer*)app.um.getLoggedInUser());
                UI::ResetFocus();
            };
            if (IsKeyPressed(KEY_F1)) switchTab(0);
            else if (IsKeyPressed(KEY_F2)) switchTab(3);
            else if (IsKeyPressed(KEY_F3)) switchTab(1);
            else if (IsKeyPressed(KEY_F4)) switchTab(2);
            else if (IsKeyPressed(KEY_F10)) {
                app.AskConfirm(CONFIRM_LOGOUT, "Xác nhận đăng xuất",
                               "Bạn có chắc chắn muốn đăng xuất khỏi tài khoản Khách hàng không?",
                               "Đăng xuất");
            }
        }

        string getHelpText() const override {
            if (app.customerTab == 3) {
                return app.mapPickLocationMode
                    ? "↑↓←→ / WASD: Di chuyển tâm ngắm  •  +/-: Zoom  •  Enter / Space: Đặt vị trí xuất phát  •  Esc: Hủy"
                    : "WASD: Di chuyển bản đồ  •  +/-: Zoom  •  [/]: Đổi trạm  •  L: Định vị  •  P: Đặt vị trí  •  N: Gần nhất  •  ↑↓←→/Tab: Chọn nút";
            }
            return "↑↓←→ / Tab: Di chuyển  •  Enter/Space: Chọn  •  PgUp/PgDn: Cuộn  •  F1-F4: Chuyển mục  •  F10: Đăng xuất";
        }
    };

    class CustomerChargingScreen : public IScreen {
    private:
        AppUI& app;
    public:
        explicit CustomerChargingScreen(AppUI& a) : app(a) {}
        void draw() override { app.DrawCustomerCharging(); }
        string getHelpText() const override { return "Enter / Space: Dừng sạc & Thanh toán"; }
    };

    class CustomerReceiptScreen : public IScreen {
    private:
        AppUI& app;
    public:
        explicit CustomerReceiptScreen(AppUI& a) : app(a) {}
        void draw() override { app.DrawCustomerReceipt(); }
        void handleShortcuts() override {
            if (IsKeyPressed(KEY_ESCAPE)) {
                app.currentState = STATE_CUSTOMER_MENU;
                UI::ResetFocus();
            }
        }
        string getHelpText() const override { return "Enter / Space / Esc: Quay lại trang chính"; }
    };

};

// =====================================================================
// CAI DAT CONSTRUCTOR, DESTRUCTOR (RAII) VA KHOI TAO APP UI
// =====================================================================

AppUI::AppUI(UserManager& u, StationManager& s, SessionManager& se)
    : um(u), sm(s), sem(se), currentState(STATE_LOGIN),
      showLoginPassword(false), loginError(false), loginErrorMsg(""), errLoginUser(""), errLoginPass(""),
      scrollAdminDashboard(0.0f), scrollAdminStations(0.0f), scrollAdminCustomers(0.0f),
      scrollAdminInvoices(0.0f), scrollCustomerStations(0.0f), scrollCustomerInvoices(0.0f),
      customerBalanceSortState(0),
      stationStatusMsg(""), showAddStationForm(false), errStationName(""), errStationAddress(""),
      showEditStationForm(false), editStationId(""),
      showAddSwapForm(false), showEditSwapForm(false), editSwapStationId(""),
      errSwapName(""), errSwapAddress(""), errSwapSlots(""), errSwapFee(""),
      targetStationIdForPort(""), selectedPortType(0), showAddPortForm(false), errPortPower(""), errPortPrice(""),
      showEditPortPriceForm(false), editPortStationId(""), editPortId(""),
      showAddCustomerForm(false), newCustVehicleType(0), customerStatusMsg(""),
      errCustUsername(""), errCustPassword(""), errCustName(""), errCustBattery(""), errCustBalance(""),
      showEditCustomerForm(false), editCustId(""), editCustVehicleType(0),
      showTopupModal(false), topupTargetCustomerId(""), adminTopupMsg(""),
      customerTab(0), customerErrorMsg(""), customerSuccessMsg(""),
      custProfileVehicleType(0),
      errProfileName(""), errProfileBattery(""), errProfileBatPct(""), errOldPass(""), errNewPass(""),
      receiptInvoiceId(""), receiptStationName(""), receiptPortId(""), receiptKWh(0.0f), receiptCost(0.0f),
      receiptRemainingBal(0.0f), receiptFinalBatPct(0.0f), receiptStopReason(""),
      mapFrameCounter(0), mapEntriesCacheReady(false), cachedMapStationVersion(0),
      cachedMapUserLat(0.0), cachedMapUserLon(0.0), cachedMapEntriesSeq(0),
      cachedMapSearchKey(""), cachedMapFilterSeq(0),
      mapCenterLat(16.0650), mapCenterLon(108.1950), mapZoom(13),
      mapPickLocationMode(false), mapAutoLocated(false),
      selectedMapStationId(""), selectedMapIsSwap(false), activeRouteStationId(""),
      scrollMapList(0.0f), showApiSyncPanel(false),
      pendingConfirm(CONFIRM_NONE), confirmTitle(""), confirmMessage(""), confirmOkLabel(""),
      confirmTargetId1(""), confirmTargetId2("")
{
    loginBgTexture.id = 0;

    // Khoi tao bang man hinh da hinh (OOP6 Polymorphism)
    screens[STATE_LOGIN]             = new Screens::LoginScreen(*this);
    screens[STATE_ADMIN_DASHBOARD]   = new Screens::AdminDashboardScreen(*this);
    screens[STATE_ADMIN_STATIONS]    = new Screens::AdminStationsScreen(*this);
    screens[STATE_ADMIN_MAP]         = new Screens::AdminMapScreen(*this);
    screens[STATE_ADMIN_CUSTOMERS]   = new Screens::AdminCustomersScreen(*this);
    screens[STATE_ADMIN_INVOICES]    = new Screens::AdminInvoicesScreen(*this);
    screens[STATE_CUSTOMER_MENU]     = new Screens::CustomerMenuScreen(*this);
    screens[STATE_CUSTOMER_CHARGING] = new Screens::CustomerChargingScreen(*this);
    screens[STATE_CUSTOMER_RECEIPT]  = new Screens::CustomerReceiptScreen(*this);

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
    zeroBuf(custProfileBatPct, sizeof(custProfileBatPct));
    zeroBuf(custOldPassword, sizeof(custOldPassword));
    zeroBuf(custNewPassword, sizeof(custNewPassword));

    strcpy(newPortPower, "22");
    strcpy(newPortPrice, "3500");
    strcpy(swapStationSlots, "10");
    strcpy(swapStationFee, "25000");
    strcpy(newCustBattery, "80");
    strcpy(newCustBalance, "500000");
    strcpy(adminTopupAmount, "100000");
}

AppUI::~AppUI() {
    for (int i = 0; i < STATE_COUNT; ++i) {
        delete screens[i];
        screens[i] = nullptr;
    }
    MapService::shutdown();
    UnloadTileCache();
    Theme::UnloadFonts();
    if (loginBgTexture.id != 0) {
        UnloadTexture(loginBgTexture);
        loginBgTexture.id = 0;
    }
}

void AppUI::Init() {
    Theme::LoadFonts();
    MapService::init();
    // Tu dong kiem tra ban Raylib tren may hien tai co ho tro giai ma .jpg khong
    if (FileExists("assets/login_bg.jpg")) {
        Image jpgProbe = LoadImage("assets/login_bg.jpg");
        if (jpgProbe.data != nullptr) {
            UnloadImage(jpgProbe);
            MapService::setPreferPngTiles(false);
        } else {
            MapService::setPreferPngTiles(true);
        }
    }
    MapService::requestCurrentLocationAsync();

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

void AppUI::ClearStationForms() {
    showAddStationForm = false;
    showEditStationForm = false;
    showAddSwapForm = false;
    showEditSwapForm = false;
    showAddPortForm = false;
    showEditPortPriceForm = false;
    errStationName = errStationAddress = "";
    errSwapName = errSwapAddress = errSwapSlots = errSwapFee = "";
    errPortPower = errPortPrice = "";
}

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

void AppUI::loadCustomerProfileFields(Customer* c) {
    if (!c) return;
    strncpy(custProfileName, c->getName().c_str(), sizeof(custProfileName) - 1);
    strncpy(custProfilePhone, c->getPhone().c_str(), sizeof(custProfilePhone) - 1);
    strncpy(custProfilePlate, c->getLicensePlate().c_str(), sizeof(custProfilePlate) - 1);
    strncpy(custProfileCarModel, c->getCarModel().c_str(), sizeof(custProfileCarModel) - 1);
    snprintf(custProfileBattery, sizeof(custProfileBattery), "%.1f", c->getBatteryCapacity());
    snprintf(custProfileBatPct, sizeof(custProfileBatPct), "%.0f", c->getBatteryPercent());
    custProfileVehicleType = (int)c->getVehicleType();
    memset(custOldPassword, 0, sizeof(custOldPassword));
    memset(custNewPassword, 0, sizeof(custNewPassword));
    errProfileName = errProfileBattery = errProfileBatPct = errOldPass = errNewPass = "";
}

void AppUI::DrawVerticalScrollbar(Rectangle viewArea, float contentHeight, float& scrollOffset) {
    UI::ScrollArea(viewArea, contentHeight, scrollOffset);
}

void AppUI::DrawTextUI(const string& text, float posX, float posY, float fontSize, Color color) {
    Theme::Text(text, posX, posY, fontSize, color, Theme::REGULAR);
}

void AppUI::DrawTextUICentered(const string& text, float posY, float fontSize, Color color) {
    float tw = Theme::TextWidth(text, fontSize, Theme::BOLD);
    float posX = ((float)GetScreenWidth() - tw) / 2.0f;
    Theme::Text(text, posX, posY, fontSize, color, Theme::BOLD);
}

// =====================================================================
// VONG LAP VE CHINH - DIEU PHOI DA HINH QUA ISCREEN* (OOP6 POLYMORPHISM)
// =====================================================================

void AppUI::UpdateDrawFrame() {
    BeginDrawing();
    ClearBackground(Theme::BG);

    IScreen* screen = screens[currentState];
    if (!screen->usesMapKeyboard()) {
        mapPickLocationMode = false;
        UI::SetArrowNavEnabled(true);
    } else {
        UI::SetArrowNavEnabled(!mapPickLocationMode);
    }

    UI::BeginFrame();

    bool modalOpen = (showTopupModal || pendingConfirm != CONFIRM_NONE);
    UI::SetInputEnabled(!modalOpen);
    PollMapAsyncEvents();

    if (!modalOpen) {
        screen->handleShortcuts();
    }

    // Goi da hinh dung man hinh hien tai (co the vua chuyen trang thai qua phim tat)
    screens[currentState]->draw();

    UI::SetInputEnabled(true);

    if (showTopupModal) DrawAdminTopupModal();
    if (pendingConfirm != CONFIRM_NONE) DrawConfirmModal();

    // Thanh huong dan phim tat theo ngu canh (lay da hinh tu IScreen::getHelpText)
    string helpText;
    if (pendingConfirm != CONFIRM_NONE) {
        helpText = "←→ / Tab: Chọn nút  •  Enter / Space: Xác nhận  •  Esc: Hủy bỏ";
    } else if (showTopupModal) {
        helpText = "↑↓←→ / Tab: Chọn mệnh giá hoặc ô nhập  •  Enter: Nạp tiền  •  Esc: Đóng hộp thoại";
    } else {
        helpText = screens[currentState]->getHelpText();
    }
    UI::DrawHelpBar(helpText);

    toast.Draw();
    UI::EndFrame();
    EndDrawing();
}

// =====================================================================
// HOP THOAI XAC NHAN THAO TAC NGUY HIEM (XOA / DANG XUAT)
// =====================================================================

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
// 1. MAN HINH DANG NHAP (THIET KE GIONG HINH THAM CHIEU BACH KHOA)
// =====================================================================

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
