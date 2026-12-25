#include "UI.h"
#include <cstring>
#include <iostream>
#include <algorithm>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <cmath>
#include <cstdlib>

using namespace std;
using namespace Theme;

// =====================================================================
// CAC HAM HO TRO DINH DANG CHUOI TIENG VIET & SO TIEN / THOI GIAN
// =====================================================================

static string formatMoney(float amount) {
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

static string formatTime(long long ts) {
    if (ts <= 0) return "--:--";
    time_t t = (time_t)ts;
    struct tm* tm_info = localtime(&t);
    if (!tm_info) return "--:--";
    char buf[32];
    strftime(buf, sizeof(buf), "%d/%m/%Y %H:%M", tm_info);
    return string(buf);
}

// Ve nhan trang thai cong sac theo phong cach mau tham chieu:
// Trong = Xanh la, Dang sac = Do/Xanh, Bao tri = Cam
static float drawPortStatusBadge(float x, float y, PortStatus st) {
    float fs = S(13.5f);
    switch (st) {
        case AVAILABLE:
            return UI::Badge(x, y, "Trống", SUCCESS, SUCCESS_SOFT, fs);
        case OCCUPIED:
            return UI::Badge(x, y, "Đang sạc", DANGER, DANGER_SOFT, fs);
        case MAINTENANCE:
            return UI::Badge(x, y, "Bảo trì", WARNING, WARNING_SOFT, fs);
        default:
            return UI::Badge(x, y, "Lỗi", DANGER, DANGER_SOFT, fs);
    }
}

static Color portStatusColor(PortStatus st) {
    switch (st) {
        case AVAILABLE:   return SUCCESS;
        case OCCUPIED:    return DANGER;
        case MAINTENANCE: return WARNING;
        default:          return DANGER;
    }
}

// =====================================================================
// CAI DAT CONSTRUCTOR VA KHOI TAO APP UI
// =====================================================================

AppUI::AppUI(UserManager& u, StationManager& s, SessionManager& se)
    : um(u), sm(s), sem(se), currentState(STATE_LOGIN),
      loginUsernameActive(false), loginPasswordActive(false), showLoginPassword(false),
      loginError(false), loginErrorMsg(""), errLoginUser(""), errLoginPass(""),
      scrollAdminDashboard(0.0f), scrollAdminStations(0.0f), scrollAdminCustomers(0.0f),
      scrollAdminInvoices(0.0f), scrollCustomerStations(0.0f), scrollCustomerInvoices(0.0f),
      adminMenuSelected(0), customerBalanceSortState(0),
      activeStationName(false), activeStationAddress(false), stationStatusMsg(""), showAddStationForm(false),
      errStationName(""), errStationAddress(""),
      showEditStationForm(false), editStationId(""), activeEditStationName(false), activeEditStationAddress(false),
      showAddSwapForm(false), showEditSwapForm(false), editSwapStationId(""), activeSwapField(0),
      errSwapName(""), errSwapAddress(""), errSwapSlots(""), errSwapFee(""),
      targetStationIdForPort(""), selectedPortType(0), activePortPower(false), activePortPrice(false), showAddPortForm(false),
      errPortPower(""), errPortPrice(""),
      showEditPortPriceForm(false), editPortStationId(""), editPortId(""), activeEditPortPrice(false),
      activeCustomerSearch(false), showAddCustomerForm(false), newCustVehicleType(0), activeCustField(0), customerStatusMsg(""),
      errCustUsername(""), errCustPassword(""), errCustName(""), errCustBattery(""), errCustBalance(""),
      showEditCustomerForm(false), editCustId(""), editCustVehicleType(0), activeEditCustField(0),
      activeInvoiceSearch(false),
      showTopupModal(false), topupTargetCustomerId(""), activeAdminTopup(false), adminTopupMsg(""),
      customerTab(0), customerErrorMsg(""), customerSuccessMsg(""),
      custProfileVehicleType(0), activeCustProfileField(0),
      errProfileName(""), errProfileBattery(""), errProfileBatPct(""), errOldPass(""), errNewPass(""),
      receiptInvoiceId(""), receiptStationName(""), receiptPortId(""), receiptKWh(0.0f), receiptCost(0.0f),
      receiptRemainingBal(0.0f), receiptFinalBatPct(0.0f), receiptStopReason(""),
      mapFrameCounter(0), mapCenterLat(16.0650), mapCenterLon(108.1950), mapZoom(13),
      mapPickLocationMode(false), mapAutoLocated(false),
      selectedMapStationId(""), selectedMapIsSwap(false), activeRouteStationId(""),
      scrollMapList(0.0f), showApiSyncPanel(false), selectedSyncRegion(0),
      pendingConfirm(CONFIRM_NONE), confirmTitle(""), confirmMessage(""), confirmOkLabel(""),
      confirmTargetId1(""), confirmTargetId2("")
{
    uiFont.texture.id = 0;
    loginBgTexture.id = 0;
    memset(mapSearch, 0, sizeof(mapSearch));

    memset(loginUsername, 0, sizeof(loginUsername));
    memset(loginPassword, 0, sizeof(loginPassword));
    memset(newStationName, 0, sizeof(newStationName));
    memset(newStationAddress, 0, sizeof(newStationAddress));
    memset(editStationName, 0, sizeof(editStationName));
    memset(editStationAddress, 0, sizeof(editStationAddress));
    memset(swapStationName, 0, sizeof(swapStationName));
    memset(swapStationAddress, 0, sizeof(swapStationAddress));
    memset(swapStationSlots, 0, sizeof(swapStationSlots));
    memset(swapStationFee, 0, sizeof(swapStationFee));
    memset(newPortPower, 0, sizeof(newPortPower));
    memset(newPortPrice, 0, sizeof(newPortPrice));
    memset(editPortPriceBuf, 0, sizeof(editPortPriceBuf));
    memset(customerSearch, 0, sizeof(customerSearch));
    memset(newCustUsername, 0, sizeof(newCustUsername));
    memset(newCustPassword, 0, sizeof(newCustPassword));
    memset(newCustName, 0, sizeof(newCustName));
    memset(newCustPhone, 0, sizeof(newCustPhone));
    memset(newCustPlate, 0, sizeof(newCustPlate));
    memset(newCustCarModel, 0, sizeof(newCustCarModel));
    memset(newCustBattery, 0, sizeof(newCustBattery));
    memset(newCustBalance, 0, sizeof(newCustBalance));
    memset(editCustName, 0, sizeof(editCustName));
    memset(editCustPhone, 0, sizeof(editCustPhone));
    memset(editCustPlate, 0, sizeof(editCustPlate));
    memset(editCustCarModel, 0, sizeof(editCustCarModel));
    memset(editCustBattery, 0, sizeof(editCustBattery));
    memset(editCustBatPct, 0, sizeof(editCustBatPct));
    memset(editCustPassword, 0, sizeof(editCustPassword));
    memset(invoiceSearch, 0, sizeof(invoiceSearch));
    memset(adminTopupAmount, 0, sizeof(adminTopupAmount));
    memset(custProfileName, 0, sizeof(custProfileName));
    memset(custProfilePhone, 0, sizeof(custProfilePhone));
    memset(custProfilePlate, 0, sizeof(custProfilePlate));
    memset(custProfileCarModel, 0, sizeof(custProfileCarModel));
    memset(custProfileBattery, 0, sizeof(custProfileBattery));
    memset(custProfileBatPct, 0, sizeof(custProfileBatPct));
    memset(custOldPassword, 0, sizeof(custOldPassword));
    memset(custNewPassword, 0, sizeof(custNewPassword));

    strcpy(newPortPower, "22");
    strcpy(newPortPrice, "3500");
    strcpy(swapStationSlots, "10");
    strcpy(swapStationFee, "25000");
    strcpy(newCustBattery, "80");
    strcpy(newCustBalance, "500000");
    strcpy(adminTopupAmount, "100000");
}

AppUI::~AppUI() {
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
    uiFont = Theme::GetFont(Theme::REGULAR, S(Theme::FS_BODY));
    MapService::init();
    // Tu dong kiem tra ban Raylib tren may hien tai co ho tro giai ma .jpg khong
    // Neu KHONG (VD: ban Raylib tat SUPPORT_FILEFORMAT_JPG), tu dong dung 100% tile PNG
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
        if (loginBgTexture.id != 0) {
            SetTextureFilter(loginBgTexture, TEXTURE_FILTER_BILINEAR);
        }
    } else if (FileExists("assets/login_bg.jpg")) {
        loginBgTexture = LoadTexture("assets/login_bg.jpg");
        if (loginBgTexture.id != 0) {
            SetTextureFilter(loginBgTexture, TEXTURE_FILTER_BILINEAR);
        }
    }

    // Tu dong focus o Ten dang nhap khi khoi dong
    UI::FocusTextBox(loginUsername);
}

void AppUI::ClearStationForms() {
    showAddStationForm = false;
    showEditStationForm = false;
    showAddSwapForm = false;
    showEditSwapForm = false;
    showAddPortForm = false;
    showEditPortPriceForm = false;
    errStationName = "";
    errStationAddress = "";
    errSwapName = "";
    errSwapAddress = "";
    errSwapSlots = "";
    errSwapFee = "";
    errPortPower = "";
    errPortPrice = "";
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
    errProfileName = "";
    errProfileBattery = "";
    errProfileBatPct = "";
    errOldPass = "";
    errNewPass = "";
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

void AppUI::UpdateDrawFrame() {
    BeginDrawing();
    ClearBackground(Theme::BG);

    bool onMapScreen = (currentState == STATE_ADMIN_MAP) ||
                       (currentState == STATE_CUSTOMER_MENU && customerTab == 3);
    if (!onMapScreen) {
        mapPickLocationMode = false;
        UI::SetArrowNavEnabled(true);
    } else {
        UI::SetArrowNavEnabled(!mapPickLocationMode);
    }

    UI::BeginFrame();

    bool modalOpen = (showTopupModal || pendingConfirm != CONFIRM_NONE);
    UI::SetInputEnabled(!modalOpen);
    PollMapAsyncEvents();

    // --- Phim tat chuyen man hinh nhanh (F1-F5, F10 Dang xuat, Esc dong form) ---
    if (!modalOpen) {
        bool isAdminState = (currentState >= STATE_ADMIN_DASHBOARD && currentState <= STATE_ADMIN_INVOICES);
        if (isAdminState) {
            if (IsKeyPressed(KEY_F1)) {
                currentState = STATE_ADMIN_DASHBOARD;
                UI::ResetFocus();
            } else if (IsKeyPressed(KEY_F2)) {
                currentState = STATE_ADMIN_STATIONS;
                ClearStationForms();
                stationStatusMsg = "";
                UI::ResetFocus();
            } else if (IsKeyPressed(KEY_F3)) {
                currentState = STATE_ADMIN_MAP;
                UI::ResetFocus();
            } else if (IsKeyPressed(KEY_F4)) {
                currentState = STATE_ADMIN_CUSTOMERS;
                showAddCustomerForm = false;
                showEditCustomerForm = false;
                customerStatusMsg = "";
                UI::ResetFocus();
            } else if (IsKeyPressed(KEY_F5)) {
                currentState = STATE_ADMIN_INVOICES;
                UI::ResetFocus();
            } else if (IsKeyPressed(KEY_F10)) {
                AskConfirm(CONFIRM_LOGOUT, "Xác nhận đăng xuất",
                           "Bạn có chắc chắn muốn đăng xuất khỏi tài khoản Quản trị viên không?",
                           "Đăng xuất");
            } else if (IsKeyPressed(KEY_ESCAPE) && !mapPickLocationMode) {
                if (currentState == STATE_ADMIN_STATIONS &&
                    (showAddStationForm || showEditStationForm || showAddSwapForm ||
                     showEditSwapForm || showAddPortForm || showEditPortPriceForm || showApiSyncPanel)) {
                    ClearStationForms();
                    showApiSyncPanel = false;
                    UI::ResetFocus();
                } else if (currentState == STATE_ADMIN_CUSTOMERS &&
                           (showAddCustomerForm || showEditCustomerForm)) {
                    showAddCustomerForm = false;
                    showEditCustomerForm = false;
                    UI::ResetFocus();
                }
            }
        } else if (currentState == STATE_CUSTOMER_MENU) {
            if (IsKeyPressed(KEY_F1)) {
                customerTab = 0;
                customerErrorMsg = "";
                customerSuccessMsg = "";
                UI::ResetFocus();
            } else if (IsKeyPressed(KEY_F2)) {
                customerTab = 3;
                customerErrorMsg = "";
                customerSuccessMsg = "";
                UI::ResetFocus();
            } else if (IsKeyPressed(KEY_F3)) {
                customerTab = 1;
                customerErrorMsg = "";
                customerSuccessMsg = "";
                UI::ResetFocus();
            } else if (IsKeyPressed(KEY_F4)) {
                customerTab = 2;
                customerErrorMsg = "";
                customerSuccessMsg = "";
                loadCustomerProfileFields((Customer*)um.getLoggedInUser());
                UI::ResetFocus();
            } else if (IsKeyPressed(KEY_F10)) {
                AskConfirm(CONFIRM_LOGOUT, "Xác nhận đăng xuất",
                           "Bạn có chắc chắn muốn đăng xuất khỏi tài khoản Khách hàng không?",
                           "Đăng xuất");
            }
        } else if (currentState == STATE_CUSTOMER_RECEIPT) {
            if (IsKeyPressed(KEY_ESCAPE)) {
                currentState = STATE_CUSTOMER_MENU;
                UI::ResetFocus();
            }
        }
    }

    switch (currentState) {
        case STATE_LOGIN:             DrawLogin(); break;
        case STATE_ADMIN_DASHBOARD:   DrawAdminDashboard(); break;
        case STATE_ADMIN_STATIONS:    DrawAdminStations(); break;
        case STATE_ADMIN_MAP:         DrawAdminMap(); break;
        case STATE_ADMIN_CUSTOMERS:   DrawAdminCustomers(); break;
        case STATE_ADMIN_INVOICES:    DrawAdminInvoices(); break;
        case STATE_CUSTOMER_MENU:     DrawCustomerMenu(); break;
        case STATE_CUSTOMER_CHARGING: DrawCustomerCharging(); break;
        case STATE_CUSTOMER_RECEIPT:  DrawCustomerReceipt(); break;
    }

    UI::SetInputEnabled(true);

    if (showTopupModal) {
        DrawAdminTopupModal();
    }
    if (pendingConfirm != CONFIRM_NONE) {
        DrawConfirmModal();
    }

    // Thanh huong dan phim tat theo ngu canh o day cua so
    string helpText;
    bool curOnMap = (currentState == STATE_ADMIN_MAP) ||
                    (currentState == STATE_CUSTOMER_MENU && customerTab == 3);
    if (pendingConfirm != CONFIRM_NONE) {
        helpText = "←→ / Tab: Chọn nút  •  Enter / Space: Xác nhận  •  Esc: Hủy bỏ";
    } else if (showTopupModal) {
        helpText = "↑↓←→ / Tab: Chọn mệnh giá hoặc ô nhập  •  Enter: Nạp tiền  •  Esc: Đóng hộp thoại";
    } else if (currentState == STATE_LOGIN) {
        helpText = "↑↓ / Tab: Chuyển ô  •  Enter / Space: Chọn & Đăng nhập  •  Ctrl+Backspace: Xóa nhanh ô nhập";
    } else if (currentState == STATE_CUSTOMER_CHARGING) {
        helpText = "Enter / Space: Dừng sạc & Thanh toán";
    } else if (currentState == STATE_CUSTOMER_RECEIPT) {
        helpText = "Enter / Space / Esc: Quay lại trang chính";
    } else if (curOnMap && mapPickLocationMode) {
        helpText = "↑↓←→ / WASD: Di chuyển tâm ngắm  •  +/-: Zoom  •  Enter / Space: Đặt vị trí xuất phát  •  Esc: Hủy";
    } else if (curOnMap) {
        helpText = "WASD: Di chuyển bản đồ  •  +/-: Zoom  •  [/]: Đổi trạm  •  L: Định vị  •  P: Đặt vị trí  •  N: Gần nhất  •  ↑↓←→/Tab: Chọn nút";
    } else if (currentState >= STATE_ADMIN_DASHBOARD && currentState <= STATE_ADMIN_INVOICES) {
        helpText = "↑↓←→ / Tab: Di chuyển  •  Enter/Space: Chọn  •  PgUp/PgDn: Cuộn  •  F1-F5: Chuyển mục  •  F10: Đăng xuất  •  Esc: Đóng form";
    } else {
        helpText = "↑↓←→ / Tab: Di chuyển  •  Enter/Space: Chọn  •  PgUp/PgDn: Cuộn  •  F1-F4: Chuyển mục  •  F10: Đăng xuất";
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
                loginErrorMsg = "";
                errLoginUser = "";
                errLoginPass = "";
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
// 1. MAN HINH DANG NHAP (THIET KE GIONG HINH THAM CHIEU BÁCH KHOA)
// =====================================================================

void AppUI::DrawLogin() {
    float screenW = (float)GetScreenWidth();
    float screenH = (float)GetScreenHeight();

    float splitX = screenW * 0.50f;
    Color rightBg = Color{ 244, 247, 252, 255 };

    float fadeW = S(220.0f);
    float fadeStart = splitX - S(90.0f);
    float fadeEnd = fadeStart + fadeW;

    // --- Vung ben trai: Anh toa nha truong Bach Khoa + Gradient chuyen muot ---
    if (loginBgTexture.id != 0) {
        float tw = (float)loginBgTexture.width;
        float th = (float)loginBgTexture.height;
        float scale = fmaxf(fadeEnd / tw, screenH / th);
        float sw = fadeEnd / scale;
        float sh = screenH / scale;
        float sx = (tw - sw) / 2.0f;
        float sy = (th - sh) / 2.0f;

        Rectangle sourceRec = { sx, sy, sw, sh };
        Rectangle destRec = { 0, 0, fadeEnd, screenH };
        DrawTexturePro(loginBgTexture, sourceRec, destRec, Vector2{ 0, 0 }, 0.0f, WHITE);

        // Overlay toi o phan chan anh de cum chu trang ben trai noi bat ro net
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

    // --- Cum chu goc duoi ben trai (giong mau "KHÁCH SẠN BÁCH KHOA") ---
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

    // --- Vung ben phai: Card Dang nhap lon, co khung vien mo bao quanh giong mau ---
    float rightW = screenW - splitX;
    bool hasErrBanner = loginError && !loginErrorMsg.empty();

    float cardW = fmaxf(S(460.0f), screenW * 0.36f);
    if (cardW > rightW - S(48.0f)) cardW = rightW - S(48.0f);
    float cardH = hasErrBanner ? S(548.0f) : S(508.0f);

    float cardX = floorf(splitX + (rightW - cardW) * 0.46f);
    float cardY = floorf((availH - cardH) / 2.0f);
    if (cardY < S(24.0f)) cardY = S(24.0f);

    // Lop khung vien ngoai mo (outer halo card) + Card trang ben trong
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

    // Tieu de & Subtitle
    Theme::Text("Đăng nhập hệ thống", formX, cy, S(28.0f), TEXT, BOLD);
    cy += S(38.0f);
    Theme::Text("Trạm Sạc Xe Điện Bách Khoa – Đà Nẵng", formX, cy, S(15.5f), TEXT_SECONDARY, REGULAR);
    cy += S(40.0f);

    // O Ten dang nhap
    Theme::Text("Tên đăng nhập", formX, cy, S(15.5f), TEXT, BOLD);
    cy += S(25.0f);
    Rectangle userBox = { formX, cy, formW, S(48.0f) };
    bool enterUser = UI::TextBox(userBox, loginUsername, sizeof(loginUsername),
                                 "Nhập tên đăng nhập (vd: admin, khach1)",
                                 UI::TB_NONE, false, !errLoginUser.empty(), S(16.0f));
    cy += S(52.0f);
    if (!errLoginUser.empty()) {
        UI::FieldError(formX, cy, errLoginUser);
    }
    cy += S(16.0f);

    // O Mat khau (Full width) + Checkbox "Hien mat khau" ben duoi
    Theme::Text("Mật khẩu", formX, cy, S(15.5f), TEXT, BOLD);
    cy += S(25.0f);
    Rectangle passBox = { formX, cy, formW, S(48.0f) };
    bool enterPass = UI::TextBox(passBox, loginPassword, sizeof(loginPassword),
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

    // Nut Dang nhap xanh duong
    Rectangle loginBtn = { formX, cy, formW, S(50.0f) };
    bool clickedLogin = UI::Button(loginBtn, "Đăng nhập", UI::BTN_PRIMARY, false, S(17.5f));

    if (enterUser && strlen(loginPassword) == 0) {
        UI::FocusTextBox(loginPassword);
    } else if (clickedLogin || enterPass || (enterUser && strlen(loginPassword) > 0)) {
        errLoginUser = "";
        errLoginPass = "";
        loginError = false;
        loginErrorMsg = "";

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
                loginError = false;
                loginErrorMsg = "";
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

    // Chu ghi chu o day card
    Rectangle footRect = { cardX, cardY + cardH - S(38.0f), cardW, S(24.0f) };
    Theme::TextCenteredIn("Đồ án PBL2: Lập trình hướng đối tượng (OOP) • Khoa CNTT", footRect, S(13.5f), TEXT_MUTED, REGULAR);
}

// =====================================================================
// SIDEBAR & HEADER CHUNG CHO ADMIN (GIONG MAU THAM CHIEU)
// =====================================================================

void AppUI::DrawAdminSidebar() {
    float sideW = S(SIDEBAR_W);
    float screenH = (float)GetScreenHeight() - UI::HelpBarHeight();

    DrawRectangle(0, 0, (int)sideW, (int)screenH, SIDEBAR);

    // Tieu de thuong hieu o dinh Sidebar
    Theme::Text("EVC BÁCH KHOA", S(22.0f), S(24.0f), S(20.0f), WHITE, BOLD);
    Theme::Text("54 Nguyễn Lương Bằng, ĐN", S(22.0f), S(50.0f), S(13.0f), Color{ 120, 138, 165, 255 }, REGULAR);
    DrawRectangle((int)S(18.0f), (int)S(82.0f), (int)(sideW - S(36.0f)), 1, Color{ 30, 41, 59, 255 });

    float navY = S(100.0f);
    float navH = S(44.0f);
    float navGap = S(8.0f);
    float padX = S(16.0f);

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Tổng quan", currentState == STATE_ADMIN_DASHBOARD)) {
        currentState = STATE_ADMIN_DASHBOARD;
    }
    navY += navH + navGap;

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Trạm sạc & Đổi pin", currentState == STATE_ADMIN_STATIONS)) {
        currentState = STATE_ADMIN_STATIONS;
        ClearStationForms();
        stationStatusMsg = "";
    }
    navY += navH + navGap;

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Bản đồ trạm sạc", currentState == STATE_ADMIN_MAP)) {
        currentState = STATE_ADMIN_MAP;
    }
    navY += navH + navGap;

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Khách hàng", currentState == STATE_ADMIN_CUSTOMERS)) {
        currentState = STATE_ADMIN_CUSTOMERS;
        showAddCustomerForm = false;
        showEditCustomerForm = false;
        customerStatusMsg = "";
    }
    navY += navH + navGap;

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Hóa đơn & TT", currentState == STATE_ADMIN_INVOICES)) {
        currentState = STATE_ADMIN_INVOICES;
    }
}

void AppUI::DrawAdminHeader(const string& pageTitle, const string& subtitle) {
    (void)subtitle;
    float startX = S(SIDEBAR_W);
    float headerW = (float)GetScreenWidth() - startX;
    float headerH = S(HEADER_H);

    DrawRectangle((int)startX, 0, (int)headerW, (int)headerH, SURFACE);
    DrawRectangle((int)startX, (int)headerH - 1, (int)headerW, 1, BORDER_SOFT);

    Theme::Text(pageTitle, startX + S(28.0f), (headerH - S(23.0f)) / 2.0f - 1.0f, S(23.0f), TEXT, BOLD);

    User* u = um.getLoggedInUser();
    string uname = u ? ("Quản trị viên (" + u->getUsername() + ")") : "Quản trị viên";
    float rightEdge = (float)GetScreenWidth() - S(28.0f);

    float btnW = S(112.0f);
    float btnH = S(38.0f);
    Rectangle logoutBtn = { rightEdge - btnW, (headerH - btnH) / 2.0f, btnW, btnH };
    if (UI::Button(logoutBtn, "Đăng xuất", UI::BTN_SECONDARY, false, S(15.5f))) {
        AskConfirm(CONFIRM_LOGOUT, "Xác nhận đăng xuất",
                   "Bạn có chắc chắn muốn đăng xuất khỏi tài khoản Quản trị viên không?",
                   "Đăng xuất");
    }

    float badgeFs = S(14.0f);
    float badgeW = UI::BadgeWidth("Quản lý", badgeFs);
    float badgeH = badgeFs + S(10.0f);
    float badgeX = logoutBtn.x - badgeW - S(14.0f);
    UI::Badge(badgeX, (headerH - badgeH) / 2.0f, "Quản lý", PRIMARY, PRIMARY_SOFT, badgeFs);

    Theme::TextRightAligned(uname, badgeX - S(12.0f), (headerH - S(16.5f)) / 2.0f - 1.0f, S(16.5f), TEXT, BOLD);
}

// =====================================================================
// 2. ADMIN DASHBOARD ("TỔNG QUAN" - 4 CARD THONG KE + GRID TRANG THAI HIEN TAI)
// =====================================================================

void AppUI::DrawAdminDashboard() {
    DrawAdminSidebar();
    DrawAdminHeader("Tổng quan", "");

    float startX = S(SIDEBAR_W) + S(26.0f);
    float contentW = (float)GetScreenWidth() - startX - S(26.0f);
    float topY = S(HEADER_H) + S(22.0f);

    int totalPorts = sm.getTotalPorts();
    int avail = sm.getPortsByStatus(AVAILABLE);
    int occ = sm.getPortsByStatus(OCCUPIED);
    int totalCust = (int)um.getCustomers().size();
    float revenue = sem.getTotalRevenue();

    // --- Hang 1: 4 Card Thong ke co thanh mau doc ben trai (giong mau tham chieu) ---
    float gap = S(18.0f);
    float cardW = (contentW - 3.0f * gap) / 4.0f;
    float cardH = S(112.0f);

    auto drawSummaryCard = [&](float x, const string& label, const string& val, Color barColor) {
        Rectangle r = { x, topY, cardW, cardH };
        Theme::AccentCard(r, barColor, 12.0f);
        Theme::Text(label, x + S(22.0f), topY + S(22.0f), S(16.5f), TEXT_SECONDARY, REGULAR);
        Theme::Text(Theme::TextFit(val, cardW - S(34.0f), S(30.0f), BOLD),
                    x + S(22.0f), topY + S(54.0f), S(30.0f), TEXT, BOLD);
    };

    drawSummaryCard(startX, "Cổng sạc trống", TextFormat("%d / %d", avail, totalPorts), SUCCESS);
    drawSummaryCard(startX + (cardW + gap), "Đang sạc", TextFormat("%d", occ), DANGER);
    drawSummaryCard(startX + 2.0f * (cardW + gap), "Khách hàng", TextFormat("%d", totalCust), PRIMARY);
    drawSummaryCard(startX + 3.0f * (cardW + gap), "Tổng doanh thu", formatMoney(revenue), WARNING);

    // --- Tieu de "Trạng thái cổng sạc & tủ đổi pin hiện tại" + Chu thich mau ---
    float secY = topY + cardH + S(26.0f);
    Theme::Text("Trạng thái cổng sạc & tủ đổi pin hiện tại", startX, secY, S(20.5f), TEXT, BOLD);

    float legX = startX + S(415.0f);
    float legY = secY + S(3.0f);
    legX += UI::LegendDot(legX, legY, SUCCESS, "Trống", 15.5f);
    legX += UI::LegendDot(legX, legY, DANGER, "Đang sạc", 15.5f);
    UI::LegendDot(legX, legY, WARNING, "Bảo trì", 15.5f);

    // --- Luoi Card (4 cot) hien thi tung Cong sac & Tu doi pin ---
    float gridY = secY + S(38.0f);
    float gridH = (float)GetScreenHeight() - UI::HelpBarHeight() - gridY - S(14.0f);
    Rectangle viewArea = { startX, gridY, contentW, gridH };

    struct GridTile {
        string code;
        string subTitle;
        string bottomText;
        string badgeText;
        Color barColor;
        Color badgeFg;
        Color badgeBg;
        Color bottomColor;
    };
    MyVector<GridTile> tiles;

    for (auto& st : sm.getStations()) {
        for (auto& p : st.getPorts()) {
            GridTile t;
            t.code = p.getPortId() + " • " + st.getStationId();
            string typeStr = (p.getType() == AC_STANDARD) ? "AC Standard" : ((p.getType() == DC_FAST) ? "DC Fast" : "Supercharge");
            t.subTitle = TextFormat("%s (%.0f kW)", typeStr.c_str(), p.getPowerKW());
            t.barColor = portStatusColor(p.getStatus());

            if (p.getStatus() == AVAILABLE) {
                t.badgeText = "Trống";
                t.badgeFg = SUCCESS;
                t.badgeBg = SUCCESS_SOFT;
                t.bottomText = formatMoney(p.getPricePerKWh()) + "/kWh";
                t.bottomColor = TEXT;
            } else if (p.getStatus() == OCCUPIED) {
                t.badgeText = "Đang sạc";
                t.badgeFg = DANGER;
                t.badgeBg = DANGER_SOFT;
                ChargingSession* ses = sem.getSessionById(p.getCurrentSessionId());
                Customer* cust = ses ? um.getCustomerById(ses->getCustomerId()) : nullptr;
                t.bottomText = cust ? cust->getName() : "Đang phục vụ khách";
                t.bottomColor = DANGER;
            } else {
                t.badgeText = "Bảo trì";
                t.badgeFg = WARNING;
                t.badgeBg = WARNING_SOFT;
                t.bottomText = formatMoney(p.getPricePerKWh()) + "/kWh";
                t.bottomColor = TEXT_SECONDARY;
            }
            tiles.push_back(t);
        }
    }

    for (auto& sw : sm.getSwapStations()) {
        GridTile t;
        t.code = sw.getStationId();
        t.subTitle = sw.getName();
        int av = sw.getAvailableBatteries();
        t.barColor = (av > 0) ? SUCCESS : DANGER;
        t.badgeText = TextFormat("Pin %d/%d", av, sw.getTotalSlots());
        t.badgeFg = (av > 0) ? SUCCESS : DANGER;
        t.badgeBg = (av > 0) ? SUCCESS_SOFT : DANGER_SOFT;
        t.bottomText = formatMoney(sw.getSwapFee()) + "/lần đổi";
        t.bottomColor = TEXT;
        tiles.push_back(t);
    }

    int cols = 4;
    int numRows = ((int)tiles.size() + cols - 1) / cols;
    float tileH = S(128.0f);
    float tileGap = S(18.0f);
    float totalH = numRows * (tileH + tileGap) + S(12.0f);

    UI::ScrollArea(viewArea, totalH, scrollAdminDashboard);
    float usableW = contentW - ((totalH > gridH) ? S(14.0f) : 0.0f);
    float tileW = (usableW - (cols - 1) * tileGap) / (float)cols;

    UI::BeginClip(viewArea);
    for (int i = 0; i < (int)tiles.size(); ++i) {
        int r = i / cols;
        int c = i % cols;
        float tx = startX + c * (tileW + tileGap);
        float ty = gridY + r * (tileH + tileGap) - scrollAdminDashboard;

        Rectangle tr = { tx, ty, tileW, tileH };
        Theme::AccentCard(tr, tiles[(size_t)i].barColor, 12.0f);

        Theme::Text(tiles[(size_t)i].code, tx + S(20.0f), ty + S(18.0f), S(20.0f), TEXT, BOLD);

        float bFs = S(13.5f);
        float bw = UI::BadgeWidth(tiles[(size_t)i].badgeText, bFs);
        UI::Badge(tx + tileW - bw - S(14.0f), ty + S(16.0f),
                  tiles[(size_t)i].badgeText, tiles[(size_t)i].badgeFg, tiles[(size_t)i].badgeBg, bFs);

        Theme::Text(Theme::TextFit(tiles[(size_t)i].subTitle, tileW - S(34.0f), S(15.0f), REGULAR),
                    tx + S(20.0f), ty + S(56.0f), S(15.0f), TEXT_SECONDARY, REGULAR);

        Theme::Text(Theme::TextFit(tiles[(size_t)i].bottomText, tileW - S(34.0f), S(16.0f), BOLD),
                    tx + S(20.0f), ty + S(88.0f), S(16.0f), tiles[(size_t)i].bottomColor, BOLD);
    }
    UI::EndClip();
}

// =====================================================================
// 3. ADMIN: QUAN LY TRAM SAC DIEN & TU DOI PIN XE MAY
// =====================================================================

void AppUI::DrawAdminStations() {
    DrawAdminSidebar();
    DrawAdminHeader("Trạm sạc & Tủ đổi pin", "");

    float startX = S(SIDEBAR_W) + S(26.0f);
    float contentW = (float)GetScreenWidth() - startX - S(26.0f);
    float barY = S(HEADER_H) + S(18.0f);

    float btnW = S(172.0f);
    float apiBtnW = S(196.0f);
    float btnH = S(42.0f);
    float btnGap = S(10.0f);
    float addStX = startX + contentW - btnW;
    float addSwX = addStX - btnGap - btnW;
    float apiBtnX = addSwX - btnGap - apiBtnW;

    string sysSummary = TextFormat("Đang vận hành: %d Trạm (%d Cổng) • %d Tủ pin",
                                   sm.getTotalStations(), sm.getTotalPorts(), sm.getTotalSwapStations());
    float maxSumW = apiBtnX - startX - S(14.0f);
    if (maxSumW > S(80.0f)) {
        Theme::Text(Theme::TextFit(sysSummary, maxSumW, S(15.5f), BOLD),
                    startX, barY + S(11.0f), S(15.5f), TEXT_SECONDARY, BOLD);
    }

    bool isSyncing = MapService::isSyncingStations();
    if (UI::Button(Rectangle{ apiBtnX, barY, apiBtnW, btnH },
                   isSyncing ? "Đang đồng bộ API..." : (showApiSyncPanel ? "Đóng đồng bộ API" : "Đồng bộ API VinFast"),
                   showApiSyncPanel ? UI::BTN_SECONDARY : UI::BTN_SUCCESS, isSyncing, S(15.0f))) {
        bool next = !showApiSyncPanel;
        ClearStationForms();
        showApiSyncPanel = next;
    }
    if (UI::Button(Rectangle{ addSwX, barY, btnW, btnH },
                   showAddSwapForm ? "Đóng form tủ pin" : "+ Thêm tủ đổi pin",
                   showAddSwapForm ? UI::BTN_SECONDARY : UI::BTN_ACCENT, false, S(15.0f))) {
        bool next = !showAddSwapForm;
        ClearStationForms();
        showApiSyncPanel = false;
        showAddSwapForm = next;
        memset(swapStationName, 0, sizeof(swapStationName));
        memset(swapStationAddress, 0, sizeof(swapStationAddress));
        strcpy(swapStationSlots, "10");
        strcpy(swapStationFee, "25000");
        stationStatusMsg = "";
        if (next) UI::FocusTextBox(swapStationName);
    }
    if (UI::Button(Rectangle{ addStX, barY, btnW, btnH },
                   showAddStationForm ? "Đóng form trạm" : "+ Thêm trạm sạc",
                   showAddStationForm ? UI::BTN_SECONDARY : UI::BTN_PRIMARY, false, S(15.0f))) {
        bool next = !showAddStationForm;
        ClearStationForms();
        showApiSyncPanel = false;
        showAddStationForm = next;
        memset(newStationName, 0, sizeof(newStationName));
        memset(newStationAddress, 0, sizeof(newStationAddress));
        stationStatusMsg = "";
        if (next) UI::FocusTextBox(newStationName);
    }

    float curY = barY + btnH + S(14.0f);

    // --- PANEL DONG BO TRAM SAC VINFAST TAI DA NANG TU OPENSTREETMAP API ---
    if (showApiSyncPanel) {
        float panelH = S(104.0f);
        Rectangle pRect = { startX, curY, contentW, panelH };
        Theme::AccentCard(pRect, SUCCESS, 12.0f);

        Theme::Text("ĐỒNG BỘ TRẠM SẠC VINFAST / V-GREEN TẠI TP. ĐÀ NẴNG (OPENSTREETMAP API)",
                    startX + S(22.0f), curY + S(16.0f), S(16.5f), SUCCESS, BOLD);
        Theme::Text("Tự động cập nhật chính xác tọa độ GPS trên bản đồ Đà Nẵng, loại bỏ trạm ngoài khu vực và khởi tạo trụ sạc AC/DC/Supercharge.",
                    startX + S(22.0f), curY + S(44.0f), S(14.0f), TEXT_SECONDARY, REGULAR);

        float ry = curY + S(52.0f);
        if (UI::Button(Rectangle{ startX + contentW - S(305.0f), ry, S(190.0f), S(38.0f) },
                       isSyncing ? "Đang đồng bộ..." : "Đồng bộ Đà Nẵng ngay",
                       UI::BTN_SUCCESS, isSyncing, S(14.5f))) {
            MapService::requestVinFastStationsAsync(REGION_DANANG, userLocation.lat, userLocation.lon);
            toast.Show("Đang đồng bộ danh sách trạm sạc VinFast tại Đà Nẵng...", UI::TOAST_INFO);
        }
        if (UI::Button(Rectangle{ startX + contentW - S(105.0f), ry, S(85.0f), S(38.0f) }, "Xem Map", UI::BTN_SECONDARY, false, S(14.5f))) {
            currentState = STATE_ADMIN_MAP;
        }
        curY += panelH + S(14.0f);
    }

    // --- FORM THEM / SUA TRAM SAC DIEN ---
    if (showAddStationForm || showEditStationForm) {
        float formH = S(138.0f);
        Rectangle formRect = { startX, curY, contentW, formH };
        Theme::AccentCard(formRect, PRIMARY, 12.0f);

        string fTitle = showAddStationForm
            ? "THÊM TRẠM SẠC ĐIỆN MỚI"
            : ("CẬP NHẬT THÔNG TIN TRẠM SẠC: " + editStationId);
        Theme::Text(fTitle, startX + S(22.0f), curY + S(14.0f), S(17.0f), PRIMARY, BOLD);

        float col1W = (contentW - S(320.0f)) * 0.42f;
        float col2W = (contentW - S(320.0f)) * 0.58f;
        float f1X = startX + S(22.0f);
        float f2X = f1X + col1W + S(16.0f);
        float btnX = f2X + col2W + S(16.0f);

        UI::FieldLabel(f1X, curY + S(42.0f), "Tên trạm sạc", true);
        UI::FieldLabel(f2X, curY + S(42.0f), "Địa chỉ trạm sạc", true);

        char* nameBuf = showAddStationForm ? newStationName : editStationName;
        char* addrBuf = showAddStationForm ? newStationAddress : editStationAddress;

        UI::TextBox(Rectangle{ f1X, curY + S(66.0f), col1W, S(42.0f) }, nameBuf, 128, "VD: Trạm Sạc Bách Khoa...", UI::TB_NONE, false, !errStationName.empty(), S(16.0f));
        UI::TextBox(Rectangle{ f2X, curY + S(66.0f), col2W, S(42.0f) }, addrBuf, 128, "VD: 54 Nguyễn Lương Bằng, Đà Nẵng...", UI::TB_NONE, false, !errStationAddress.empty(), S(16.0f));

        UI::FieldError(f1X, curY + S(112.0f), errStationName);
        UI::FieldError(f2X, curY + S(112.0f), errStationAddress);

        if (UI::Button(Rectangle{ btnX, curY + S(66.0f), S(145.0f), S(42.0f) }, showAddStationForm ? "Xác nhận thêm" : "Lưu cập nhật", UI::BTN_PRIMARY, false, S(15.5f))) {
            errStationName = (strlen(nameBuf) == 0) ? "Vui lòng nhập tên trạm!" : "";
            errStationAddress = (strlen(addrBuf) == 0) ? "Vui lòng nhập địa chỉ!" : "";
            if (errStationName.empty() && errStationAddress.empty()) {
                if (showAddStationForm) {
                    string newId = sm.generateNextStationId();
                    sm.addStation(ChargingStation(newId, nameBuf, addrBuf));
                    autoSave();
                    stationStatusMsg = "Thêm trạm sạc " + newId + " thành công!";
                } else {
                    sm.updateStation(editStationId, nameBuf, addrBuf);
                    autoSave();
                    stationStatusMsg = "Cập nhật thông tin trạm " + editStationId + " thành công!";
                }
                toast.Show(stationStatusMsg, UI::TOAST_SUCCESS);
                ClearStationForms();
            }
        }
        if (UI::Button(Rectangle{ btnX + S(155.0f), curY + S(66.0f), S(90.0f), S(42.0f) }, "Hủy", UI::BTN_SECONDARY, false, S(15.5f))) {
            ClearStationForms();
        }
        curY += formH + S(14.0f);
    }

    // --- FORM THEM / SUA TU DOI PIN XE MAY ---
    if (showAddSwapForm || showEditSwapForm) {
        float formH = S(138.0f);
        Rectangle formRect = { startX, curY, contentW, formH };
        Theme::AccentCard(formRect, VIOLET_ACCENT, 12.0f);

        string fTitle = showAddSwapForm
            ? "THÊM TỦ ĐỔI PIN XE MÁY ĐIỆN MỚI"
            : ("CẬP NHẬT TỦ ĐỔI PIN: " + editSwapStationId);
        Theme::Text(fTitle, startX + S(22.0f), curY + S(14.0f), S(17.0f), VIOLET_ACCENT, BOLD);

        float availW = contentW - S(320.0f);
        float wName = availW * 0.30f;
        float wAddr = availW * 0.38f;
        float wSlot = availW * 0.14f;
        float wFee  = availW * 0.18f;

        float x1 = startX + S(22.0f);
        float x2 = x1 + wName + S(12.0f);
        float x3 = x2 + wAddr + S(12.0f);
        float x4 = x3 + wSlot + S(12.0f);
        float xBtn = x4 + wFee + S(14.0f);

        UI::FieldLabel(x1, curY + S(42.0f), "Tên tủ đổi pin", true);
        UI::FieldLabel(x2, curY + S(42.0f), "Địa chỉ", true);
        UI::FieldLabel(x3, curY + S(42.0f), "Số ngăn", true);
        UI::FieldLabel(x4, curY + S(42.0f), "Phí đổi (VND)", true);

        UI::TextBox(Rectangle{ x1, curY + S(66.0f), wName, S(42.0f) }, swapStationName, 128, "Tên tủ...", UI::TB_NONE, false, !errSwapName.empty(), S(16.0f));
        UI::TextBox(Rectangle{ x2, curY + S(66.0f), wAddr, S(42.0f) }, swapStationAddress, 128, "Địa chỉ tủ...", UI::TB_NONE, false, !errSwapAddress.empty(), S(16.0f));
        UI::TextBox(Rectangle{ x3, curY + S(66.0f), wSlot, S(42.0f) }, swapStationSlots, 32, "10", UI::TB_NUMERIC, false, !errSwapSlots.empty(), S(16.0f));
        UI::TextBox(Rectangle{ x4, curY + S(66.0f), wFee,  S(42.0f) }, swapStationFee, 32, "25000", UI::TB_NUMERIC, false, !errSwapFee.empty(), S(16.0f));

        UI::FieldError(x1, curY + S(112.0f), errSwapName);
        UI::FieldError(x2, curY + S(112.0f), errSwapAddress);
        UI::FieldError(x3, curY + S(112.0f), errSwapSlots);
        UI::FieldError(x4, curY + S(112.0f), errSwapFee);

        if (UI::Button(Rectangle{ xBtn, curY + S(66.0f), S(140.0f), S(42.0f) }, showAddSwapForm ? "Xác nhận thêm" : "Lưu cập nhật", UI::BTN_PRIMARY, false, S(15.5f))) {
            int slots = atoi(swapStationSlots);
            float fee = (float)atof(swapStationFee);
            errSwapName = (strlen(swapStationName) == 0) ? "Nhập tên tủ!" : "";
            errSwapAddress = (strlen(swapStationAddress) == 0) ? "Nhập địa chỉ!" : "";
            errSwapSlots = (slots <= 0) ? "Số ngăn > 0!" : "";
            errSwapFee = (fee <= 0.0f) ? "Phí > 0!" : "";

            if (errSwapName.empty() && errSwapAddress.empty() && errSwapSlots.empty() && errSwapFee.empty()) {
                if (showAddSwapForm) {
                    string newSwId = sm.generateNextSwapStationId();
                    sm.addSwapStation(SwapStation(newSwId, swapStationName, swapStationAddress, slots, slots, fee, 0.0f));
                    autoSave();
                    stationStatusMsg = "Thêm tủ đổi pin " + newSwId + " thành công!";
                } else {
                    sm.updateSwapStation(editSwapStationId, swapStationName, swapStationAddress, slots, fee);
                    autoSave();
                    stationStatusMsg = "Cập nhật tủ đổi pin " + editSwapStationId + " thành công!";
                }
                toast.Show(stationStatusMsg, UI::TOAST_SUCCESS);
                ClearStationForms();
            }
        }
        if (UI::Button(Rectangle{ xBtn + S(148.0f), curY + S(66.0f), S(86.0f), S(42.0f) }, "Hủy", UI::BTN_SECONDARY, false, S(15.5f))) {
            ClearStationForms();
        }
        curY += formH + S(14.0f);
    }

    // --- FORM THEM CONG SAC VAO TRAM ---
    if (showAddPortForm) {
        float formH = S(138.0f);
        Rectangle formRect = { startX, curY, contentW, formH };
        Theme::AccentCard(formRect, ACCENT, 12.0f);

        Theme::Text("THÊM CỔNG SẠC MỚI VÀO TRẠM: " + targetStationIdForPort, startX + S(22.0f), curY + S(14.0f), S(17.0f), ACCENT_TEXT, BOLD);

        UI::FieldLabel(startX + S(22.0f), curY + S(42.0f), "Loại cổng sạc", true);
        if (UI::Button(Rectangle{ startX + S(22.0f), curY + S(66.0f), S(128.0f), S(42.0f) }, "AC Standard",
                       selectedPortType == 0 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(15.0f))) {
            selectedPortType = 0;
            strcpy(newPortPower, "22");
            strcpy(newPortPrice, "3500");
        }
        if (UI::Button(Rectangle{ startX + S(156.0f), curY + S(66.0f), S(112.0f), S(42.0f) }, "DC Fast",
                       selectedPortType == 1 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(15.0f))) {
            selectedPortType = 1;
            strcpy(newPortPower, "60");
            strcpy(newPortPrice, "4500");
        }
        if (UI::Button(Rectangle{ startX + S(274.0f), curY + S(66.0f), S(145.0f), S(42.0f) }, "Supercharge",
                       selectedPortType == 2 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(15.0f))) {
            selectedPortType = 2;
            strcpy(newPortPower, "150");
            strcpy(newPortPrice, "5500");
        }

        float pwrX = startX + S(438.0f);
        float prcX = startX + S(590.0f);
        UI::FieldLabel(pwrX, curY + S(42.0f), "Công suất (kW)", true);
        UI::FieldLabel(prcX, curY + S(42.0f), "Đơn giá (đ/kWh)", true);

        UI::TextBox(Rectangle{ pwrX, curY + S(66.0f), S(138.0f), S(42.0f) }, newPortPower, 32, "22", UI::TB_NUMERIC, false, !errPortPower.empty(), S(16.0f));
        UI::TextBox(Rectangle{ prcX, curY + S(66.0f), S(150.0f), S(42.0f) }, newPortPrice, 32, "3500", UI::TB_NUMERIC, false, !errPortPrice.empty(), S(16.0f));

        UI::FieldError(pwrX, curY + S(112.0f), errPortPower);
        UI::FieldError(prcX, curY + S(112.0f), errPortPrice);

        if (UI::Button(Rectangle{ startX + contentW - S(255.0f), curY + S(66.0f), S(145.0f), S(42.0f) }, "Xác nhận thêm", UI::BTN_PRIMARY, false, S(15.5f))) {
            float pwr = (float)atof(newPortPower);
            float prc = (float)atof(newPortPrice);
            errPortPower = (pwr <= 0.0f) ? "Công suất > 0!" : "";
            errPortPrice = (prc <= 0.0f) ? "Đơn giá > 0!" : "";
            if (errPortPower.empty() && errPortPrice.empty()) {
                string portId = sm.generateNextPortId(targetStationIdForPort);
                ChargingPort cp(portId, (PortType)selectedPortType, pwr, prc, AVAILABLE, "");
                sm.addPortToStation(targetStationIdForPort, cp);
                autoSave();
                stationStatusMsg = "Thêm cổng " + portId + " vào trạm " + targetStationIdForPort + " thành công!";
                toast.Show(stationStatusMsg, UI::TOAST_SUCCESS);
                ClearStationForms();
            }
        }
        if (UI::Button(Rectangle{ startX + contentW - S(100.0f), curY + S(66.0f), S(84.0f), S(42.0f) }, "Hủy", UI::BTN_SECONDARY, false, S(15.5f))) {
            ClearStationForms();
        }
        curY += formH + S(14.0f);
    }

    // --- FORM SUA DON GIA CONG SAC ---
    if (showEditPortPriceForm) {
        float formH = S(132.0f);
        Rectangle formRect = { startX, curY, contentW, formH };
        Theme::AccentCard(formRect, SUCCESS, 12.0f);

        Theme::Text("CẬP NHẬT ĐƠN GIÁ ĐIỆN CHO CỔNG " + editPortId + " (TRẠM " + editPortStationId + ")",
                    startX + S(22.0f), curY + S(14.0f), S(17.0f), SUCCESS, BOLD);

        UI::FieldLabel(startX + S(22.0f), curY + S(42.0f), "Đơn giá điện mới (VND/kWh)", true);
        UI::TextBox(Rectangle{ startX + S(22.0f), curY + S(66.0f), S(240.0f), S(42.0f) }, editPortPriceBuf, 32, "Nhập đơn giá > 0...", UI::TB_NUMERIC, false, !errPortPrice.empty(), S(16.0f));
        UI::FieldError(startX + S(22.0f), curY + S(110.0f), errPortPrice);

        if (UI::Button(Rectangle{ startX + S(276.0f), curY + S(66.0f), S(150.0f), S(42.0f) }, "Lưu đơn giá", UI::BTN_SUCCESS, false, S(15.5f))) {
            float newPrc = (float)atof(editPortPriceBuf);
            if (newPrc <= 0.0f) {
                errPortPrice = "Đơn giá điện phải lớn hơn 0!";
            } else {
                sm.updatePortPrice(editPortStationId, editPortId, newPrc);
                autoSave();
                stationStatusMsg = "Cập nhật đơn giá cổng " + editPortId + " thành công!";
                toast.Show(stationStatusMsg, UI::TOAST_SUCCESS);
                ClearStationForms();
            }
        }
        if (UI::Button(Rectangle{ startX + S(436.0f), curY + S(66.0f), S(90.0f), S(42.0f) }, "Hủy", UI::BTN_SECONDARY, false, S(15.5f))) {
            ClearStationForms();
        }
        curY += formH + S(14.0f);
    }

    // --- VUNG CUON DANH SACH TRAM SAC & TU DOI PIN ---
    float listH = (float)GetScreenHeight() - UI::HelpBarHeight() - curY - S(14.0f);
    Rectangle viewArea = { startX, curY, contentW, listH };

    float totalContentH = S(36.0f);
    for (auto& st : sm.getStations()) {
        totalContentH += S(58.0f);
        if (st.getPorts().empty()) totalContentH += S(44.0f);
        else totalContentH += (float)st.getPorts().size() * S(48.0f);
        totalContentH += S(14.0f);
    }
    totalContentH += S(50.0f) + (float)sm.getSwapStations().size() * S(58.0f) + S(20.0f);

    UI::ScrollArea(viewArea, totalContentH, scrollAdminStations);
    float listW = contentW - S(14.0f);

    UI::BeginClip(Rectangle{ viewArea.x, viewArea.y, viewArea.width - S(10.0f), viewArea.height });
    float y = curY - scrollAdminStations;

    Theme::Text("I. Danh sách trạm sạc điện (Ô tô điện & Xe máy điện)", startX, y + S(4.0f), S(18.0f), PRIMARY, BOLD);
    y += S(32.0f);

    for (auto& st : sm.getStations()) {
        Rectangle stHeader = { startX, y, listW, S(52.0f) };
        Theme::AccentCard(stHeader, PRIMARY, 10.0f);

        float stationKWh = fmaxf(st.getTotalKWh(), sem.getStationTotalKWh(st.getStationId()));
        Theme::Text(TextFormat("[%s] %s", st.getStationId().c_str(), st.getName().c_str()),
                    startX + S(18.0f), y + S(7.0f), S(17.5f), TEXT, BOLD);
        Theme::Text(TextFormat("Địa chỉ: %s   •   Đồng hồ điện: %.2f kWh", st.getAddress().c_str(), stationKWh),
                    startX + S(18.0f), y + S(29.0f), S(14.5f), TEXT_SECONDARY, REGULAR);

        float bx = startX + listW - S(338.0f);
        if (UI::Button(Rectangle{ bx, y + S(9.0f), S(96.0f), S(34.0f) }, "Sửa trạm", UI::BTN_SECONDARY, false, S(14.5f))) {
            ClearStationForms();
            editStationId = st.getStationId();
            strncpy(editStationName, st.getName().c_str(), sizeof(editStationName) - 1);
            strncpy(editStationAddress, st.getAddress().c_str(), sizeof(editStationAddress) - 1);
            showEditStationForm = true;
            UI::FocusTextBox(editStationName);
        }
        if (UI::Button(Rectangle{ bx + S(104.0f), y + S(9.0f), S(122.0f), S(34.0f) }, "+ Thêm cổng", UI::BTN_PRIMARY, false, S(14.5f))) {
            ClearStationForms();
            targetStationIdForPort = st.getStationId();
            showAddPortForm = true;
            UI::FocusTextBox(newPortPower);
        }
        if (UI::Button(Rectangle{ bx + S(234.0f), y + S(9.0f), S(92.0f), S(34.0f) }, "Xóa trạm", UI::BTN_DANGER, false, S(14.5f))) {
            AskConfirm(CONFIRM_DELETE_STATION, "Xác nhận xóa trạm sạc",
                       "Bạn có chắc chắn muốn xóa trạm sạc [" + st.getStationId() + "] " + st.getName() + " không?",
                       "Xóa trạm", st.getStationId());
        }
        y += S(58.0f);

        if (st.getPorts().empty()) {
            Rectangle emptyPort = { startX + S(22.0f), y, listW - S(22.0f), S(38.0f) };
            Theme::RoundRect(emptyPort, S(8.0f), SURFACE_ALT);
            Theme::Text("Trạm chưa có cổng sạc nào. Nhấn '+ Thêm cổng' để bổ sung.", startX + S(36.0f), y + S(10.0f), S(15.0f), TEXT_MUTED, REGULAR);
            y += S(44.0f);
        } else {
            for (auto& p : st.getPorts()) {
                Rectangle portRow = { startX + S(22.0f), y, listW - S(22.0f), S(42.0f) };
                Theme::AccentCard(portRow, portStatusColor(p.getStatus()), 8.0f);

                string typeStr = (p.getType() == AC_STANDARD) ? "AC Standard" : ((p.getType() == DC_FAST) ? "DC Fast" : "Supercharge");
                Theme::Text(TextFormat("Cổng %s  •  %s", p.getPortId().c_str(), typeStr.c_str()),
                            portRow.x + S(18.0f), y + S(12.0f), S(16.0f), TEXT, BOLD);
                Theme::Text(TextFormat("%.1f kW   •   %s/kWh", p.getPowerKW(), formatMoney(p.getPricePerKWh()).c_str()),
                            portRow.x + S(210.0f), y + S(12.0f), S(15.5f), TEXT_SECONDARY, REGULAR);

                float pbx = portRow.x + portRow.width - S(298.0f);
                string stText = (p.getStatus() == AVAILABLE) ? "Trống" : ((p.getStatus() == OCCUPIED) ? "Đang sạc" : "Bảo trì");
                float stBadgeW = UI::BadgeWidth(stText, S(13.5f));
                drawPortStatusBadge(pbx - stBadgeW - S(14.0f), y + S(9.0f), p.getStatus());

                if (p.getStatus() != OCCUPIED) {
                    if (UI::Button(Rectangle{ pbx, y + S(5.0f), S(82.0f), S(32.0f) }, "Sửa giá", UI::BTN_SECONDARY, false, S(14.0f))) {
                        ClearStationForms();
                        editPortStationId = st.getStationId();
                        editPortId = p.getPortId();
                        snprintf(editPortPriceBuf, sizeof(editPortPriceBuf), "%.0f", p.getPricePerKWh());
                        showEditPortPriceForm = true;
                        UI::FocusTextBox(editPortPriceBuf);
                    }
                    bool isAvail = (p.getStatus() == AVAILABLE);
                    if (UI::Button(Rectangle{ pbx + S(90.0f), y + S(5.0f), S(120.0f), S(32.0f) },
                                   isAvail ? "Đặt bảo trì" : "Mở hoạt động",
                                   isAvail ? UI::BTN_WARNING : UI::BTN_SUCCESS, false, S(14.0f))) {
                        PortStatus newSt = isAvail ? MAINTENANCE : AVAILABLE;
                        sm.updatePortStatus(st.getStationId(), p.getPortId(), newSt);
                        autoSave();
                        toast.Show(string("Đã chuyển cổng ") + p.getPortId() + (isAvail ? " sang Bảo trì." : " sang Trống."), UI::TOAST_INFO);
                    }
                    if (UI::Button(Rectangle{ pbx + S(218.0f), y + S(5.0f), S(68.0f), S(32.0f) }, "Xóa", UI::BTN_DANGER, false, S(14.0f))) {
                        AskConfirm(CONFIRM_DELETE_PORT, "Xác nhận xóa cổng sạc",
                                   "Bạn có chắc chắn muốn xóa cổng sạc " + p.getPortId() + " khỏi trạm " + st.getStationId() + " không?",
                                   "Xóa cổng", st.getStationId(), p.getPortId());
                    }
                } else {
                    Theme::TextRightAligned("Đang phục vụ phiên sạc", portRow.x + portRow.width - S(16.0f), y + S(12.0f), S(15.0f), DANGER, BOLD);
                }
                y += S(48.0f);
            }
        }
        y += S(12.0f);
    }

    y += S(8.0f);
    Theme::Text("II. Danh sách tủ đổi pin nhanh (Dành riêng cho xe máy điện)", startX, y + S(4.0f), S(18.0f), VIOLET_ACCENT, BOLD);
    y += S(32.0f);

    for (auto& sw : sm.getSwapStations()) {
        int availBat = sw.getAvailableBatteries();
        Rectangle swCard = { startX, y, listW, S(52.0f) };
        Theme::AccentCard(swCard, availBat > 0 ? SUCCESS : DANGER, 10.0f);

        float sbx = startX + listW - S(315.0f);
        string batBadge = TextFormat("Pin đầy: %d/%d", availBat, sw.getTotalSlots());
        float batBadgeW = UI::BadgeWidth(batBadge, S(13.5f));
        float badgePosX = sbx - batBadgeW - S(14.0f);

        float swKWh = fmaxf(sw.getTotalKWh(), sem.getStationTotalKWh(sw.getStationId()));
        Theme::Text(TextFormat("[%s] %s", sw.getStationId().c_str(), sw.getName().c_str()),
                    startX + S(18.0f), y + S(7.0f), S(17.5f), TEXT, BOLD);
        string swSub = TextFormat("Địa chỉ: %s  •  Phí đổi: %s/lần  •  Đồng hồ: %.2f kWh",
                                  sw.getAddress().c_str(), formatMoney(sw.getSwapFee()).c_str(), swKWh);
        Theme::Text(Theme::TextFit(swSub, badgePosX - (startX + S(28.0f)), S(14.5f), REGULAR),
                    startX + S(18.0f), y + S(29.0f), S(14.5f), TEXT_SECONDARY, REGULAR);

        UI::Badge(badgePosX, y + S(13.0f), batBadge,
                  availBat > 0 ? SUCCESS : DANGER, availBat > 0 ? SUCCESS_SOFT : DANGER_SOFT, S(13.5f));
        if (UI::Button(Rectangle{ sbx, y + S(9.0f), S(112.0f), S(34.0f) }, "Nạp đầy pin", UI::BTN_SUCCESS, false, S(14.5f))) {
            sm.restockSwapStation(sw.getStationId());
            autoSave();
            stationStatusMsg = "Đã nạp đầy toàn bộ pin cho tủ " + sw.getStationId() + "!";
            toast.Show(stationStatusMsg, UI::TOAST_SUCCESS);
        }
        if (UI::Button(Rectangle{ sbx + S(120.0f), y + S(9.0f), S(90.0f), S(34.0f) }, "Sửa tủ", UI::BTN_SECONDARY, false, S(14.5f))) {
            ClearStationForms();
            editSwapStationId = sw.getStationId();
            strncpy(swapStationName, sw.getName().c_str(), sizeof(swapStationName) - 1);
            strncpy(swapStationAddress, sw.getAddress().c_str(), sizeof(swapStationAddress) - 1);
            snprintf(swapStationSlots, sizeof(swapStationSlots), "%d", sw.getTotalSlots());
            snprintf(swapStationFee, sizeof(swapStationFee), "%.0f", sw.getSwapFee());
            showEditSwapForm = true;
            UI::FocusTextBox(swapStationName);
        }
        if (UI::Button(Rectangle{ sbx + S(218.0f), y + S(9.0f), S(85.0f), S(34.0f) }, "Xóa tủ", UI::BTN_DANGER, false, S(14.5f))) {
            AskConfirm(CONFIRM_DELETE_SWAP, "Xác nhận xóa tủ đổi pin",
                       "Bạn có chắc chắn muốn xóa tủ đổi pin [" + sw.getStationId() + "] " + sw.getName() + " không?",
                       "Xóa tủ", sw.getStationId());
        }
        y += S(58.0f);
    }

    UI::EndClip();
}

// =====================================================================
// 4. ADMIN: QUAN LY KHACH HANG & PHAN LOAI XE
// =====================================================================

void AppUI::DrawAdminCustomers() {
    DrawAdminSidebar();
    DrawAdminHeader("Khách hàng", "");

    float startX = S(SIDEBAR_W) + S(26.0f);
    float contentW = (float)GetScreenWidth() - startX - S(26.0f);
    float barY = S(HEADER_H) + S(18.0f);

    float addBtnW = S(186.0f);
    float sortBtnW = S(132.0f);
    float btnGap = S(10.0f);
    float addBtnX = startX + contentW - addBtnW;
    float sort2X = addBtnX - btnGap - sortBtnW;
    float sort1X = sort2X - btnGap - sortBtnW;

    bool hasFilter = (strlen(customerSearch) > 0);
    float clearBtnW = hasFilter ? S(82.0f) : 0.0f;
    float searchW = sort1X - startX - btnGap - (hasFilter ? (clearBtnW + S(8.0f)) : 0.0f);
    if (searchW < S(180.0f)) searchW = S(180.0f);

    Rectangle searchBox = { startX, barY, searchW, S(42.0f) };
    UI::TextBox(searchBox, customerSearch, sizeof(customerSearch), "Tìm theo tên, SĐT hoặc biển số xe...", UI::TB_NONE, false, false, S(15.5f));

    if (hasFilter) {
        if (UI::Button(Rectangle{ startX + searchW + S(8.0f), barY, clearBtnW, S(42.0f) }, "Xóa lọc", UI::BTN_SECONDARY, false, S(14.5f))) {
            memset(customerSearch, 0, sizeof(customerSearch));
        }
    }

    if (UI::SortButton(Rectangle{ sort1X, barY, sortBtnW, S(42.0f) }, "Số dư tăng", customerBalanceSortState == 1 ? 1 : 0)) {
        um.sortCustomersByBalance(true);
        customerBalanceSortState = 1;
    }
    if (UI::SortButton(Rectangle{ sort2X, barY, sortBtnW, S(42.0f) }, "Số dư giảm", customerBalanceSortState == -1 ? -1 : 0)) {
        um.sortCustomersByBalance(false);
        customerBalanceSortState = -1;
    }

    if (UI::Button(Rectangle{ addBtnX, barY, addBtnW, S(42.0f) },
                   showAddCustomerForm ? "Đóng biểu mẫu" : "+ Thêm khách hàng",
                   showAddCustomerForm ? UI::BTN_SECONDARY : UI::BTN_PRIMARY, false, S(15.5f))) {
        showAddCustomerForm = !showAddCustomerForm;
        showEditCustomerForm = false;
        errCustUsername = errCustPassword = errCustName = errCustBattery = errCustBalance = "";
        customerStatusMsg = "";
        if (showAddCustomerForm) UI::FocusTextBox(newCustUsername);
    }

    float curY = barY + S(54.0f);

    // --- FORM THEM TAI KHOAN KHACH HANG MOI ---
    if (showAddCustomerForm) {
        float formH = S(254.0f);
        Rectangle formRect = { startX, curY, contentW, formH };
        Theme::AccentCard(formRect, PRIMARY, 12.0f);
        Theme::Text("THÊM TÀI KHOẢN KHÁCH HÀNG MỚI", startX + S(22.0f), curY + S(14.0f), S(17.0f), PRIMARY, BOLD);

        float colW = (contentW - S(44.0f) - S(42.0f)) / 4.0f;
        float c1 = startX + S(22.0f);
        float c2 = c1 + colW + S(14.0f);
        float c3 = c2 + colW + S(14.0f);
        float c4 = c3 + colW + S(14.0f);

        UI::FieldLabel(c1, curY + S(42.0f), "Tên đăng nhập", true);
        UI::FieldLabel(c2, curY + S(42.0f), "Mật khẩu", true);
        UI::FieldLabel(c3, curY + S(42.0f), "Họ và tên", true);
        UI::FieldLabel(c4, curY + S(42.0f), "Số điện thoại", false);

        UI::TextBox(Rectangle{ c1, curY + S(64.0f), colW, S(40.0f) }, newCustUsername, 64, "VD: khach4", UI::TB_NONE, false, !errCustUsername.empty(), S(15.5f));
        UI::TextBox(Rectangle{ c2, curY + S(64.0f), colW, S(40.0f) }, newCustPassword, 64, "Nhập mật khẩu...", UI::TB_NONE, false, !errCustPassword.empty(), S(15.5f));
        UI::TextBox(Rectangle{ c3, curY + S(64.0f), colW, S(40.0f) }, newCustName, 64, "VD: Nguyễn Văn D", UI::TB_NONE, false, !errCustName.empty(), S(15.5f));
        UI::TextBox(Rectangle{ c4, curY + S(64.0f), colW, S(40.0f) }, newCustPhone, 32, "VD: 0905123456", UI::TB_NONE, false, false, S(15.5f));

        UI::FieldError(c1, curY + S(106.0f), errCustUsername);
        UI::FieldError(c2, curY + S(106.0f), errCustPassword);
        UI::FieldError(c3, curY + S(106.0f), errCustName);

        float r2Y = curY + S(124.0f);
        UI::FieldLabel(c1, r2Y, "Biển số xe", false);
        UI::FieldLabel(c2, r2Y, "Dòng xe", false);
        UI::FieldLabel(c3, r2Y, "Pin (kWh) & Số dư (VND)", true);
        UI::FieldLabel(c4, r2Y, "Loại phương tiện", true);

        UI::TextBox(Rectangle{ c1, r2Y + S(22.0f), colW, S(40.0f) }, newCustPlate, 32, "VD: 43A-88888", UI::TB_NONE, false, false, S(15.5f));
        UI::TextBox(Rectangle{ c2, r2Y + S(22.0f), colW, S(40.0f) }, newCustCarModel, 32, "VD: VinFast VF8 / Feliz S", UI::TB_NONE, false, false, S(15.5f));

        float halfW = (colW - S(8.0f)) / 2.0f;
        UI::TextBox(Rectangle{ c3, r2Y + S(22.0f), halfW, S(40.0f) }, newCustBattery, 32, "Pin kWh", UI::TB_NUMERIC, false, !errCustBattery.empty(), S(15.5f));
        UI::TextBox(Rectangle{ c3 + halfW + S(8.0f), r2Y + S(22.0f), halfW, S(40.0f) }, newCustBalance, 32, "Số dư", UI::TB_NUMERIC, false, !errCustBalance.empty(), S(15.5f));
        UI::FieldError(c3, r2Y + S(64.0f), !errCustBattery.empty() ? errCustBattery : errCustBalance);

        float vtGap = S(6.0f);
        float vtCarW = floorf((colW - vtGap) * 0.47f);
        float vtMotoW = (colW - vtGap) - vtCarW;
        if (UI::Button(Rectangle{ c4, r2Y + S(22.0f), vtCarW, S(40.0f) }, "Ô tô điện",
                       newCustVehicleType == 0 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(13.5f))) {
            newCustVehicleType = 0;
            strcpy(newCustBattery, "80");
        }
        if (UI::Button(Rectangle{ c4 + vtCarW + vtGap, r2Y + S(22.0f), vtMotoW, S(40.0f) }, "Xe máy điện",
                       newCustVehicleType == 1 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(13.5f))) {
            newCustVehicleType = 1;
            strcpy(newCustBattery, "3.5");
        }

        float r3Y = curY + S(198.0f);
        if (UI::Button(Rectangle{ startX + contentW - S(150.0f), r3Y, S(128.0f), S(40.0f) }, "Tạo mới", UI::BTN_SUCCESS, false, S(15.0f))) {
            errCustUsername = (strlen(newCustUsername) == 0) ? "Nhập tài khoản!" : (um.usernameExists(newCustUsername) ? "Đã tồn tại!" : "");
            errCustPassword = (strlen(newCustPassword) == 0) ? "Nhập mật khẩu!" : "";
            errCustName     = (strlen(newCustName) == 0) ? "Nhập họ tên!" : "";
            float bat = (float)atof(newCustBattery);
            float bal = (float)atof(newCustBalance);
            errCustBattery  = (bat <= 0.0f) ? "Pin > 0!" : "";
            errCustBalance  = (bal < 0.0f) ? "Số dư >= 0!" : "";

            if (errCustUsername.empty() && errCustPassword.empty() && errCustName.empty() && errCustBattery.empty() && errCustBalance.empty()) {
                string nextId = um.generateNextCustomerId();
                Customer c(nextId, newCustUsername, newCustPassword, newCustName,
                           newCustPhone, newCustPlate, newCustCarModel, bat, bal, 30.0f,
                           (VehicleType)newCustVehicleType);
                um.addCustomer(c);
                autoSave();
                customerStatusMsg = "Tạo tài khoản " + string(newCustUsername) + " (Mã: " + nextId + ") thành công!";
                toast.Show(customerStatusMsg, UI::TOAST_SUCCESS);
                showAddCustomerForm = false;
                memset(newCustUsername, 0, sizeof(newCustUsername));
                memset(newCustPassword, 0, sizeof(newCustPassword));
                memset(newCustName, 0, sizeof(newCustName));
                memset(newCustPhone, 0, sizeof(newCustPhone));
                memset(newCustPlate, 0, sizeof(newCustPlate));
                memset(newCustCarModel, 0, sizeof(newCustCarModel));
            }
        }
        curY += formH + S(14.0f);
    }

    // --- FORM SUA THONG TIN KHACH HANG ---
    if (showEditCustomerForm) {
        float formH = S(205.0f);
        Rectangle formRect = { startX, curY, contentW, formH };
        Theme::AccentCard(formRect, INFO, 12.0f);
        Theme::Text("CHỈNH SỬA THÔNG TIN KHÁCH HÀNG: " + editCustId, startX + S(22.0f), curY + S(14.0f), S(17.0f), INFO, BOLD);

        float colW = (contentW - S(44.0f) - S(42.0f)) / 4.0f;
        float c1 = startX + S(22.0f);
        float c2 = c1 + colW + S(14.0f);
        float c3 = c2 + colW + S(14.0f);
        float c4 = c3 + colW + S(14.0f);

        UI::FieldLabel(c1, curY + S(42.0f), "Họ và tên", true);
        UI::FieldLabel(c2, curY + S(42.0f), "Số điện thoại", false);
        UI::FieldLabel(c3, curY + S(42.0f), "Mật khẩu mới (để trống nếu giữ)", false);
        UI::FieldLabel(c4, curY + S(42.0f), "Biển số xe", false);

        UI::TextBox(Rectangle{ c1, curY + S(64.0f), colW, S(40.0f) }, editCustName, 64, "Họ tên...", UI::TB_NONE, false, !errCustName.empty(), S(15.5f));
        UI::TextBox(Rectangle{ c2, curY + S(64.0f), colW, S(40.0f) }, editCustPhone, 32, "Số điện thoại...", UI::TB_NONE, false, false, S(15.5f));
        UI::TextBox(Rectangle{ c3, curY + S(64.0f), colW, S(40.0f) }, editCustPassword, 64, "Mật khẩu mới...", UI::TB_NONE, false, false, S(15.5f));
        UI::TextBox(Rectangle{ c4, curY + S(64.0f), colW, S(40.0f) }, editCustPlate, 32, "Biển số...", UI::TB_NONE, false, false, S(15.5f));
        UI::FieldError(c1, curY + S(106.0f), errCustName);

        float r2Y = curY + S(122.0f);
        UI::FieldLabel(c1, r2Y, "Dòng xe", false);
        UI::FieldLabel(c2, r2Y, "Pin tối đa (kWh) & % Pin", true);
        UI::FieldLabel(c3, r2Y, "Loại phương tiện", true);

        UI::TextBox(Rectangle{ c1, r2Y + S(22.0f), colW, S(40.0f) }, editCustCarModel, 32, "Dòng xe...", UI::TB_NONE, false, false, S(15.5f));
        float halfW = (colW - S(8.0f)) / 2.0f;
        UI::TextBox(Rectangle{ c2, r2Y + S(22.0f), halfW, S(40.0f) }, editCustBattery, 32, "kWh", UI::TB_NUMERIC, false, false, S(15.5f));
        UI::TextBox(Rectangle{ c2 + halfW + S(8.0f), r2Y + S(22.0f), halfW, S(40.0f) }, editCustBatPct, 32, "%", UI::TB_NUMERIC, false, false, S(15.5f));

        float evtGap = S(6.0f);
        float evtCarW = floorf((colW - evtGap) * 0.47f);
        float evtMotoW = (colW - evtGap) - evtCarW;
        if (UI::Button(Rectangle{ c3, r2Y + S(22.0f), evtCarW, S(40.0f) }, "Ô tô điện",
                       editCustVehicleType == 0 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(13.5f))) {
            editCustVehicleType = 0;
        }
        if (UI::Button(Rectangle{ c3 + evtCarW + evtGap, r2Y + S(22.0f), evtMotoW, S(40.0f) }, "Xe máy điện",
                       editCustVehicleType == 1 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(13.5f))) {
            editCustVehicleType = 1;
        }

        float actGap = S(8.0f);
        float saveW = floorf((colW - actGap) * 0.62f);
        float cancelW = (colW - actGap) - saveW;
        if (UI::Button(Rectangle{ c4, r2Y + S(22.0f), saveW, S(40.0f) }, "Lưu thay đổi", UI::BTN_PRIMARY, false, S(14.5f))) {
            if (strlen(editCustName) == 0) {
                errCustName = "Họ tên không được để trống!";
            } else {
                float cap = (float)atof(editCustBattery);
                if (cap <= 0.0f) cap = (editCustVehicleType == 1) ? 3.5f : 75.0f;
                float pct = (float)atof(editCustBatPct);
                if (pct < 0.0f) pct = 0.0f;
                if (pct > 100.0f) pct = 100.0f;

                if (um.updateCustomer(editCustId, editCustName, editCustPhone, editCustPlate, editCustCarModel, cap, pct, editCustPassword, editCustVehicleType)) {
                    autoSave();
                    customerStatusMsg = "Cập nhật thông tin khách hàng " + editCustId + " thành công!";
                    toast.Show(customerStatusMsg, UI::TOAST_SUCCESS);
                    showEditCustomerForm = false;
                }
            }
        }
        if (UI::Button(Rectangle{ c4 + saveW + actGap, r2Y + S(22.0f), cancelW, S(40.0f) }, "Hủy", UI::BTN_SECONDARY, false, S(14.5f))) {
            showEditCustomerForm = false;
        }
        curY += formH + S(14.0f);
    }

    // --- BANG DANH SACH KHACH HANG ---
    float tableH = (float)GetScreenHeight() - UI::HelpBarHeight() - curY - S(14.0f);
    string kw = customerSearch;

    MyVector<Customer*> matched;
    for (auto& c : um.getCustomers()) {
        if (!kw.empty()) {
            if (!Algorithm::containsBMH(c.getName(), kw) &&
                !Algorithm::containsBMH(c.getPhone(), kw) &&
                !Algorithm::containsBMH(c.getLicensePlate(), kw) &&
                !Algorithm::containsBMH(c.getId(), kw)) {
                continue;
            }
        }
        matched.push_back(&c);
    }

    const UI::TableColumn cols[] = {
        { "Mã KH",              0.58f, false },
        { "Họ và tên",          1.38f, false },
        { "Số điện thoại",      1.08f, false },
        { "Biển số",            0.96f, false },
        { "Phương tiện & Pin",  2.48f, false },
        { "Số dư ví",           1.32f, true  },
        { "Thao tác",           2.20f, false }
    };
    UI::Table tbl(Rectangle{ startX, curY, contentW, tableH }, cols, 7, S(48.0f));
    tbl.SetSortIndicator(5, customerBalanceSortState);
    tbl.Begin((int)matched.size(), scrollAdminCustomers);

    if (matched.empty()) {
        tbl.EmptyMessage("Không tìm thấy khách hàng nào phù hợp với từ khóa.");
    } else {
        for (int r = tbl.FirstVisibleRow(); r <= tbl.LastVisibleRow(); ++r) {
            Customer* c = matched[(size_t)r];

            tbl.Cell(r, 0, c->getId(), PRIMARY, BOLD);
            tbl.Cell(r, 1, c->getName(), TEXT, BOLD);
            tbl.Cell(r, 2, c->getPhone(), TEXT_SECONDARY, REGULAR);
            tbl.Cell(r, 3, c->getLicensePlate(), TEXT, REGULAR);

            Rectangle vehCell = tbl.CellRect(r, 4);
            bool isMoto = (c->getVehicleType() == VEHICLE_MOTORBIKE);
            float bw = UI::Badge(vehCell.x, vehCell.y + S(12.0f), c->getVehicleTypeName(),
                                 isMoto ? VIOLET_ACCENT : INFO, isMoto ? VIOLET_SOFT : INFO_SOFT, S(12.5f));
            string modelInfo = TextFormat("%s (%.1fkWh)", c->getCarModel().c_str(), c->getBatteryCapacity());
            Theme::Text(Theme::TextFit(modelInfo, vehCell.width - bw - S(6.0f), S(14.5f)),
                        vehCell.x + bw + S(2.0f), vehCell.y + S(15.5f), S(14.5f), TEXT_SECONDARY, REGULAR);

            tbl.Cell(r, 5, formatMoney(c->getBalance()), SUCCESS, BOLD);

            Rectangle actCell = tbl.CellRect(r, 6);
            float bGap = S(5.0f);
            float availW = actCell.width - S(6.0f) - 2.0f * bGap;
            float wNap = floorf(availW * 0.44f);
            float wSua = floorf(availW * 0.28f);
            float wXoa = availW - wNap - wSua;
            float ax = actCell.x + S(2.0f);
            float ay = actCell.y + S(7.0f);
            if (UI::Button(Rectangle{ ax, ay, wNap, S(34.0f) }, "+ Nạp tiền", UI::BTN_SUCCESS, false, S(13.5f))) {
                showTopupModal = true;
                topupTargetCustomerId = c->getId();
                adminTopupMsg = "";
                strcpy(adminTopupAmount, "100000");
                UI::FocusTextBox(adminTopupAmount);
            }
            if (UI::Button(Rectangle{ ax + wNap + bGap, ay, wSua, S(34.0f) }, "Sửa", UI::BTN_SECONDARY, false, S(13.5f))) {
                editCustId = c->getId();
                strncpy(editCustName, c->getName().c_str(), sizeof(editCustName) - 1);
                strncpy(editCustPhone, c->getPhone().c_str(), sizeof(editCustPhone) - 1);
                strncpy(editCustPlate, c->getLicensePlate().c_str(), sizeof(editCustPlate) - 1);
                strncpy(editCustCarModel, c->getCarModel().c_str(), sizeof(editCustCarModel) - 1);
                snprintf(editCustBattery, sizeof(editCustBattery), "%.1f", c->getBatteryCapacity());
                snprintf(editCustBatPct, sizeof(editCustBatPct), "%.0f", c->getBatteryPercent());
                editCustVehicleType = (int)c->getVehicleType();
                memset(editCustPassword, 0, sizeof(editCustPassword));
                errCustName = "";
                showEditCustomerForm = true;
                showAddCustomerForm = false;
                UI::FocusTextBox(editCustName);
            }
            if (UI::Button(Rectangle{ ax + wNap + wSua + 2.0f * bGap, ay, wXoa, S(34.0f) }, "Xóa", UI::BTN_DANGER, false, S(13.5f))) {
                AskConfirm(CONFIRM_DELETE_CUSTOMER, "Xác nhận xóa khách hàng",
                           "Bạn có chắc chắn muốn xóa tài khoản khách hàng [" + c->getId() + "] " + c->getName() + " không?",
                           "Xóa khách hàng", c->getId());
            }
        }
    }
    tbl.End();
}

// =====================================================================
// MODAL HOP THOAI NAP TIEN CHO KHACH HANG
// =====================================================================

void AppUI::DrawAdminTopupModal() {
    Customer* c = um.getCustomerById(topupTargetCustomerId);
    if (!c) {
        showTopupModal = false;
        return;
    }

    Rectangle body = UI::ModalPanel("NẠP TIỀN VÀO VÍ KHÁCH HÀNG", S(520.0f), S(395.0f), PRIMARY);

    Theme::Text(TextFormat("Khách hàng: %s  (Mã: %s)", c->getName().c_str(), c->getId().c_str()),
                body.x, body.y, S(17.0f), TEXT, BOLD);
    Theme::Text(TextFormat("Số dư hiện tại: %s", formatMoney(c->getBalance()).c_str()),
                body.x, body.y + S(28.0f), S(18.0f), SUCCESS, BOLD);

    UI::FieldLabel(body.x, body.y + S(64.0f), "Chọn nhanh mệnh giá nạp", false);
    float qW = (body.width - S(30.0f)) / 4.0f;
    float qY = body.y + S(88.0f);

    const float quickVals[4] = { 50000.0f, 100000.0f, 200000.0f, 500000.0f };
    const char* quickLabels[4] = { "+ 50.000", "+ 100.000", "+ 200.000", "+ 500.000" };
    for (int i = 0; i < 4; ++i) {
        if (UI::Button(Rectangle{ body.x + i * (qW + S(10.0f)), qY, qW, S(40.0f) }, quickLabels[i], UI::BTN_SECONDARY, false, S(15.0f))) {
            um.topupCustomerBalance(c->getId(), quickVals[i]);
            autoSave();
            adminTopupMsg = "Đã nạp thành công " + formatMoney(quickVals[i]) + "!";
            toast.Show(adminTopupMsg, UI::TOAST_SUCCESS);
        }
    }

    UI::FieldLabel(body.x, body.y + S(144.0f), "Hoặc nhập số tiền tùy ý (VND)", true);
    Rectangle topupBox = { body.x, body.y + S(168.0f), body.width - S(155.0f), S(44.0f) };
    bool enterTopup = UI::TextBox(topupBox, adminTopupAmount, sizeof(adminTopupAmount), "Nhập số tiền (VD: 100000)...", UI::TB_NUMERIC, false, false, S(16.5f));

    if (enterTopup || UI::Button(Rectangle{ body.x + body.width - S(145.0f), body.y + S(168.0f), S(145.0f), S(44.0f) }, "Xác nhận nạp", UI::BTN_SUCCESS, false, S(15.5f))) {
        float val = (float)atof(adminTopupAmount);
        if (val > 0.0f) {
            um.topupCustomerBalance(c->getId(), val);
            autoSave();
            adminTopupMsg = "Đã nạp thành công " + formatMoney(val) + "!";
            toast.Show(adminTopupMsg, UI::TOAST_SUCCESS);
        } else {
            adminTopupMsg = "Vui lòng nhập số tiền hợp lệ lớn hơn 0!";
        }
    }

    if (!adminTopupMsg.empty()) {
        bool ok = (adminTopupMsg.find("thành công") != string::npos);
        Theme::Text(adminTopupMsg, body.x, body.y + S(222.0f), S(15.5f), ok ? SUCCESS : DANGER, BOLD);
    }

    if (UI::Button(Rectangle{ body.x + (body.width - S(170.0f)) / 2.0f, body.y + body.height - S(42.0f), S(170.0f), S(42.0f) },
                   "Hoàn tất / Đóng", UI::BTN_PRIMARY, false, S(16.0f)) || IsKeyPressed(KEY_ESCAPE)) {
        showTopupModal = false;
        adminTopupMsg = "";
    }
}

// =====================================================================
// 5. ADMIN: LICH SU HOA DON TOAN HE THONG
// =====================================================================

void AppUI::DrawAdminInvoices() {
    DrawAdminSidebar();
    DrawAdminHeader("Hóa đơn & Thanh toán", "");

    float startX = S(SIDEBAR_W) + S(26.0f);
    float contentW = (float)GetScreenWidth() - startX - S(26.0f);
    float barY = S(HEADER_H) + S(18.0f);

    int smode = sem.getInvoiceSortMode();
    float btnW = S(114.0f);
    float sx = startX + contentW - 4.0f * btnW - 3.0f * S(8.0f);

    bool hasInvFilter = (strlen(invoiceSearch) > 0);
    float clearInvW = hasInvFilter ? S(80.0f) : 0.0f;
    float invSearchW = sx - startX - S(10.0f) - (hasInvFilter ? (clearInvW + S(8.0f)) : 0.0f);
    if (invSearchW < S(180.0f)) invSearchW = S(180.0f);

    Rectangle invSearchBox = { startX, barY, invSearchW, S(42.0f) };
    UI::TextBox(invSearchBox, invoiceSearch, sizeof(invoiceSearch), "Lọc theo mã HĐ, khách hàng hoặc trạm...", UI::TB_NONE, false, false, S(15.5f));

    if (hasInvFilter) {
        if (UI::Button(Rectangle{ startX + invSearchW + S(8.0f), barY, clearInvW, S(42.0f) }, "Xóa lọc", UI::BTN_SECONDARY, false, S(14.5f))) {
            memset(invoiceSearch, 0, sizeof(invoiceSearch));
        }
    }

    if (UI::SortButton(Rectangle{ sx, barY, btnW, S(42.0f) }, "Tiền tăng", smode == 1 ? 1 : 0)) {
        sem.sortInvoicesByAmount(true);
    }
    if (UI::SortButton(Rectangle{ sx + (btnW + S(8.0f)), barY, btnW, S(42.0f) }, "Tiền giảm", smode == 2 ? -1 : 0)) {
        sem.sortInvoicesByAmount(false);
    }
    if (UI::SortButton(Rectangle{ sx + 2.0f * (btnW + S(8.0f)), barY, btnW, S(42.0f) }, "Mới nhất", smode == 4 ? -1 : 0)) {
        sem.sortInvoicesByDate(false);
    }
    if (UI::SortButton(Rectangle{ sx + 3.0f * (btnW + S(8.0f)), barY, btnW, S(42.0f) }, "Cũ nhất", smode == 3 ? 1 : 0)) {
        sem.sortInvoicesByDate(true);
    }

    float tableY = barY + S(54.0f);
    float tableH = (float)GetScreenHeight() - UI::HelpBarHeight() - tableY - S(14.0f);

    string kw = invoiceSearch;
    MyVector<Invoice> invs = sem.getInvoicesForDisplay();

    struct InvRow {
        Invoice inv;
        string custDisplay;
        string stDisplay;
        float kwh;
    };
    MyVector<InvRow> rows;

    for (size_t i = 0; i < invs.size(); ++i) {
        auto& inv = invs[i];
        Customer* cust = um.getCustomerById(inv.getCustomerId());
        string custDisplay = cust ? (inv.getCustomerId() + " - " + cust->getName()) : inv.getCustomerId();

        ChargingSession* ses = sem.getSessionById(inv.getSessionId());
        string stId = ses ? ses->getStationId() : "";
        string pId = ses ? ses->getPortId() : "";
        float kwh = ses ? ses->getEnergyKWh() : 0.0f;
        ChargingStation* st = (!stId.empty()) ? sm.getStationById(stId) : nullptr;
        SwapStation* sw = (!stId.empty() && !st) ? sm.getSwapStationById(stId) : nullptr;
        string stName = st ? st->getName() : (sw ? sw->getName() : "");
        string stDisplay = !stName.empty() ? (stId + " (" + stName + " - " + pId + ")") : (stId + " " + pId);

        if (!kw.empty()) {
            if (!Algorithm::containsBMH(inv.getInvoiceId(), kw) &&
                !Algorithm::containsBMH(custDisplay, kw) &&
                !Algorithm::containsBMH(stDisplay, kw)) {
                continue;
            }
        }
        InvRow item = { inv, custDisplay, stDisplay, kwh };
        rows.push_back(item);
    }

    const UI::TableColumn cols[] = {
        { "Mã hóa đơn",           1.2f, false },
        { "Khách hàng",           1.6f, false },
        { "Trạm sạc / Tủ đổi pin", 2.4f, false },
        { "Điện năng",            1.0f, true  },
        { "Tổng tiền (VND)",      1.3f, true  },
        { "Thời gian lập",        1.4f, true  }
    };
    UI::Table tbl(Rectangle{ startX, tableY, contentW, tableH }, cols, 6, S(48.0f));
    if (smode == 1 || smode == 2) tbl.SetSortIndicator(4, smode == 1 ? 1 : -1);
    else if (smode == 3 || smode == 4) tbl.SetSortIndicator(5, smode == 3 ? 1 : -1);

    tbl.Begin((int)rows.size(), scrollAdminInvoices);
    if (rows.empty()) {
        tbl.EmptyMessage("Không tìm thấy hóa đơn nào phù hợp trong hệ thống.");
    } else {
        for (int r = tbl.FirstVisibleRow(); r <= tbl.LastVisibleRow(); ++r) {
            auto& item = rows[(size_t)r];
            tbl.Cell(r, 0, item.inv.getInvoiceId(), PRIMARY, BOLD);
            tbl.Cell(r, 1, item.custDisplay, TEXT, REGULAR);
            tbl.Cell(r, 2, item.stDisplay, TEXT_SECONDARY, REGULAR);
            tbl.Cell(r, 3, TextFormat("%.2f kWh", item.kwh), VIOLET_ACCENT, BOLD);
            tbl.Cell(r, 4, formatMoney(item.inv.getTotalAmount()), SUCCESS, BOLD);
            tbl.Cell(r, 5, formatTime(item.inv.getDate()), TEXT_SECONDARY, REGULAR);
        }
    }
    tbl.End();
}

// =====================================================================
// 6. GIAO DIEN KHACH HANG (SIDEBAR DONG BO + CAC TAB CHUC NANG)
// =====================================================================

void AppUI::DrawCustomerMenu() {
    Customer* c = (Customer*)um.getLoggedInUser();
    if (!c) return;

    float screenW = (float)GetScreenWidth();
    float screenH = (float)GetScreenHeight() - UI::HelpBarHeight();
    float sideW = S(SIDEBAR_W);
    float headerH = S(HEADER_H);

    // --- Sidebar Khach hang (dong bo phong cach voi Admin) ---
    DrawRectangle(0, 0, (int)sideW, (int)screenH, SIDEBAR);
    Theme::Text("EVC BÁCH KHOA", S(22.0f), S(24.0f), S(20.0f), WHITE, BOLD);
    Theme::Text("Cổng dịch vụ Khách hàng", S(22.0f), S(50.0f), S(13.0f), Color{ 120, 138, 165, 255 }, REGULAR);
    DrawRectangle((int)S(18.0f), (int)S(82.0f), (int)(sideW - S(36.0f)), 1, Color{ 30, 41, 59, 255 });

    float navY = S(100.0f);
    float navH = S(44.0f);
    float navGap = S(8.0f);
    float padX = S(16.0f);

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Trạm sạc & Đổi pin", customerTab == 0)) {
        customerTab = 0;
        customerErrorMsg = "";
        customerSuccessMsg = "";
    }
    navY += navH + navGap;

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Bản đồ & Chỉ đường", customerTab == 3)) {
        customerTab = 3;
        customerErrorMsg = "";
        customerSuccessMsg = "";
    }
    navY += navH + navGap;

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Lịch sử hóa đơn", customerTab == 1)) {
        customerTab = 1;
        customerErrorMsg = "";
        customerSuccessMsg = "";
    }
    navY += navH + navGap;

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Tài khoản & Xe", customerTab == 2)) {
        customerTab = 2;
        customerErrorMsg = "";
        customerSuccessMsg = "";
        loadCustomerProfileFields(c);
    }

    // --- Header Khach hang ---
    float startX = sideW;
    float headerW = screenW - startX;
    DrawRectangle((int)startX, 0, (int)headerW, (int)headerH, SURFACE);
    DrawRectangle((int)startX, (int)headerH - 1, (int)headerW, 1, BORDER_SOFT);

    const char* tabTitles[4] = {
        "Trạm sạc & Tủ đổi pin",
        "Lịch sử hóa đơn của tôi",
        "Tài khoản & Phương tiện",
        "Bản đồ trạm sạc VinFast & Chỉ đường"
    };
    int safeTab = (customerTab >= 0 && customerTab < 4) ? customerTab : 0;
    Theme::Text(tabTitles[safeTab], startX + S(28.0f), (headerH - S(23.0f)) / 2.0f - 1.0f, S(23.0f), TEXT, BOLD);

    float rightEdge = screenW - S(28.0f);
    float btnW = S(112.0f);
    float btnH = S(38.0f);
    Rectangle logoutBtn = { rightEdge - btnW, (headerH - btnH) / 2.0f, btnW, btnH };
    if (UI::Button(logoutBtn, "Đăng xuất", UI::BTN_SECONDARY, false, S(15.5f))) {
        AskConfirm(CONFIRM_LOGOUT, "Xác nhận đăng xuất",
                   "Bạn có chắc chắn muốn đăng xuất khỏi tài khoản Khách hàng không?",
                   "Đăng xuất");
    }

    string roleStr = c->getVehicleTypeName();
    float badgeFs = S(13.5f);
    float badgeW = UI::BadgeWidth(roleStr, badgeFs);
    float badgeH = badgeFs + S(10.0f);
    float badgeX = logoutBtn.x - badgeW - S(14.0f);
    bool isMoto = (c->getVehicleType() == VEHICLE_MOTORBIKE);
    UI::Badge(badgeX, (headerH - badgeH) / 2.0f, roleStr, isMoto ? VIOLET_ACCENT : PRIMARY, isMoto ? VIOLET_SOFT : PRIMARY_SOFT, badgeFs);

    Theme::TextRightAligned(c->getName(), badgeX - S(12.0f), (headerH - S(16.5f)) / 2.0f - 1.0f, S(16.5f), TEXT, BOLD);

    // --- Khu vuc noi dung chinh ---
    float contentX = sideW + S(26.0f);
    float contentW = screenW - contentX - S(26.0f);
    float contentTopY = headerH + S(18.0f);

    // Tab 3 (Ban do & Chi duong): Danh toan bo khong gian cho ban do tuong tac
    if (customerTab == 3) {
        Rectangle mapPanelArea = { contentX, contentTopY, contentW, screenH - contentTopY - S(16.0f) };
        DrawStationMapPanel(mapPanelArea, false);
        return;
    }

    // 3 Card Thong tin nhanh cua Khach hang (Phuong tien, Muc pin, So du vi)
    float sGap = S(18.0f);
    float sCardW = (contentW - 2.0f * sGap) / 3.0f;
    float sCardH = S(92.0f);

    Rectangle cCard1 = { contentX, contentTopY, sCardW, sCardH };
    Theme::AccentCard(cCard1, PRIMARY, 12.0f);
    Theme::Text("Phương tiện đăng ký", cCard1.x + S(20.0f), cCard1.y + S(16.0f), S(14.5f), TEXT_SECONDARY, REGULAR);
    Theme::Text(Theme::TextFit(c->getCarModel() + " (" + c->getLicensePlate() + ")", sCardW - S(30.0f), S(21.0f), BOLD),
                cCard1.x + S(20.0f), cCard1.y + S(44.0f), S(21.0f), TEXT, BOLD);

    Rectangle cCard2 = { contentX + sCardW + sGap, contentTopY, sCardW, sCardH };
    Theme::AccentCard(cCard2, c->getBatteryPercent() >= 25.0f ? SUCCESS : WARNING, 12.0f);
    Theme::Text("Mức pin hiện tại", cCard2.x + S(20.0f), cCard2.y + S(16.0f), S(14.5f), TEXT_SECONDARY, REGULAR);
    Theme::Text(TextFormat("%.0f%%  (%.1f kWh)", c->getBatteryPercent(), c->getBatteryCapacity()),
                cCard2.x + S(20.0f), cCard2.y + S(44.0f), S(22.0f), TEXT, BOLD);

    Rectangle cCard3 = { contentX + 2.0f * (sCardW + sGap), contentTopY, sCardW, sCardH };
    Theme::AccentCard(cCard3, WARNING, 12.0f);
    Theme::Text("Số dư ví điện tử", cCard3.x + S(20.0f), cCard3.y + S(16.0f), S(14.5f), TEXT_SECONDARY, REGULAR);
    Theme::Text(formatMoney(c->getBalance()), cCard3.x + S(20.0f), cCard3.y + S(44.0f), S(22.0f), SUCCESS, BOLD);

    contentTopY += sCardH + S(18.0f);

    if (!customerErrorMsg.empty()) {
        Rectangle banner = { contentX, contentTopY, contentW, S(40.0f) };
        Theme::RoundRect(banner, S(8.0f), DANGER_SOFT);
        Theme::RoundRectLines(banner, S(8.0f), 1.2f, DANGER);
        Theme::Text(customerErrorMsg, contentX + S(16.0f), contentTopY + S(11.0f), S(15.5f), DANGER, BOLD);
        contentTopY += S(50.0f);
    } else if (!customerSuccessMsg.empty()) {
        Rectangle banner = { contentX, contentTopY, contentW, S(40.0f) };
        Theme::RoundRect(banner, S(8.0f), SUCCESS_SOFT);
        Theme::RoundRectLines(banner, S(8.0f), 1.2f, SUCCESS);
        Theme::Text(customerSuccessMsg, contentX + S(16.0f), contentTopY + S(11.0f), S(15.5f), SUCCESS, BOLD);
        contentTopY += S(50.0f);
    }

    // -------------------------------------------------------------
    // TAB 0: TRA CUU TRAM SAC DIEN & TU DOI PIN XE MAY
    // -------------------------------------------------------------
    if (customerTab == 0) {
        float listH = screenH - contentTopY - S(18.0f);
        Rectangle viewArea = { contentX, contentTopY, contentW, listH };

        float totalContentH = S(36.0f);
        for (auto& st : sm.getStations()) {
            totalContentH += S(52.0f);
            if (st.getPorts().empty()) totalContentH += S(40.0f);
            else totalContentH += (float)st.getPorts().size() * S(48.0f);
            totalContentH += S(12.0f);
        }
        totalContentH += S(46.0f) + (float)sm.getSwapStations().size() * S(56.0f) + S(20.0f);

        UI::ScrollArea(viewArea, totalContentH, scrollCustomerStations);
        float boxW = contentW - S(14.0f);

        UI::BeginClip(Rectangle{ viewArea.x, viewArea.y, viewArea.width - S(10.0f), viewArea.height });
        float y = contentTopY - scrollCustomerStations;

        Theme::Text("I. Hệ thống trạm sạc điện (Phục vụ Ô tô điện & Xe máy điện)", contentX, y + S(4.0f), S(18.0f), PRIMARY, BOLD);
        y += S(32.0f);

        for (auto& st : sm.getStations()) {
            Rectangle stCard = { contentX, y, boxW, S(46.0f) };
            Theme::AccentCard(stCard, PRIMARY, 10.0f);

            float stKWh = fmaxf(st.getTotalKWh(), sem.getStationTotalKWh(st.getStationId()));
            float routeBtnW = S(104.0f);
            float routeBtnX = contentX + boxW - routeBtnW - S(12.0f);
            string kwhStr = TextFormat("%.2f kWh", stKWh);
            float kwhRightX = routeBtnX - S(14.0f);
            float maxTitleW = kwhRightX - (contentX + S(18.0f)) - S(95.0f);
            string stTitle = TextFormat("[%s] %s  –  %s", st.getStationId().c_str(), st.getName().c_str(), st.getAddress().c_str());
            Theme::Text(Theme::TextFit(stTitle, maxTitleW, S(16.0f), BOLD),
                        contentX + S(18.0f), y + S(13.0f), S(16.0f), TEXT, BOLD);
            Theme::TextRightAligned(kwhStr, kwhRightX, y + S(14.0f), S(14.5f), VIOLET_ACCENT, BOLD);
            if (UI::Button(Rectangle{ routeBtnX, y + S(7.0f), routeBtnW, S(32.0f) }, "Chỉ đường", UI::BTN_SECONDARY, false, S(13.5f))) {
                customerTab = 3;
                SelectMapStation(st.getStationId(), false, true);
                UI::ResetFocus();
                UI::EndClip();
                return;
            }
            y += S(52.0f);

            if (st.getPorts().empty()) {
                Theme::Text("  (Trạm hiện chưa có cổng sạc nào)", contentX + S(24.0f), y + S(10.0f), S(15.0f), TEXT_MUTED, REGULAR);
                y += S(40.0f);
            } else {
                for (auto& p : st.getPorts()) {
                    float portBoxW = boxW - S(22.0f);
                    Rectangle pRect = { contentX + S(22.0f), y, portBoxW, S(42.0f) };
                    Theme::AccentCard(pRect, portStatusColor(p.getStatus()), 8.0f);

                    string typeStr = (p.getType() == AC_STANDARD) ? "AC Standard" : ((p.getType() == DC_FAST) ? "DC Fast" : "Supercharge");
                    Theme::Text(TextFormat("Trụ %s  •  %s (%.1f kW)", p.getPortId().c_str(), typeStr.c_str(), p.getPowerKW()),
                                pRect.x + S(18.0f), y + S(12.0f), S(16.0f), TEXT, BOLD);
                    Theme::Text(TextFormat("Đơn giá: %s/kWh", formatMoney(p.getPricePerKWh()).c_str()),
                                pRect.x + S(255.0f), y + S(12.0f), S(15.5f), TEXT_SECONDARY, REGULAR);

                    float chargeBtnW = S(148.0f);
                    string stText = (p.getStatus() == AVAILABLE) ? "Trống" : ((p.getStatus() == OCCUPIED) ? "Đang sạc" : "Bảo trì");
                    float stBadgeW = UI::BadgeWidth(stText, S(13.5f));
                    drawPortStatusBadge(pRect.x + portBoxW - chargeBtnW - S(26.0f) - stBadgeW, y + S(9.0f), p.getStatus());

                    if (p.getStatus() == AVAILABLE) {
                        if (UI::Button(Rectangle{ pRect.x + portBoxW - chargeBtnW - S(12.0f), y + S(5.0f), chargeBtnW, S(32.0f) },
                                       "Bắt đầu sạc", UI::BTN_PRIMARY, false, S(14.5f))) {
                            if (c->getBatteryPercent() >= 99.9f) {
                                customerErrorMsg = "Pin xe của bạn đã đầy 100%! Bạn có thể điều chỉnh % pin trong mục 'Tài khoản & Xe'.";
                                toast.Show(customerErrorMsg, UI::TOAST_ERROR);
                            } else if (c->getBalance() < 10000.0f) {
                                customerErrorMsg = "Số dư tài khoản không đủ (Tối thiểu 10.000 VND)! Vui lòng liên hệ Quản trị viên để nạp tiền.";
                                toast.Show(customerErrorMsg, UI::TOAST_ERROR);
                            } else if (sem.startSession(c->getId(), st.getStationId(), p.getPortId(), sm, um)) {
                                customerErrorMsg = "";
                                customerSuccessMsg = "";
                                autoSave();
                                UI::EndClip();
                                UI::ResetFocus();
                                currentState = STATE_CUSTOMER_CHARGING;
                                return;
                            }
                        }
                    } else if (p.getStatus() == OCCUPIED) {
                        Theme::TextRightAligned("Đang có xe sạc", pRect.x + portBoxW - S(16.0f), y + S(12.0f), S(15.0f), DANGER, BOLD);
                    } else {
                        Theme::TextRightAligned("Tạm ngưng bảo trì", pRect.x + portBoxW - S(16.0f), y + S(12.0f), S(15.0f), WARNING, BOLD);
                    }
                    y += S(48.0f);
                }
            }
            y += S(12.0f);
        }

        y += S(6.0f);
        Theme::Text("II. Hệ thống tủ đổi pin nhanh (Chỉ dành cho Xe máy điện)", contentX, y + S(4.0f), S(18.0f), VIOLET_ACCENT, BOLD);
        y += S(32.0f);

        for (auto& sw : sm.getSwapStations()) {
            int availBat = sw.getAvailableBatteries();
            Rectangle swCard = { contentX, y, boxW, S(50.0f) };
            Theme::AccentCard(swCard, availBat > 0 ? SUCCESS : DANGER, 10.0f);

            float swapBtnW = S(148.0f);
            string batStr = TextFormat("Pin sẵn sàng: %d/%d", availBat, sw.getTotalSlots());
            float batBadgeW = UI::BadgeWidth(batStr, S(13.5f));
            float batBadgeX = contentX + boxW - swapBtnW - S(26.0f) - batBadgeW;

            Theme::Text(Theme::TextFit(TextFormat("[%s] %s  –  %s", sw.getStationId().c_str(), sw.getName().c_str(), sw.getAddress().c_str()),
                                       batBadgeX - (contentX + S(28.0f)), S(16.5f), BOLD),
                        contentX + S(18.0f), y + S(8.0f), S(16.5f), TEXT, BOLD);
            Theme::Text(TextFormat("Phí đổi pin: %s / lần", formatMoney(sw.getSwapFee()).c_str()),
                        contentX + S(18.0f), y + S(28.0f), S(14.5f), TEXT_SECONDARY, REGULAR);

            UI::Badge(batBadgeX, y + S(13.0f), batStr,
                      availBat > 0 ? SUCCESS : DANGER, availBat > 0 ? SUCCESS_SOFT : DANGER_SOFT, S(13.5f));

            if (UI::Button(Rectangle{ contentX + boxW - swapBtnW - S(12.0f), y + S(8.0f), swapBtnW, S(34.0f) },
                           "Đổi pin ngay", UI::BTN_ACCENT, availBat <= 0, S(14.5f))) {
                string swapMsg;
                float swKWh = 0.0f, swCost = 0.0f;
                if (sem.swapBattery(c->getId(), sw.getStationId(), sm, um, swapMsg, swKWh, swCost)) {
                    Invoice* lastInv = sem.getLastInvoice(c->getId());
                    receiptInvoiceId = lastInv ? lastInv->getInvoiceId() : "INV_SWAP";
                    receiptStationName = sw.getName();
                    receiptPortId = "Tủ đổi pin (" + sw.getStationId() + ")";
                    receiptKWh = swKWh;
                    receiptCost = swCost;
                    receiptRemainingBal = c->getBalance();
                    receiptFinalBatPct = c->getBatteryPercent();
                    receiptStopReason = swapMsg;
                    customerErrorMsg = "";
                    autoSave();
                    toast.Show("Đổi pin xe máy điện thành công!", UI::TOAST_SUCCESS);
                    UI::EndClip();
                    UI::ResetFocus();
                    currentState = STATE_CUSTOMER_RECEIPT;
                    return;
                } else {
                    customerSuccessMsg = "";
                    customerErrorMsg = swapMsg;
                    toast.Show(swapMsg, UI::TOAST_ERROR);
                }
            }
            y += S(56.0f);
        }

        UI::EndClip();
    }

    // -------------------------------------------------------------
    // TAB 1: LICH SU HOA DON CUA KHACH HANG
    // -------------------------------------------------------------
    else if (customerTab == 1) {
        float tableH = screenH - contentTopY - S(18.0f);

        MyVector<Invoice> myInvs = sem.getInvoicesByCustomer(c->getId());
        Invoice* latestInv = sem.getLastInvoice(c->getId());

        const UI::TableColumn cols[] = {
            { "Mã hóa đơn",        1.3f, false },
            { "Mã phiên",          1.3f, false },
            { "Điểm dịch vụ",      2.2f, false },
            { "Điện năng",         1.0f, true  },
            { "Số tiền thanh toán",1.4f, true  },
            { "Thời gian lập",     1.5f, true  }
        };
        UI::Table tbl(Rectangle{ contentX, contentTopY, contentW, tableH }, cols, 6, S(48.0f));
        tbl.SetSortIndicator(5, -1);
        tbl.Begin((int)myInvs.size(), scrollCustomerInvoices);

        if (myInvs.empty()) {
            tbl.EmptyMessage("Bạn chưa có hóa đơn nào trong hệ thống.");
        } else {
            int n = (int)myInvs.size();
            for (int r = tbl.FirstVisibleRow(); r <= tbl.LastVisibleRow(); ++r) {
                auto& inv = myInvs[(size_t)(n - 1 - r)];
                ChargingSession* ses = sem.getSessionById(inv.getSessionId());
                string stId = ses ? ses->getStationId() : "";
                string pId = ses ? ses->getPortId() : "";
                float kwh = ses ? ses->getEnergyKWh() : 0.0f;
                ChargingStation* st = (!stId.empty()) ? sm.getStationById(stId) : nullptr;
                SwapStation* sw = (!stId.empty() && !st) ? sm.getSwapStationById(stId) : nullptr;
                string stName = st ? st->getName() : (sw ? sw->getName() : stId);
                string stInfo = !stName.empty() ? (stName + " (" + pId + ")") : "--";

                string invLabel = inv.getInvoiceId();
                if (latestInv && latestInv->getInvoiceId() == inv.getInvoiceId()) {
                    invLabel += " (Mới nhất)";
                }

                tbl.Cell(r, 0, invLabel, PRIMARY, BOLD);
                tbl.Cell(r, 1, inv.getSessionId(), TEXT_SECONDARY, REGULAR);
                tbl.Cell(r, 2, stInfo, TEXT, REGULAR);
                tbl.Cell(r, 3, TextFormat("%.2f kWh", kwh), VIOLET_ACCENT, BOLD);
                tbl.Cell(r, 4, formatMoney(inv.getTotalAmount()), SUCCESS, BOLD);
                tbl.Cell(r, 5, formatTime(inv.getDate()), TEXT_SECONDARY, REGULAR);
            }
        }
        tbl.End();
    }

    // -------------------------------------------------------------
    // TAB 2: CAP NHAT THONG TIN XE & DOI MAT KHAU
    // -------------------------------------------------------------
    else if (customerTab == 2) {
        float colW = (contentW - S(20.0f)) / 2.0f;
        float boxH = fminf(S(440.0f), screenH - contentTopY - S(18.0f));

        Rectangle card1 = { contentX, contentTopY, colW, boxH };
        Theme::AccentCard(card1, PRIMARY, 12.0f);
        Theme::Text("CẬP NHẬT THÔNG TIN & PHƯƠNG TIỆN", card1.x + S(24.0f), card1.y + S(18.0f), S(18.0f), PRIMARY, BOLD);

        float lx = card1.x + S(24.0f);
        float rx = card1.x + S(195.0f);
        float iw = card1.width - S(218.0f);
        float fy = card1.y + S(58.0f);
        float rowStep = S(48.0f);

        Theme::Text("Họ và tên *", lx, fy + S(10.0f), S(15.5f), TEXT_SECONDARY, BOLD);
        UI::TextBox(Rectangle{ rx, fy, iw, S(38.0f) }, custProfileName, 64, "Nhập họ và tên...", UI::TB_NONE, false, !errProfileName.empty(), S(15.5f));
        fy += rowStep;

        Theme::Text("Số điện thoại", lx, fy + S(10.0f), S(15.5f), TEXT_SECONDARY, BOLD);
        UI::TextBox(Rectangle{ rx, fy, iw, S(38.0f) }, custProfilePhone, 32, "Nhập số điện thoại...", UI::TB_NONE, false, false, S(15.5f));
        fy += rowStep;

        Theme::Text("Biển số xe", lx, fy + S(10.0f), S(15.5f), TEXT_SECONDARY, BOLD);
        UI::TextBox(Rectangle{ rx, fy, iw, S(38.0f) }, custProfilePlate, 32, "Nhập biển số xe...", UI::TB_NONE, false, false, S(15.5f));
        fy += rowStep;

        Theme::Text("Dòng xe điện", lx, fy + S(10.0f), S(15.5f), TEXT_SECONDARY, BOLD);
        UI::TextBox(Rectangle{ rx, fy, iw, S(38.0f) }, custProfileCarModel, 32, "VD: VinFast VF8 / Feliz S", UI::TB_NONE, false, false, S(15.5f));
        fy += rowStep;

        Theme::Text("Pin (kWh) / % Pin", lx, fy + S(10.0f), S(15.5f), TEXT_SECONDARY, BOLD);
        float hw = (iw - S(10.0f)) / 2.0f;
        UI::TextBox(Rectangle{ rx, fy, hw, S(38.0f) }, custProfileBattery, 32, "kWh", UI::TB_NUMERIC, false, !errProfileBattery.empty(), S(15.5f));
        UI::TextBox(Rectangle{ rx + hw + S(10.0f), fy, hw, S(38.0f) }, custProfileBatPct, 32, "% (0-100)", UI::TB_NUMERIC, false, !errProfileBatPct.empty(), S(15.5f));
        fy += rowStep;

        Theme::Text("Loại phương tiện", lx, fy + S(10.0f), S(15.5f), TEXT_SECONDARY, BOLD);
        if (UI::Button(Rectangle{ rx, fy, hw, S(38.0f) }, "Ô tô điện",
                       custProfileVehicleType == 0 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(15.0f))) {
            custProfileVehicleType = 0;
        }
        if (UI::Button(Rectangle{ rx + hw + S(10.0f), fy, hw, S(38.0f) }, "Xe máy điện",
                       custProfileVehicleType == 1 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(15.0f))) {
            custProfileVehicleType = 1;
        }
        fy += S(50.0f);

        if (UI::Button(Rectangle{ rx, fy, S(210.0f), S(42.0f) }, "Lưu thông tin xe", UI::BTN_PRIMARY, false, S(16.0f))) {
            errProfileName = (strlen(custProfileName) == 0) ? "Họ tên không được để trống!" : "";
            float cap = (float)atof(custProfileBattery);
            float pct = (float)atof(custProfileBatPct);
            errProfileBattery = (cap <= 0.0f) ? "Dung lượng pin > 0!" : "";
            errProfileBatPct = (pct < 0.0f || pct > 100.0f) ? "% Pin từ 0-100!" : "";

            if (errProfileName.empty() && errProfileBattery.empty() && errProfileBatPct.empty()) {
                um.updateCustomer(c->getId(), custProfileName, custProfilePhone,
                                  custProfilePlate, custProfileCarModel, cap, pct, "", custProfileVehicleType);
                autoSave();
                customerErrorMsg = "";
                customerSuccessMsg = "Đã cập nhật thông tin phương tiện (" + c->getVehicleTypeName() + ") thành công!";
                toast.Show(customerSuccessMsg, UI::TOAST_SUCCESS);
            } else {
                customerErrorMsg = !errProfileName.empty() ? errProfileName : (!errProfileBattery.empty() ? errProfileBattery : errProfileBatPct);
            }
        }

        // Card 2: Doi mat khau
        float col2X = contentX + colW + S(20.0f);
        Rectangle card2 = { col2X, contentTopY, colW, boxH };
        Theme::AccentCard(card2, WARNING, 12.0f);
        Theme::Text("ĐỔI MẬT KHẨU ĐĂNG NHẬP", card2.x + S(24.0f), card2.y + S(18.0f), S(18.0f), TEXT, BOLD);

        float p1Y = card2.y + S(70.0f);
        UI::FieldLabel(card2.x + S(24.0f), p1Y, "Mật khẩu hiện tại", true);
        UI::TextBox(Rectangle{ card2.x + S(24.0f), p1Y + S(24.0f), card2.width - S(48.0f), S(42.0f) }, custOldPassword, 64,
                    "Nhập mật khẩu đang sử dụng...", UI::TB_PASSWORD, false, !errOldPass.empty(), S(16.0f));
        UI::FieldError(card2.x + S(24.0f), p1Y + S(70.0f), errOldPass);

        float p2Y = card2.y + S(165.0f);
        UI::FieldLabel(card2.x + S(24.0f), p2Y, "Mật khẩu mới", true);
        UI::TextBox(Rectangle{ card2.x + S(24.0f), p2Y + S(24.0f), card2.width - S(48.0f), S(42.0f) }, custNewPassword, 64,
                    "Nhập mật khẩu mới...", UI::TB_PASSWORD, false, !errNewPass.empty(), S(16.0f));
        UI::FieldError(card2.x + S(24.0f), p2Y + S(70.0f), errNewPass);

        if (UI::Button(Rectangle{ card2.x + S(24.0f), card2.y + S(268.0f), S(220.0f), S(44.0f) }, "Xác nhận đổi mật khẩu", UI::BTN_PRIMARY, false, S(16.0f))) {
            errOldPass = "";
            errNewPass = "";
            if (!c->checkPassword(custOldPassword)) {
                errOldPass = "Mật khẩu hiện tại không chính xác!";
                customerErrorMsg = errOldPass;
                customerSuccessMsg = "";
            } else if (strlen(custNewPassword) == 0) {
                errNewPass = "Mật khẩu mới không được để trống!";
                customerErrorMsg = errNewPass;
                customerSuccessMsg = "";
            } else {
                c->setPassword(custNewPassword);
                autoSave();
                memset(custOldPassword, 0, sizeof(custOldPassword));
                memset(custNewPassword, 0, sizeof(custNewPassword));
                customerErrorMsg = "";
                customerSuccessMsg = "Đổi mật khẩu thành công!";
                toast.Show(customerSuccessMsg, UI::TOAST_SUCCESS);
            }
        }
    }
}

// =====================================================================
// 7. MAN HINH DANG SAC TRUC TIEP
// =====================================================================

void AppUI::DrawCustomerCharging() {
    Customer* c = (Customer*)um.getLoggedInUser();
    if (!c) return;

    ChargingSession* ses = sem.getActiveSession(c->getId());
    if (!ses) {
        currentState = STATE_CUSTOMER_MENU;
        return;
    }

    ChargingStation* st = sm.getStationById(ses->getStationId());
    string stName = st ? st->getName() : ses->getStationId();
    string stAddr = st ? st->getAddress() : "";

    float pwr = 22.0f;
    float prc = 3500.0f;
    if (st) {
        ChargingPort* p = st->getPortById(ses->getPortId());
        if (p) {
            pwr = p->getPowerKW();
            prc = p->getPricePerKWh();
        }
    }
    if (prc <= 0.0f) prc = 3500.0f;

    long long durationSec = time(0) - ses->getStartTime();
    if (durationSec < 0) durationSec = 0;
    int mins = (int)(durationSec / 60);
    int secs = (int)(durationSec % 60);

    float batCap = c->getBatteryCapacity();
    if (batCap <= 0.0f) batCap = 75.0f;
    float startBatPct = c->getBatteryPercent();
    float maxNeededKWh = batCap * (100.0f - startBatPct) / 100.0f;
    if (maxNeededKWh < 0.0f) maxNeededKWh = 0.0f;

    float simulatedHours = (durationSec * 60.0f) / 3600.0f;
    float currentKWh = pwr * simulatedHours;
    if (currentKWh < 0.2f && maxNeededKWh >= 0.2f) currentKWh = 0.2f;

    bool reachedFullBattery = false;
    bool reachedWalletLimit = false;

    if (currentKWh >= maxNeededKWh) {
        currentKWh = maxNeededKWh;
        reachedFullBattery = true;
    }

    float currentCost = currentKWh * prc;

    if (currentCost >= c->getBalance()) {
        currentCost = c->getBalance();
        currentKWh = currentCost / prc;
        reachedWalletLimit = true;
    }

    float currentBatPct = startBatPct + (currentKWh / batCap) * 100.0f;
    if (currentBatPct >= 100.0f) {
        currentBatPct = 100.0f;
        reachedFullBattery = true;
    }

    if (reachedFullBattery || reachedWalletLimit) {
        receiptStationName = stName;
        receiptPortId = ses->getPortId();
        if (sem.endSession(c->getId(), sm, um)) {
            Invoice* lastInv = sem.getLastInvoice(c->getId());
            receiptInvoiceId = lastInv ? lastInv->getInvoiceId() : "INV_AUTO";
            receiptCost = lastInv ? lastInv->getTotalAmount() : currentCost;
            receiptKWh = (prc > 0.0f) ? (receiptCost / prc) : currentKWh;
            receiptRemainingBal = c->getBalance();
            receiptFinalBatPct = c->getBatteryPercent();
            receiptStopReason = reachedFullBattery
                ? "Tự động ngắt sạc: Pin xe đã đầy 100% dung lượng!"
                : "Tự động ngắt sạc: Chi phí sạc đã chạm mức số dư ví hiện tại!";
            autoSave();
            toast.Show(receiptStopReason, UI::TOAST_INFO);
            currentState = STATE_CUSTOMER_RECEIPT;
            return;
        }
    }

    float screenW = (float)GetScreenWidth();
    float screenH = (float)GetScreenHeight() - UI::HelpBarHeight();

    float boxW = fminf(S(780.0f), screenW - S(60.0f));
    float boxH = S(490.0f);
    float boxX = floorf((screenW - boxW) / 2.0f);
    float boxY = floorf((screenH - boxH) / 2.0f);

    Theme::AccentCard(Rectangle{ boxX, boxY, boxW, boxH }, PRIMARY, 16.0f);

    UI::Badge(boxX + S(36.0f), boxY + S(24.0f), "Đang sạc trực tiếp", PRIMARY, PRIMARY_SOFT, S(14.0f));
    Theme::Text("XE CỦA BẠN ĐANG ĐƯỢC SẠC ĐIỆN", boxX + S(36.0f), boxY + S(58.0f), S(26.0f), TEXT, BOLD);
    Theme::Text(TextFormat("Trạm: %s (%s)   •   Cổng sạc: %s (%.1f kW)", stName.c_str(), stAddr.c_str(), ses->getPortId().c_str(), pwr),
                boxX + S(36.0f), boxY + S(92.0f), S(16.0f), TEXT_SECONDARY, REGULAR);

    Rectangle barRect = { boxX + S(36.0f), boxY + S(130.0f), boxW - S(72.0f), S(40.0f) };
    UI::ProgressBar(barRect, currentBatPct / 100.0f, SUCCESS, BORDER_SOFT);
    string statusText = TextFormat("MỨC PIN HIỆN TẠI: %.1f%% / 100%% (Dung lượng tối đa: %.1f kWh)", currentBatPct, batCap);
    Theme::TextCenteredIn(statusText, barRect, S(16.5f), currentBatPct > 45.0f ? WHITE : TEXT, BOLD);

    float cellW = (boxW - S(72.0f) - S(18.0f)) / 2.0f;
    float cellH = S(84.0f);
    float c1X = boxX + S(36.0f);
    float c2X = c1X + cellW + S(18.0f);
    float r1Y = boxY + S(190.0f);
    float r2Y = r1Y + cellH + S(14.0f);

    auto drawMetric = [&](float x, float y, const string& label, const string& val, Color barCol) {
        Rectangle r = { x, y, cellW, cellH };
        Theme::AccentCard(r, barCol, 10.0f);
        Theme::Text(label, x + S(18.0f), y + S(14.0f), S(14.5f), TEXT_SECONDARY, REGULAR);
        Theme::Text(val, x + S(18.0f), y + S(40.0f), S(24.0f), TEXT, BOLD);
    };

    drawMetric(c1X, r1Y, "Thời gian đã sạc (Mô phỏng 60x)", TextFormat("%02d phút %02d giây", mins, secs), PRIMARY);
    drawMetric(c2X, r1Y, "Điện năng đã nạp / Còn thiếu", TextFormat("%.2f / %.2f kWh", currentKWh, maxNeededKWh), VIOLET_ACCENT);
    drawMetric(c1X, r2Y, "Chi phí tạm tính", formatMoney(currentCost), WARNING);
    drawMetric(c2X, r2Y, "Số dư ví hiện tại", formatMoney(c->getBalance()), SUCCESS);

    Theme::Text("Hệ thống tự động ngắt sạc an toàn khi pin đầy 100% hoặc khi chạm giới hạn số dư ví.",
                boxX + S(36.0f), boxY + S(386.0f), S(15.0f), TEXT_SECONDARY, REGULAR);

    float stopBtnW = S(340.0f);
    if (UI::Button(Rectangle{ boxX + (boxW - stopBtnW) / 2.0f, boxY + S(420.0f), stopBtnW, S(48.0f) },
                   "DỪNG SẠC & THANH TOÁN", UI::BTN_DANGER, false, S(17.5f))) {
        receiptStationName = stName;
        receiptPortId = ses->getPortId();

        if (sem.endSession(c->getId(), sm, um)) {
            Invoice* lastInv = sem.getLastInvoice(c->getId());
            receiptInvoiceId = lastInv ? lastInv->getInvoiceId() : "INV_SUCCESS";
            receiptCost = lastInv ? lastInv->getTotalAmount() : currentCost;
            receiptKWh = (prc > 0.0f) ? (receiptCost / prc) : currentKWh;
            receiptRemainingBal = c->getBalance();
            receiptFinalBatPct = c->getBatteryPercent();
            receiptStopReason = "Khách hàng chủ động dừng phiên sạc.";
            autoSave();
            toast.Show("Đã dừng sạc và lập hóa đơn thanh toán!", UI::TOAST_SUCCESS);
            UI::ResetFocus();
            currentState = STATE_CUSTOMER_RECEIPT;
        }
    }
}

// =====================================================================
// 8. MAN HINH BIEN LAI HOA DON
// =====================================================================

void AppUI::DrawCustomerReceipt() {
    Customer* c = (Customer*)um.getLoggedInUser();
    if (!c) return;

    float screenW = (float)GetScreenWidth();
    float screenH = (float)GetScreenHeight() - UI::HelpBarHeight();

    float cardW = fminf(S(580.0f), screenW - S(60.0f));
    float cardH = S(520.0f);
    float cardX = floorf((screenW - cardW) / 2.0f);
    float cardY = floorf((screenH - cardH) / 2.0f);

    Theme::AccentCard(Rectangle{ cardX, cardY, cardW, cardH }, SUCCESS, 16.0f);

    float y = cardY + S(28.0f);
    float leftX = cardX + S(36.0f);
    float rightX = cardX + cardW - S(36.0f);

    UI::Badge(leftX, y, "Thanh toán thành công", SUCCESS, SUCCESS_SOFT, S(14.0f));
    y += S(34.0f);
    Theme::Text("BIÊN LAI HÓA ĐƠN ĐIỆN TỬ", leftX, y, S(25.0f), TEXT, BOLD);
    y += S(38.0f);

    if (!receiptStopReason.empty()) {
        Rectangle noteBox = { leftX, y, cardW - S(72.0f), S(36.0f) };
        Theme::RoundRect(noteBox, S(8.0f), INFO_SOFT);
        Theme::TextCenteredIn(receiptStopReason, noteBox, S(15.0f), PRIMARY, BOLD);
        y += S(48.0f);
    }

    auto drawRow = [&](const string& k, const string& v, Color vc = TEXT, FontWeight vw = BOLD) {
        Theme::Text(k, leftX, y, S(16.0f), TEXT_SECONDARY, REGULAR);
        Theme::TextRightAligned(v, rightX, y, S(16.0f), vc, vw);
        y += S(34.0f);
    };

    drawRow("Mã hóa đơn:", receiptInvoiceId, PRIMARY, BOLD);
    drawRow("Khách hàng:", c->getName() + " (" + c->getId() + ")");
    drawRow("Phương tiện:", "[" + c->getVehicleTypeName() + "] " + c->getCarModel() + " (" + c->getLicensePlate() + ")");
    drawRow("Điểm dịch vụ:", receiptStationName + " - " + receiptPortId);
    drawRow("Điện năng / Mức pin sau dịch vụ:", TextFormat("%.2f kWh   •   Pin đạt %.1f%%", receiptKWh, receiptFinalBatPct), VIOLET_ACCENT, BOLD);

    DrawRectangle((int)leftX, (int)y, (int)(cardW - S(72.0f)), 1, BORDER);
    y += S(16.0f);

    Theme::Text("Tổng tiền đã thanh toán:", leftX, y, S(18.0f), DANGER, BOLD);
    Theme::TextRightAligned(formatMoney(receiptCost), rightX, y, S(21.0f), DANGER, BOLD);
    y += S(36.0f);

    Theme::Text("Số dư ví còn lại:", leftX, y, S(17.0f), SUCCESS, BOLD);
    Theme::TextRightAligned(formatMoney(receiptRemainingBal), rightX, y, S(19.0f), SUCCESS, BOLD);

    float backBtnW = S(280.0f);
    if (UI::Button(Rectangle{ cardX + (cardW - backBtnW) / 2.0f, cardY + cardH - S(62.0f), backBtnW, S(44.0f) },
                   "Quay lại trang chính", UI::BTN_PRIMARY, false, S(16.5f))) {
        UI::ResetFocus();
        currentState = STATE_CUSTOMER_MENU;
    }
}

// =====================================================================
// 9. MODULE BAN DO TRAM SAC VINFAST, CHI DUONG (OSRM) & DONG BO API
// =====================================================================

void AppUI::UnloadTileCache() {
    for (size_t i = 0; i < tileCache.size(); ++i) {
        if (tileCache[i].tex.id != 0) {
            UnloadTexture(tileCache[i].tex);
            tileCache[i].tex.id = 0;
        }
    }
    tileCache.clear();
    tileCacheIndex.clear();
}

void AppUI::PollMapAsyncEvents() {
    mapFrameCounter++;

    // 1. Nhan ket qua dinh vi IP (IP Geolocation API)
    UserLocation newLoc;
    if (MapService::pollLocationResult(newLoc)) {
        if (!mapAutoLocated) {
            mapAutoLocated = true;
            // Neu IP nha mang dat may o tinh khac (VD: Hue/Ha Noi...), giu vi tri khoi tao tai DH Bach Khoa Da Nang
            // de mo ban do len la thay ngay mang luoi tram sac Da Nang (nguoi dung van co the bam "Vi tri cua toi" hoac "Dat vi tri")
            if (MapService::isInDaNang(newLoc.lat, newLoc.lon)) {
                userLocation = newLoc;
                mapCenterLat = newLoc.lat;
                mapCenterLon = newLoc.lon;
            } else {
                userLocation.lat = 16.075016;
                userLocation.lon = 108.152724;
                userLocation.label = "ĐH Bách Khoa Đà Nẵng";
                userLocation.fromApi = false;
                mapCenterLat = 16.0620;
                mapCenterLon = 108.2120;
                mapZoom = 13;
            }
        } else {
            userLocation = newLoc;
            mapCenterLat = newLoc.lat;
            mapCenterLon = newLoc.lon;
            toast.Show("Đã định vị: " + userLocation.label, UI::TOAST_INFO);
            if (!selectedMapStationId.empty()) {
                SelectMapStation(selectedMapStationId, selectedMapIsSwap, false);
            }
        }
    }

    // 2. Nhan ket qua dong bo danh sach tram VinFast tai Da Nang
    MyVector<ApiStationInfo> synced;
    string syncMsg;
    if (MapService::pollSyncResult(synced, syncMsg)) {
        int added = 0, updated = 0;
        sm.syncStationsFromApi(synced, added, updated);
        autoSave();

        // Cap nhat lai lo trinh va can ban do ve trung tam Da Nang
        if (!selectedMapStationId.empty()) {
            SelectMapStation(selectedMapStationId, selectedMapIsSwap, true);
        } else {
            mapCenterLat = 16.0605;
            mapCenterLon = 108.2150;
            mapZoom = 13;
        }

        string doneMsg = syncMsg + TextFormat(" (+%d mới, %d cập nhật)", added, updated);
        stationStatusMsg = doneMsg;
        toast.Show(doneMsg, UI::TOAST_SUCCESS, 4.5);
    }

    // 3. Nhan ket qua tim duong di thuc te (OSRM Routing API)
    RouteResult rRes;
    string rTarget;
    if (MapService::pollRouteResult(rRes, rTarget)) {
        if (rTarget == selectedMapStationId) {
            activeRoute = rRes;
            activeRouteStationId = rTarget;
        }
    }

    // 4. Nap toi da 8 o ban do (PNG/JPEG -> GPU Texture2D) moi frame de tai nhanh va muot 60 FPS
    TilePayload tile;
    int uploaded = 0;
    while (uploaded < 8 && MapService::pollLoadedTile(tile)) {
        uploaded++;
        if (!tile.success || tile.pngBytes.size() < 64) continue;

        size_t existingIdx = 0;
        if (tileCacheIndex.get(tile.key, existingIdx) && existingIdx < tileCache.size()) {
            tileCache[existingIdx].lastUsedFrame = mapFrameCounter;
            continue;
        }

        bool isJpg = (tile.pngBytes[0] == 0xFF && tile.pngBytes[1] == 0xD8);
        const char* imgExt = isJpg ? ".jpg" : ".png";
        Image img = LoadImageFromMemory(imgExt, tile.pngBytes.data(), (int)tile.pngBytes.size());
        if (img.data == nullptr && !tile.diskPath.empty() && FileExists(tile.diskPath.c_str())) {
            img = LoadImage(tile.diskPath.c_str());
        }
        if (img.data == nullptr) {
            // Neu giai ma JPEG that bai -> ban Raylib khong ho tro JPG -> tu dong chuyen sang che do 100% PNG
            if (isJpg && !MapService::isPreferPngTiles()) {
                MapService::setPreferPngTiles(true);
                MapService::reportTileDecodeError("Chuyển sang ảnh PNG (Raylib không hỗ trợ JPG)...");
            } else {
                MapService::reportTileDecodeError(string("Lỗi giải mã ảnh ") + imgExt);
            }
            continue;
        }
        Texture2D tex = LoadTextureFromImage(img);
        UnloadImage(img);
        if (tex.id == 0) continue;
        SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);

        // Gioi han bo nho GPU toi da 256 tile (tu dong day tile lau khong dung nhat - LRU + cho phep tai lai)
        if (tileCache.size() >= 256) {
            size_t victim = 0;
            unsigned int oldest = tileCache[0].lastUsedFrame;
            for (size_t i = 1; i < tileCache.size(); ++i) {
                if (tileCache[i].lastUsedFrame < oldest) {
                    oldest = tileCache[i].lastUsedFrame;
                    victim = i;
                }
            }
            if (tileCache[victim].tex.id != 0) {
                UnloadTexture(tileCache[victim].tex);
            }
            string evictedKey = tileCache[victim].key;
            tileCacheIndex.remove(evictedKey);
            MapService::markTileEvicted(evictedKey);
            tileCache[victim].key = tile.key;
            tileCache[victim].tex = tex;
            tileCache[victim].lastUsedFrame = mapFrameCounter;
            tileCacheIndex.put(tile.key, victim);
        } else {
            CachedTile ct = { tile.key, tex, mapFrameCounter };
            tileCache.push_back(ct);
            tileCacheIndex.put(tile.key, tileCache.size() - 1);
        }
    }
}

void AppUI::FitMapToPoints(double lat1, double lon1, double lat2, double lon2, float mapW, float mapH) {
    mapCenterLat = (lat1 + lat2) * 0.5;
    mapCenterLon = (lon1 + lon2) * 0.5;
    for (int z = 16; z >= 11; --z) {
        double x1, y1, x2, y2;
        MapService::latLonToWorldPixel(lat1, lon1, z, x1, y1);
        MapService::latLonToWorldPixel(lat2, lon2, z, x2, y2);
        double dx = fabs(x2 - x1);
        double dy = fabs(y2 - y1);
        if (dx < mapW * 0.65 && dy < mapH * 0.65) {
            mapZoom = z;
            return;
        }
    }
    mapZoom = 11;
}

void AppUI::SelectMapStation(const string& stationId, bool isSwap, bool centerOnMap) {
    selectedMapStationId = stationId;
    selectedMapIsSwap = isSwap;

    double targetLat = 0.0, targetLon = 0.0;
    bool found = false;
    if (!isSwap) {
        ChargingStation* st = sm.getStationById(stationId);
        if (st && st->hasCoordinates()) {
            targetLat = st->getLatitude();
            targetLon = st->getLongitude();
            found = true;
        }
    } else {
        SwapStation* sw = sm.getSwapStationById(stationId);
        if (sw && sw->hasCoordinates()) {
            targetLat = sw->getLatitude();
            targetLon = sw->getLongitude();
            found = true;
        }
    }

    if (found) {
        if (centerOnMap) {
            FitMapToPoints(userLocation.lat, userLocation.lon, targetLat, targetLon,
                           (float)GetScreenWidth() * 0.52f, (float)GetScreenHeight() * 0.65f);
        }
        activeRoute = RouteResult();
        activeRouteStationId = "";
        MapService::requestRouteAsync(userLocation.lat, userLocation.lon, targetLat, targetLon, stationId);
    }
}

void AppUI::FocusNearestStation(bool requireAvailable) {
    string bestId = "";
    bool bestIsSwap = false;
    double bestDist = 1e9;

    for (size_t i = 0; i < sm.getStations().size(); ++i) {
        auto& st = sm.getStations()[i];
        if (!st.hasCoordinates() || !MapService::isInDaNang(st.getLatitude(), st.getLongitude())) continue;
        if (requireAvailable) {
            bool hasFree = false;
            for (auto& p : st.getPorts()) {
                if (p.getStatus() == AVAILABLE) { hasFree = true; break; }
            }
            if (!hasFree) continue;
        }
        double d = MapService::haversineKm(userLocation.lat, userLocation.lon, st.getLatitude(), st.getLongitude());
        if (d < bestDist) {
            bestDist = d;
            bestId = st.getStationId();
            bestIsSwap = false;
        }
    }

    if (bestId.empty() && !sm.getStations().empty()) {
        bestId = sm.getStations()[0].getStationId();
        bestIsSwap = false;
    }

    if (!bestId.empty()) {
        SelectMapStation(bestId, bestIsSwap, true);
        toast.Show("Đã tìm trạm sạc gần nhất và đang tính lộ trình OSRM...", UI::TOAST_INFO);
    } else {
        toast.Show("Chưa có trạm sạc nào. Hãy nhấn Đồng bộ API VinFast!", UI::TOAST_ERROR);
    }
}

void AppUI::DrawAdminMap() {
    DrawAdminSidebar();
    DrawAdminHeader("Bản đồ trạm sạc VinFast & Chỉ đường", "");

    float startX = S(SIDEBAR_W) + S(24.0f);
    float contentW = (float)GetScreenWidth() - startX - S(24.0f);
    float topY = S(HEADER_H) + S(16.0f);
    float contentH = (float)GetScreenHeight() - UI::HelpBarHeight() - topY - S(12.0f);

    DrawStationMapPanel(Rectangle{ startX, topY, contentW, contentH }, true);
}

void AppUI::DrawStationMapPanel(Rectangle area, bool isAdmin) {
    bool wasPickMode = mapPickLocationMode;
    auto fmtDist = [](double km) -> string {
        if (km < 1.0) return TextFormat("%d m", (int)llround(km * 1000.0));
        if (km < 10.0) return TextFormat("%.2f km", km);
        return TextFormat("%.1f km", km);
    };

    float gap = S(16.0f);
    float sidePanelW = fminf(S(348.0f), area.width * 0.30f);
    if (sidePanelW < S(290.0f)) sidePanelW = S(290.0f);
    float mapW = area.width - sidePanelW - gap;

    // --- THANH CONG CU DIEU KHIEN PHIA TREN BAN DO (CHIA TY LE DONG - KHONG BAO GIO CHONG NUT) ---
    float toolH = S(40.0f);
    float toolGap = S(10.0f);
    Rectangle mapRect = { area.x, area.y + toolH + toolGap, mapW, area.height - toolH - toolGap };
    Rectangle listPanel = { area.x + mapW + gap, area.y, sidePanelW, area.height };

    {
        float bGap = S(8.0f);
        if (isAdmin) {
            float usable = mapW - 3.0f * bGap;
            float wLoc  = floorf(usable * 0.23f);
            float wPick = floorf(usable * 0.20f);
            float wNear = floorf(usable * 0.24f);
            float wSync = usable - wLoc - wPick - wNear;
            float cx = area.x;

            if (UI::Button(Rectangle{ cx, area.y, wLoc, toolH },
                           MapService::isLocating() ? "Đang định vị..." : "Vị trí của tôi",
                           UI::BTN_SECONDARY, MapService::isLocating(), S(13.5f))) {
                MapService::requestCurrentLocationAsync();
            }
            cx += wLoc + bGap;

            if (UI::Button(Rectangle{ cx, area.y, wPick, toolH },
                           mapPickLocationMode ? "Hủy đặt điểm" : "Đặt vị trí",
                           mapPickLocationMode ? UI::BTN_WARNING : UI::BTN_SECONDARY, false, S(13.5f))) {
                mapPickLocationMode = !mapPickLocationMode;
                UI::SetArrowNavEnabled(!mapPickLocationMode);
            }
            cx += wPick + bGap;

            if (UI::Button(Rectangle{ cx, area.y, wNear, toolH }, "Trạm gần nhất", UI::BTN_PRIMARY, false, S(13.5f))) {
                FocusNearestStation(true);
            }
            cx += wNear + bGap;

            bool syncing = MapService::isSyncingStations();
            if (UI::Button(Rectangle{ cx, area.y, wSync, toolH },
                           syncing ? "Đang tải API..." : "Đồng bộ API VinFast",
                           UI::BTN_SUCCESS, syncing, S(13.5f))) {
                MapService::requestVinFastStationsAsync(REGION_DANANG, userLocation.lat, userLocation.lon);
                toast.Show("Đang đồng bộ trạm sạc VinFast từ OpenStreetMap API...", UI::TOAST_INFO);
            }
        } else {
            float usable = mapW - 2.0f * bGap;
            float btnEach = fminf(S(145.0f), floorf(usable / 3.0f));
            float cx = area.x;

            if (UI::Button(Rectangle{ cx, area.y, btnEach, toolH },
                           MapService::isLocating() ? "Đang định vị..." : "Vị trí của tôi",
                           UI::BTN_SECONDARY, MapService::isLocating(), S(13.5f))) {
                MapService::requestCurrentLocationAsync();
            }
            cx += btnEach + bGap;

            if (UI::Button(Rectangle{ cx, area.y, btnEach, toolH },
                           mapPickLocationMode ? "Hủy đặt điểm" : "Đặt vị trí",
                           mapPickLocationMode ? UI::BTN_WARNING : UI::BTN_SECONDARY, false, S(13.5f))) {
                mapPickLocationMode = !mapPickLocationMode;
                UI::SetArrowNavEnabled(!mapPickLocationMode);
            }
            cx += btnEach + bGap;

            if (UI::Button(Rectangle{ cx, area.y, btnEach, toolH }, "Trạm gần nhất", UI::BTN_PRIMARY, false, S(13.5f))) {
                FocusNearestStation(true);
            }
        }
    }

    // --- 1. THU THAP & SAP XEP DANH SACH TRAM THEO KHOANG CACH HAVERSINE (MERGESORT) ---
    struct MapStationEntry {
        string id;
        string name;
        string address;
        double lat;
        double lon;
        double distKm;
        bool isSwap;
        int availCount;
        int totalCount;
        Color pinColor;
    };
    MyVector<MapStationEntry> allEntries;

    for (size_t i = 0; i < sm.getStations().size(); ++i) {
        auto& st = sm.getStations()[i];
        // Chi hien thi cac tram nam trong pham vi TP. Da Nang
        if (!st.hasCoordinates() || !MapService::isInDaNang(st.getLatitude(), st.getLongitude())) continue;
        int freeP = 0, occP = 0;
        for (auto& p : st.getPorts()) {
            if (p.getStatus() == AVAILABLE) freeP++;
            else if (p.getStatus() == OCCUPIED) occP++;
        }
        Color col = (freeP > 0) ? SUCCESS : (occP > 0 ? DANGER : WARNING);
        MapStationEntry e;
        e.id = st.getStationId();
        e.name = st.getName();
        e.address = st.getAddress();
        e.lat = st.getLatitude();
        e.lon = st.getLongitude();
        e.distKm = MapService::haversineKm(userLocation.lat, userLocation.lon, e.lat, e.lon);
        e.isSwap = false;
        e.availCount = freeP;
        e.totalCount = (int)st.getPorts().size();
        e.pinColor = col;
        allEntries.push_back(e);
    }

    for (size_t i = 0; i < sm.getSwapStations().size(); ++i) {
        auto& sw = sm.getSwapStations()[i];
        if (!sw.hasCoordinates()) continue;
        if (!MapService::isInDaNang(sw.getLatitude(), sw.getLongitude())) continue;
        MapStationEntry e;
        e.id = sw.getStationId();
        e.name = sw.getName();
        e.address = sw.getAddress();
        e.lat = sw.getLatitude();
        e.lon = sw.getLongitude();
        e.distKm = MapService::haversineKm(userLocation.lat, userLocation.lon, e.lat, e.lon);
        e.isSwap = true;
        e.availCount = sw.getAvailableBatteries();
        e.totalCount = sw.getTotalSlots();
        e.pinColor = (sw.getAvailableBatteries() > 0) ? VIOLET_ACCENT : DANGER;
        allEntries.push_back(e);
    }

    // Sap xep theo khoang cach Haversine tang dan bang MergeSort (O(n log n))
    allEntries.sort([](const MapStationEntry& a, const MapStationEntry& b) {
        return a.distKm < b.distKm;
    });

    // Neu tram dang chon khong con trong danh sach Da Nang, tu dong chon tram gan nhat
    bool selStillExists = false;
    for (size_t i = 0; i < allEntries.size(); ++i) {
        if (allEntries[i].id == selectedMapStationId && allEntries[i].isSwap == selectedMapIsSwap) {
            selStillExists = true;
            break;
        }
    }
    if ((!selStillExists || selectedMapStationId.empty()) && !allEntries.empty()) {
        SelectMapStation(allEntries[0].id, allEntries[0].isSwap, true);
    }

    // =================================================================
    // PHAN TRAI: KHUNG BAN DO TUONG TAC (OPENSTREETMAP + OSRM ROUTE)
    // =================================================================
    UI::Card(mapRect, RADIUS_LG, Color{ 229, 236, 245, 255 }, true);

    double centerWX = 0.0, centerWY = 0.0;
    MapService::latLonToWorldPixel(mapCenterLat, mapCenterLon, mapZoom, centerWX, centerWY);

    auto geoToScreen = [&](double lat, double lon) -> Vector2 {
        double wx, wy;
        MapService::latLonToWorldPixel(lat, lon, mapZoom, wx, wy);
        return Vector2{
            (float)(mapRect.x + mapRect.width * 0.5 + (wx - centerWX)),
            (float)(mapRect.y + mapRect.height * 0.5 + (wy - centerWY))
        };
    };

    // =================================================================
    // DIEU KHIEN BAN DO 100% BAN PHIM (KHONG SU DUNG CHUOT)
    // - WASD (va phim mui ten khi o che do Dat vi tri): Di chuyen ban do
    // - + / -: Phong to / Thu nho
    // - [ / ]: Chuyen tram truoc / sau
    // - L: Dinh vi | P: Dat vi tri xuat phat | N: Tram gan nhat
    // =================================================================
    if (UI::InputEnabled() && !UI::IsAnyTextBoxFocused()) {
        float panStep = 460.0f * GetFrameTime();
        double panX = 0.0, panY = 0.0;
        if (IsKeyDown(KEY_W) || (mapPickLocationMode && IsKeyDown(KEY_UP)))    panY -= panStep;
        if (IsKeyDown(KEY_S) || (mapPickLocationMode && IsKeyDown(KEY_DOWN)))  panY += panStep;
        if (IsKeyDown(KEY_A) || (mapPickLocationMode && IsKeyDown(KEY_LEFT)))  panX -= panStep;
        if (IsKeyDown(KEY_D) || (mapPickLocationMode && IsKeyDown(KEY_RIGHT))) panX += panStep;

        if (panX != 0.0 || panY != 0.0) {
            double newCWX = centerWX + panX;
            double newCWY = centerWY + panY;
            MapService::worldPixelToLatLon(newCWX, newCWY, mapZoom, mapCenterLat, mapCenterLon);
            if (mapCenterLat > 24.0) mapCenterLat = 24.0;
            if (mapCenterLat < 8.0) mapCenterLat = 8.0;
            if (mapCenterLon < 101.0) mapCenterLon = 101.0;
            if (mapCenterLon > 111.0) mapCenterLon = 111.0;
            MapService::latLonToWorldPixel(mapCenterLat, mapCenterLon, mapZoom, centerWX, centerWY);
        }

        // Phong to / Thu nho bang phim + / -
        if (IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD)) {
            if (mapZoom < 17) {
                mapZoom++;
                MapService::latLonToWorldPixel(mapCenterLat, mapCenterLon, mapZoom, centerWX, centerWY);
            }
        }
        if (IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT)) {
            if (mapZoom > 11) {
                mapZoom--;
                MapService::latLonToWorldPixel(mapCenterLat, mapCenterLon, mapZoom, centerWX, centerWY);
            }
        }

        if (mapPickLocationMode) {
            if (IsKeyPressed(KEY_ESCAPE)) {
                mapPickLocationMode = false;
                UI::SetArrowNavEnabled(true);
            } else if (wasPickMode && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE))) {
                userLocation.lat = mapCenterLat;
                userLocation.lon = mapCenterLon;
                userLocation.label = TextFormat("Vị trí đã chọn (%.4f, %.4f)", mapCenterLat, mapCenterLon);
                userLocation.fromApi = false;
                mapPickLocationMode = false;
                UI::SetArrowNavEnabled(true);
                UI::ConsumeActivation();
                toast.Show("Đã đặt vị trí xuất phát mới tại tâm ngắm bản đồ!", UI::TOAST_SUCCESS);
                if (!selectedMapStationId.empty()) {
                    SelectMapStation(selectedMapStationId, selectedMapIsSwap, false);
                }
            }
        } else {
            if (IsKeyPressed(KEY_L) && !MapService::isLocating()) {
                MapService::requestCurrentLocationAsync();
            } else if (IsKeyPressed(KEY_P)) {
                mapPickLocationMode = true;
                UI::SetArrowNavEnabled(false);
                UI::ConsumeActivation();
            } else if (IsKeyPressed(KEY_N)) {
                FocusNearestStation(true);
            } else if (!allEntries.empty() && (IsKeyPressed(KEY_LEFT_BRACKET) || IsKeyPressed(KEY_RIGHT_BRACKET))) {
                int curS = 0;
                for (int i = 0; i < (int)allEntries.size(); ++i) {
                    if (allEntries[(size_t)i].id == selectedMapStationId && allEntries[(size_t)i].isSwap == selectedMapIsSwap) {
                        curS = i;
                        break;
                    }
                }
                int nEnt = (int)allEntries.size();
                int nextS = IsKeyPressed(KEY_RIGHT_BRACKET) ? (curS + 1) % nEnt : (curS - 1 + nEnt) % nEnt;
                SelectMapStation(allEntries[(size_t)nextS].id, allEntries[(size_t)nextS].isSwap, true);
            }
        }
    }

    // --- Ve noi dung ben trong khung ban do (Clip) ---
    UI::BeginClip(Rectangle{ mapRect.x + 1, mapRect.y + 1, mapRect.width - 2, mapRect.height - 2 });

    // 1. Ve cac o ban do (Esri / OpenStreetMap 256x256) kem Parent-Tile Fallback (khong de o xam)
    MapService::setActiveZoom(mapZoom);
    double topLeftWX = centerWX - mapRect.width * 0.5;
    double topLeftWY = centerWY - mapRect.height * 0.5;
    int minTx = (int)floor(topLeftWX / 256.0);
    int maxTx = (int)floor((topLeftWX + mapRect.width) / 256.0);
    int minTy = (int)floor(topLeftWY / 256.0);
    int maxTy = (int)floor((topLeftWY + mapRect.height) / 256.0);
    int maxIndex = (1 << mapZoom);

    for (int ty = minTy; ty <= maxTy; ++ty) {
        if (ty < 0 || ty >= maxIndex) continue;
        for (int tx = minTx; tx <= maxTx; ++tx) {
            int wTx = ((tx % maxIndex) + maxIndex) % maxIndex;
            float sx = floorf((float)(mapRect.x + tx * 256.0 - topLeftWX));
            float sy = floorf((float)(mapRect.y + ty * 256.0 - topLeftWY));

            string key = MapService::makeTileKey(mapZoom, wTx, ty);
            size_t cacheIdx = 0;
            if (tileCacheIndex.get(key, cacheIdx) && cacheIdx < tileCache.size() && tileCache[cacheIdx].tex.id != 0) {
                tileCache[cacheIdx].lastUsedFrame = mapFrameCounter;
                DrawTexture(tileCache[cacheIdx].tex, (int)sx, (int)sy, WHITE);
            } else {
                // Neu tile dang tai, thu ve phong to tu o cha (z-1..z-3) trong cache de ban do luon kin dep
                bool drewParent = false;
                for (int dz = 1; dz <= 3 && mapZoom - dz >= 11; ++dz) {
                    int pz = mapZoom - dz;
                    int scale = (1 << dz);
                    int ptx = wTx >> dz;
                    int pty = ty >> dz;
                    string pKey = MapService::makeTileKey(pz, ptx, pty);
                    size_t pIdx = 0;
                    if (tileCacheIndex.get(pKey, pIdx) && pIdx < tileCache.size() && tileCache[pIdx].tex.id != 0) {
                        tileCache[pIdx].lastUsedFrame = mapFrameCounter;
                        float subSz = 256.0f / (float)scale;
                        Rectangle src = {
                            (float)(wTx - (ptx << dz)) * subSz,
                            (float)(ty - (pty << dz)) * subSz,
                            subSz, subSz
                        };
                        Rectangle dst = { sx, sy, 256.0f, 256.0f };
                        DrawTexturePro(tileCache[pIdx].tex, src, dst, Vector2{ 0, 0 }, 0.0f, WHITE);
                        drewParent = true;
                        break;
                    }
                }
                if (!drewParent) {
                    DrawRectangle((int)sx, (int)sy, 256, 256, Color{ 235, 240, 247, 255 });
                    DrawRectangleLines((int)sx, (int)sy, 256, 256, Color{ 222, 230, 240, 255 });
                }
                MapService::requestTile(mapZoom, wTx, ty);
            }
        }
    }

    // 2. Ve tuyen duong di (OSRM Road Polyline / Haversine Fallback)
    if (activeRoute.valid && activeRoute.points.size() >= 2) {
        MyVector<Vector2> pts;
        for (size_t i = 0; i < activeRoute.points.size(); ++i) {
            pts.push_back(geoToScreen(activeRoute.points[i].lat, activeRoute.points[i].lon));
        }

        if (activeRoute.isRoadRoute) {
            // Vien trang ben ngoai giup duong di noi bat tren ban do duong pho
            for (size_t i = 0; i + 1 < pts.size(); ++i) {
                DrawLineEx(pts[i], pts[i + 1], S(9.2f), Color{ 255, 255, 255, 245 });
            }
            for (size_t i = 0; i + 1 < pts.size(); ++i) {
                DrawLineEx(pts[i], pts[i + 1], S(5.4f), PRIMARY);
                DrawCircleV(pts[i], S(2.7f), PRIMARY);
            }
        } else {
            Vector2 a = pts[0], b = pts[pts.size() - 1];
            float totalLen = hypotf(b.x - a.x, b.y - a.y);
            int steps = max(2, (int)(totalLen / S(14.0f)));
            for (int k = 0; k < steps; k += 2) {
                float t0 = (float)k / (float)steps;
                float t1 = fminf(1.0f, (float)(k + 1) / (float)steps);
                Vector2 p0 = { a.x + (b.x - a.x) * t0, a.y + (b.y - a.y) * t0 };
                Vector2 p1 = { a.x + (b.x - a.x) * t1, a.y + (b.y - a.y) * t1 };
                DrawLineEx(p0, p1, S(4.2f), PRIMARY);
            }
        }
    }

    // 3. Ve cac ghim (Markers) tram sac & tu doi pin
    int selectedIdx = -1;
    for (size_t i = 0; i < allEntries.size(); ++i) {
        if (allEntries[i].id == selectedMapStationId && allEntries[i].isSwap == selectedMapIsSwap) {
            selectedIdx = (int)i;
        }
    }

    auto drawStationMarker = [&](int idx, bool isSel) {
        const MapStationEntry& e = allEntries[(size_t)idx];
        Vector2 pos = geoToScreen(e.lat, e.lon);
        if (pos.x < mapRect.x - 40 || pos.x > mapRect.x + mapRect.width + 40 ||
            pos.y < mapRect.y - 40 || pos.y > mapRect.y + mapRect.height + 40) {
            return;
        }

        float rad = isSel ? S(16.5f) : S(12.5f);

        if (isSel) {
            float pulse = 0.5f + 0.5f * sinf((float)GetTime() * 4.0f);
            DrawCircleV(pos, rad + S(6.5f + 3.5f * pulse), Theme::WithAlpha(e.pinColor, 75));
        }
        DrawCircleV(Vector2{ pos.x, pos.y + S(2.5f) }, rad, Color{ 15, 23, 42, 75 });
        DrawCircleV(pos, rad + S(2.2f), WHITE);
        DrawCircleV(pos, rad, e.pinColor);

        string labelTxt = e.isSwap ? "P" : TextFormat("%d", e.availCount);
        Theme::TextCenteredIn(labelTxt, Rectangle{ pos.x - rad, pos.y - rad, rad * 2.0f, rad * 2.0f },
                              isSel ? S(13.5f) : S(11.5f), WHITE, BOLD);

        if (isSel) {
            string cap = Theme::TextFit(e.name, S(210.0f), S(13.0f), BOLD);
            float tw = Theme::TextWidth(cap, S(13.0f), BOLD);
            Rectangle tagR = { pos.x - (tw + S(16.0f)) * 0.5f, pos.y - rad - S(32.0f), tw + S(16.0f), S(25.0f) };
            Theme::RoundRect(Rectangle{ tagR.x, tagR.y + 2, tagR.width, tagR.height }, S(6.0f), Color{ 15, 23, 42, 65 });
            Theme::RoundRect(tagR, S(6.0f), SURFACE);
            Theme::RoundRectLines(tagR, S(6.0f), 1.5f, e.pinColor);
            Theme::TextCenteredIn(cap, tagR, S(13.0f), TEXT, BOLD);
        }
    };

    for (int i = 0; i < (int)allEntries.size(); ++i) {
        if (i != selectedIdx) drawStationMarker(i, false);
    }
    if (selectedIdx >= 0) drawStationMarker(selectedIdx, true);

    // 4. Ve vi tri hien tai cua nguoi dung (Cham xanh Radar)
    {
        Vector2 uPos = geoToScreen(userLocation.lat, userLocation.lon);
        float pulse = 0.5f + 0.5f * sinf((float)GetTime() * 3.0f);
        DrawCircleV(uPos, S(15.0f + 7.0f * pulse), Theme::WithAlpha(PRIMARY, (unsigned char)(85 - 45 * pulse)));
        DrawCircleV(uPos, S(9.5f), WHITE);
        DrawCircleV(uPos, S(6.5f), PRIMARY);

        string uTag = "Bạn ở đây";
        float utw = Theme::TextWidth(uTag, S(12.0f), BOLD);
        Rectangle ur = { uPos.x - (utw + S(14.0f)) * 0.5f, uPos.y + S(12.0f), utw + S(14.0f), S(21.0f) };
        Theme::RoundRect(ur, S(10.5f), SIDEBAR);
        Theme::TextCenteredIn(uTag, ur, S(12.0f), WHITE, BOLD);
    }

    // 5. Ve Tam Ngam (Crosshair) o giua ban do khi dang o che do Dat Vi Tri bang ban phim
    if (mapPickLocationMode) {
        float cx = mapRect.x + mapRect.width * 0.5f;
        float cy = mapRect.y + mapRect.height * 0.5f;
        float pulse = 0.5f + 0.5f * sinf((float)GetTime() * 5.0f);
        float arm = S(18.0f);
        float gap = S(6.0f);

        DrawCircleV(Vector2{ cx, cy }, S(16.0f + 5.0f * pulse), Theme::WithAlpha(DANGER, 65));
        DrawCircleLines((int)cx, (int)cy, S(13.0f), DANGER);
        DrawLineEx(Vector2{ cx - arm, cy }, Vector2{ cx - gap, cy }, S(2.4f), DANGER);
        DrawLineEx(Vector2{ cx + gap, cy }, Vector2{ cx + arm, cy }, S(2.4f), DANGER);
        DrawLineEx(Vector2{ cx, cy - arm }, Vector2{ cx, cy - gap }, S(2.4f), DANGER);
        DrawLineEx(Vector2{ cx, cy + gap }, Vector2{ cx, cy + arm }, S(2.4f), DANGER);
        DrawCircleV(Vector2{ cx, cy }, S(3.2f), DANGER);

        string gpsTag = TextFormat("%.4f, %.4f", mapCenterLat, mapCenterLon);
        float gw = Theme::TextWidth(gpsTag, S(12.0f), BOLD) + S(14.0f);
        Rectangle gr = { cx - gw * 0.5f, cy + S(22.0f), gw, S(22.0f) };
        Theme::RoundRect(gr, S(6.0f), Color{ 15, 23, 42, 225 });
        Theme::TextCenteredIn(gpsTag, gr, S(12.0f), WHITE, BOLD);
    }

    // 6. Thanh noi phia tren ban do: Thong tin lo trinh OSRM gon dep (khong con nut Google Maps)
    if (mapPickLocationMode) {
        Rectangle pickBanner = { mapRect.x + S(12.0f), mapRect.y + S(12.0f), mapRect.width - S(24.0f), S(38.0f) };
        Theme::RoundRect(pickBanner, S(10.0f), PRIMARY);
        Theme::TextCenteredIn("Dùng ↑↓←→ / WASD di chuyển tâm ngắm • +/- Zoom • Enter: Đặt vị trí • Esc: Hủy",
                              pickBanner, S(13.5f), WHITE, BOLD);
    } else if (MapService::isRouting() || activeRoute.valid) {
        string infoText = MapService::isRouting()
            ? "Đang tính lộ trình đường bộ (OSRM)..."
            : ("Lộ trình: " + activeRoute.summary);
        float tw = Theme::TextWidth(infoText, S(14.0f), BOLD);
        float barW = fminf(mapRect.width - S(24.0f), tw + S(32.0f));
        Rectangle rBar = { mapRect.x + S(12.0f), mapRect.y + S(12.0f), barW, S(38.0f) };
        Theme::Shadow(rBar, S(10.0f), 1.0f);
        Theme::RoundRect(rBar, S(10.0f), Color{ 255, 255, 255, 245 });
        Theme::RoundRectLines(rBar, S(10.0f), 1.3f, PRIMARY);
        Theme::Text(Theme::TextFit(infoText, barW - S(24.0f), S(14.0f), BOLD),
                    rBar.x + S(14.0f), rBar.y + S(10.0f), S(14.0f), PRIMARY, BOLD);
    }

    // 7. Thanh chu thich gon ghep goc duoi trai (khong chong cheo Zoom)
    {
        float legW = isAdmin ? S(282.0f) : S(205.0f);
        if (legW < mapRect.width - S(220.0f)) {
            Rectangle legBox = { mapRect.x + S(12.0f), mapRect.y + mapRect.height - S(34.0f), legW, S(24.0f) };
            Theme::RoundRect(legBox, S(6.0f), Color{ 255, 255, 255, 225 });
            Theme::RoundRectLines(legBox, S(6.0f), 1.0f, BORDER_SOFT);
            float lx = legBox.x + S(10.0f);
            float ly = legBox.y + S(4.0f);
            lx += UI::LegendDot(lx, ly, SUCCESS, "Trống", 12.5f);
            lx += UI::LegendDot(lx, ly, DANGER, "Bận", 12.5f);
            if (isAdmin) {
                lx += UI::LegendDot(lx, ly, WARNING, "Bảo trì", 12.5f);
            }
            UI::LegendDot(lx, ly, VIOLET_ACCENT, "Đổi pin", 12.5f);
        }
    }

    // 8. Nut Zoom (+ / -) & Ban quyen ban do goc duoi phai (doc lap, khong bi de)
    {
        float zx = mapRect.x + mapRect.width - S(48.0f);
        float zy = mapRect.y + mapRect.height - S(112.0f);
        if (UI::Button(Rectangle{ zx, zy, S(36.0f), S(34.0f) }, "+", UI::BTN_SECONDARY, mapZoom >= 17, S(19.0f))) {
            mapZoom++;
        }
        Rectangle zLbl = { zx, zy + S(36.0f), S(36.0f), S(22.0f) };
        Theme::RoundRect(zLbl, S(6.0f), Color{ 255, 255, 255, 230 });
        Theme::TextCenteredIn(TextFormat("Z%d", mapZoom), zLbl, S(11.5f), TEXT_SECONDARY, BOLD);
        if (UI::Button(Rectangle{ zx, zy + S(60.0f), S(36.0f), S(34.0f) }, "-", UI::BTN_SECONDARY, mapZoom <= 11, S(19.0f))) {
            mapZoom--;
        }

        string attr = "© Esri • OpenStreetMap • OSRM";
        float aw = Theme::TextWidth(attr, S(11.0f), REGULAR);
        Rectangle ar = { zx - aw - S(18.0f), mapRect.y + mapRect.height - S(28.0f), aw + S(12.0f), S(18.0f) };
        Theme::RoundRect(ar, S(4.0f), Color{ 255, 255, 255, 220 });
        Theme::TextCenteredIn(attr, ar, S(11.0f), TEXT_SECONDARY, REGULAR);
    }

    // 9. Hien thi thong bao chan doan + nut Thu lai neu toan bo o ban do chua tai duoc
    if (tileCache.empty()) {
        string tileErr = MapService::getLastTileError();
        if (!tileErr.empty()) {
            string msg = "Lỗi tải bản đồ (" + tileErr + ")";
            float tw = Theme::TextWidth(msg, S(13.0f), BOLD);
            float retryW = S(76.0f);
            float boxW = fminf(mapRect.width - S(24.0f), tw + retryW + S(32.0f));
            Rectangle eBar = { mapRect.x + mapRect.width - boxW - S(12.0f), mapRect.y + S(12.0f), boxW, S(36.0f) };
            Theme::RoundRect(eBar, S(8.0f), WARNING_SOFT);
            Theme::RoundRectLines(eBar, S(8.0f), 1.2f, WARNING);
            Theme::Text(Theme::TextFit(msg, boxW - retryW - S(22.0f), S(13.0f), BOLD),
                        eBar.x + S(10.0f), eBar.y + S(10.0f), S(13.0f), WARNING, BOLD);
            if (UI::Button(Rectangle{ eBar.x + eBar.width - retryW - S(5.0f), eBar.y + S(4.0f), retryW, S(28.0f) },
                           "Thử lại", UI::BTN_WARNING, false, S(12.5f))) {
                MapService::resetTileRequests();
            }
        }
    }

    UI::EndClip();

    // =================================================================
    // PHAN PHAI: DANH SACH TRAM GAN NHAT + CHI TIET TRAM DANG CHON
    // =================================================================
    UI::Card(listPanel, RADIUS_LG, SURFACE, true);
    float px = listPanel.x + S(14.0f);
    float pw = listPanel.width - S(28.0f);
    float py = listPanel.y + S(14.0f);

    Theme::Text("Trạm sạc quanh bạn", px, py, S(17.5f), TEXT, BOLD);
    Theme::TextRightAligned(TextFormat("%d điểm", (int)allEntries.size()), px + pw, py + S(2.0f), S(14.0f), PRIMARY, BOLD);
    py += S(24.0f);

    Theme::Text(Theme::TextFit("Xuất phát: " + userLocation.label, pw, S(13.0f), REGULAR),
                px, py, S(13.0f), TEXT_SECONDARY, REGULAR);
    py += S(22.0f);

    UI::TextBox(Rectangle{ px, py, pw, S(36.0f) }, mapSearch, sizeof(mapSearch),
                "Tìm trạm theo tên, địa chỉ...", UI::TB_NONE, false, false, S(14.0f));
    py += S(44.0f);

    string kw = mapSearch;
    MyVector<int> filteredIdx;
    for (int i = 0; i < (int)allEntries.size(); ++i) {
        if (!kw.empty() &&
            !Algorithm::containsBMH(allEntries[(size_t)i].name, kw) &&
            !Algorithm::containsBMH(allEntries[(size_t)i].address, kw) &&
            !Algorithm::containsBMH(allEntries[(size_t)i].id, kw)) {
            continue;
        }
        filteredIdx.push_back(i);
    }

    // Phan chi tiet tram dang chon gon dep o day panel phai
    float detailH = (selectedIdx >= 0) ? S(168.0f) : 0.0f;
    float listAreaH = (listPanel.y + listPanel.height - S(12.0f)) - py - (detailH > 0.0f ? (detailH + S(10.0f)) : 0.0f);
    if (listAreaH < S(120.0f)) listAreaH = S(120.0f);

    Rectangle scrollView = { px, py, pw, listAreaH };
    float itemH = S(62.0f);
    float itemGap = S(7.0f);
    float totalH = (float)filteredIdx.size() * (itemH + itemGap) + S(6.0f);
    UI::ScrollArea(scrollView, totalH, scrollMapList);

    UI::BeginClip(Rectangle{ scrollView.x, scrollView.y, scrollView.width - S(10.0f), scrollView.height });
    float itemW = scrollView.width - S(12.0f);

    if (filteredIdx.empty()) {
        Theme::TextCenteredIn("Không có trạm phù hợp.", Rectangle{ scrollView.x, scrollView.y, itemW, S(80.0f) },
                              S(14.5f), TEXT_MUTED, BOLD);
    } else {
        for (int k = 0; k < (int)filteredIdx.size(); ++k) {
            float iy = scrollView.y + k * (itemH + itemGap) - scrollMapList;
            if (iy + itemH < scrollView.y - itemH * 1.5f || iy > scrollView.y + scrollView.height + itemH * 1.5f) continue;

            int idx = filteredIdx[(size_t)k];
            const MapStationEntry& e = allEntries[(size_t)idx];
            bool isSel = (idx == selectedIdx);

            Rectangle card = { scrollView.x, iy, itemW, itemH };
            bool cardFocused = UI::IsItemFocused(card, "item");
            Color bg = isSel ? PRIMARY_SOFT : (cardFocused ? SURFACE_ALT : SURFACE);
            Theme::RoundRect(card, S(9.0f), bg);
            Theme::RoundRectLines(card, S(9.0f), isSel ? 1.8f : 1.0f, isSel ? PRIMARY : BORDER);
            Theme::RoundRect(Rectangle{ card.x, card.y + S(2.0f), S(4.5f), card.height - S(4.0f) }, S(2.5f), e.pinColor);

            string distStr = fmtDist(e.distKm);
            float distW = Theme::TextWidth(distStr, S(13.0f), BOLD);
            Theme::Text(Theme::TextFit(e.name, itemW - distW - S(26.0f), S(14.0f), BOLD),
                        card.x + S(12.0f), card.y + S(8.0f), S(14.0f), TEXT, BOLD);
            Theme::TextRightAligned(distStr, card.x + itemW - S(8.0f), card.y + S(8.0f), S(13.0f), PRIMARY, BOLD);

            Theme::Text(Theme::TextFit(e.address, itemW - S(22.0f), S(12.0f), REGULAR),
                        card.x + S(12.0f), card.y + S(27.0f), S(12.0f), TEXT_SECONDARY, REGULAR);

            string statusTxt = e.isSwap
                ? TextFormat("Tủ đổi pin • %d/%d pin đầy", e.availCount, e.totalCount)
                : TextFormat("[%s] %d/%d cổng trống", e.id.c_str(), e.availCount, e.totalCount);
            Theme::Text(statusTxt, card.x + S(12.0f), card.y + S(43.0f), S(12.0f), e.pinColor, BOLD);

            if (UI::Clicked(card)) {
                SelectMapStation(e.id, e.isSwap, true);
            }
        }
    }
    UI::EndClip();

    // --- CARD CHI TIET & HANH DONG CHO TRAM DANG CHON (GON, CAN DOI) ---
    if (selectedIdx >= 0) {
        const MapStationEntry& sel = allEntries[(size_t)selectedIdx];
        Rectangle dCard = { px, listPanel.y + listPanel.height - detailH - S(12.0f), pw, detailH };
        Theme::RoundRect(dCard, S(12.0f), SURFACE_ALT);
        Theme::RoundRectLines(dCard, S(12.0f), 1.4f, PRIMARY);

        float dx = dCard.x + S(12.0f);
        float dw = dCard.width - S(24.0f);
        float dy = dCard.y + S(10.0f);

        float b1 = UI::Badge(dx, dy, sel.isSwap ? "Tủ đổi pin" : ("Trạm " + sel.id),
                             sel.isSwap ? VIOLET_ACCENT : PRIMARY,
                             sel.isSwap ? VIOLET_SOFT : PRIMARY_SOFT, S(12.0f));
        string availTag = sel.isSwap
            ? TextFormat("%d/%d pin", sel.availCount, sel.totalCount)
            : TextFormat("%d/%d trống", sel.availCount, sel.totalCount);
        UI::Badge(dx + b1, dy, availTag, sel.pinColor,
                  sel.availCount > 0 ? SUCCESS_SOFT : DANGER_SOFT, S(12.0f));

        Theme::TextRightAligned(fmtDist(activeRoute.valid ? activeRoute.distanceKm : sel.distKm),
                                dx + dw, dy + S(3.0f), S(14.0f), PRIMARY, BOLD);
        dy += S(28.0f);

        Theme::Text(Theme::TextFit(sel.name, dw, S(15.0f), BOLD), dx, dy, S(15.0f), TEXT, BOLD);
        dy += S(21.0f);
        Theme::Text(Theme::TextFit(sel.address, dw, S(12.5f), REGULAR), dx, dy, S(12.5f), TEXT_SECONDARY, REGULAR);
        dy += S(20.0f);

        string routeLine = MapService::isRouting()
            ? "Đang tìm lộ trình thực tế (OSRM)..."
            : (activeRoute.valid ? activeRoute.summary : TextFormat("GPS: %.5f, %.5f", sel.lat, sel.lon));
        Theme::Text(Theme::TextFit(routeLine, dw, S(13.0f), BOLD), dx, dy, S(13.0f), SUCCESS, BOLD);

        float actY = dCard.y + dCard.height - S(46.0f);

        if (isAdmin) {
            if (UI::Button(Rectangle{ dx, actY, dw, S(36.0f) }, "Quản lý trạm & cổng sạc", UI::BTN_PRIMARY, false, S(14.0f))) {
                UI::ResetFocus();
                currentState = STATE_ADMIN_STATIONS;
            }
        } else {
            Customer* cust = (Customer*)um.getLoggedInUser();
            if (!sel.isSwap) {
                ChargingStation* stObj = sm.getStationById(sel.id);
                string freePortId = "";
                if (stObj) {
                    for (auto& p : stObj->getPorts()) {
                        if (p.getStatus() == AVAILABLE) { freePortId = p.getPortId(); break; }
                    }
                }
                if (UI::Button(Rectangle{ dx, actY, dw, S(36.0f) },
                               freePortId.empty() ? "Hiện đã hết cổng trống" : ("Bắt đầu sạc ngay (" + freePortId + ")"),
                               UI::BTN_SUCCESS, freePortId.empty(), S(14.0f))) {
                    if (cust && !freePortId.empty()) {
                        if (cust->getBatteryPercent() >= 99.9f) {
                            toast.Show("Pin xe của bạn đã đầy 100%!", UI::TOAST_ERROR);
                        } else if (cust->getBalance() < 10000.0f) {
                            toast.Show("Số dư ví tối thiểu 10.000 VND để sạc!", UI::TOAST_ERROR);
                        } else if (sem.startSession(cust->getId(), sel.id, freePortId, sm, um)) {
                            autoSave();
                            UI::ResetFocus();
                            currentState = STATE_CUSTOMER_CHARGING;
                            return;
                        }
                    }
                }
            } else {
                if (UI::Button(Rectangle{ dx, actY, dw, S(36.0f) }, "Đổi pin ngay tại tủ này",
                               UI::BTN_ACCENT, sel.availCount <= 0, S(14.0f))) {
                    if (cust) {
                        string swapMsg;
                        float swKWh = 0.0f, swCost = 0.0f;
                        if (sem.swapBattery(cust->getId(), sel.id, sm, um, swapMsg, swKWh, swCost)) {
                            Invoice* lastInv = sem.getLastInvoice(cust->getId());
                            receiptInvoiceId = lastInv ? lastInv->getInvoiceId() : "INV_SWAP";
                            receiptStationName = sel.name;
                            receiptPortId = "Tủ đổi pin (" + sel.id + ")";
                            receiptKWh = swKWh;
                            receiptCost = swCost;
                            receiptRemainingBal = cust->getBalance();
                            receiptFinalBatPct = cust->getBatteryPercent();
                            receiptStopReason = swapMsg;
                            autoSave();
                            toast.Show("Đổi pin xe máy điện thành công!", UI::TOAST_SUCCESS);
                            UI::ResetFocus();
                            currentState = STATE_CUSTOMER_RECEIPT;
                            return;
                        } else {
                            toast.Show(swapMsg, UI::TOAST_ERROR);
                        }
                    }
                }
            }
        }
    }
}
