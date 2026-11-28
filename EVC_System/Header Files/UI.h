#pragma once
#include "Managers.h"
#include "MapService.h"
#include "Theme.h"
#include "UIComponents.h"
#include "raylib.h"
#include <string>

using namespace std;

// =====================================================================
// ENUM TRANG THAI MAN HINH GIAO DIEN (APP STATE)
// =====================================================================

/**
 * @brief Enum quan ly cac trang thai man hinh trong ung dung (State Pattern)
 */
enum AppState {
    STATE_LOGIN,                // Man hinh Dang nhap
    STATE_ADMIN_DASHBOARD,      // Man hinh Tong quan (Dashboard) cho Admin
    STATE_ADMIN_STATIONS,       // Man hinh Quan ly tram sac & tu doi pin cho Admin
    STATE_ADMIN_MAP,            // Man hinh Ban do tram sac VinFast & Chi duong cho Admin
    STATE_ADMIN_CUSTOMERS,      // Man hinh Quan ly khach hang & nap tien cho Admin
    STATE_ADMIN_INVOICES,       // Man hinh Quan ly hoa don toan he thong cho Admin
    STATE_CUSTOMER_MENU,        // Man hinh Menu chinh cho Khach hang
    STATE_CUSTOMER_CHARGING,    // Man hinh Dang thuc hien sac xe cho Khach hang
    STATE_CUSTOMER_RECEIPT      // Man hinh Bien lai hoa don sau khi dung sac / doi pin
};

// =====================================================================
// LOP QUAN LY GIAO DIEN NGUOI DUNG (APP UI)
// =====================================================================

class AppUI {
private:
    UserManager& um;
    StationManager& sm;
    SessionManager& sem;

    AppState currentState;      // Trang thai man hinh hien tai
    Font uiFont;                // Phong chu he thong Segoe UI giup chu to ro, min mang
    Texture2D loginBgTexture;   // Anh nen toa nha truong Bach Khoa cho man hinh dang nhap
    UI::ToastManager toast;     // Thong bao toast tu bien mat sau vai giay

    void autoSave() {
        DataManager::saveAll(um, sm, sem);
    }

    // --- Trang thai Man hinh Dang nhap ---
    char loginUsername[64];
    char loginPassword[64];
    bool loginUsernameActive;
    bool loginPasswordActive;
    bool showLoginPassword;     // Bat/tat hien thi mat khau o DrawLogin
    bool loginError;
    string loginErrorMsg;
    string errLoginUser;
    string errLoginPass;

    // --- Trang thai Cuon Chuot (Mouse Wheel Scroll Offsets) ---
    float scrollAdminDashboard;
    float scrollAdminStations;
    float scrollAdminCustomers;
    float scrollAdminInvoices;
    float scrollCustomerStations;
    float scrollCustomerInvoices;

    // --- Trang thai Sidebar Admin ---
    int adminMenuSelected;

    // --- Trang thai Sap xep hien tai (hien thi mui ten chieu sap xep) ---
    int customerBalanceSortState;   // 0: chua sap xep, 1: tang dan, -1: giam dan

    // --- Trang thai Form Them Tram sac (Admin) ---
    char newStationName[128];
    char newStationAddress[128];
    bool activeStationName;
    bool activeStationAddress;
    string stationStatusMsg;
    bool showAddStationForm;
    string errStationName;
    string errStationAddress;

    // --- Trang thai Form Sua Tram sac (Admin - updateStation) ---
    bool showEditStationForm;
    string editStationId;
    char editStationName[128];
    char editStationAddress[128];
    bool activeEditStationName;
    bool activeEditStationAddress;

    // --- Trang thai Form Them/Sua Tu Doi Pin (SwapStation - Admin) ---
    bool showAddSwapForm;
    bool showEditSwapForm;
    string editSwapStationId;
    char swapStationName[128];
    char swapStationAddress[128];
    char swapStationSlots[32];
    char swapStationFee[32];
    int activeSwapField;
    string errSwapName;
    string errSwapAddress;
    string errSwapSlots;
    string errSwapFee;

    // --- Trang thai Form Them Cong sac vao Tram (Admin) ---
    string targetStationIdForPort;
    int selectedPortType;       // 0: AC Standard, 1: DC Fast, 2: Supercharge
    char newPortPower[32];
    char newPortPrice[32];
    bool activePortPower;
    bool activePortPrice;
    bool showAddPortForm;
    string errPortPower;
    string errPortPrice;

    // --- Trang thai Form Sua Don gia Cong sac (Admin - updatePortPrice) ---
    bool showEditPortPriceForm;
    string editPortStationId;
    string editPortId;
    char editPortPriceBuf[32];
    bool activeEditPortPrice;

    // --- Trang thai Quan ly & Them/Sua Khach hang (Admin) ---
    char customerSearch[128];
    bool activeCustomerSearch;
    bool showAddCustomerForm;
    char newCustUsername[64];
    char newCustPassword[64];
    char newCustName[64];
    char newCustPhone[32];
    char newCustPlate[32];
    char newCustCarModel[32];
    char newCustBattery[32];
    char newCustBalance[32];
    int newCustVehicleType;     // 0: O to dien, 1: Xe may dien
    int activeCustField;
    string customerStatusMsg;
    string errCustUsername;
    string errCustPassword;
    string errCustName;
    string errCustBattery;
    string errCustBalance;

    // --- Form Sua Khach hang (Admin CRUD) ---
    bool showEditCustomerForm;
    string editCustId;
    char editCustName[64];
    char editCustPhone[32];
    char editCustPlate[32];
    char editCustCarModel[32];
    char editCustBattery[32];
    char editCustBatPct[32];
    char editCustPassword[64];
    int editCustVehicleType;    // 0: O to dien, 1: Xe may dien
    int activeEditCustField;

    // --- Trang thai Tim kiem/Loc Hoa don (Admin) ---
    char invoiceSearch[128];
    bool activeInvoiceSearch;

    // --- Trang thai Admin Nap Tien cho Khach hang ---
    bool showTopupModal;
    string topupTargetCustomerId;
    char adminTopupAmount[32];
    bool activeAdminTopup;
    string adminTopupMsg;

    // --- Trang thai Giao dien Khach hang ---
    int customerTab;            // 0: Tra cuu & Sac/Doi pin, 1: Lich su hoa don, 2: Tai khoan & Xe cua toi
    string customerErrorMsg;
    string customerSuccessMsg;

    // --- Form Cap nhat Thong tin Xe & Doi Mat khau cua Khach hang ---
    char custProfileName[64];
    char custProfilePhone[32];
    char custProfilePlate[32];
    char custProfileCarModel[32];
    char custProfileBattery[32];
    char custProfileBatPct[32];
    int custProfileVehicleType; // 0: O to dien, 1: Xe may dien
    char custOldPassword[64];
    char custNewPassword[64];
    int activeCustProfileField;
    string errProfileName;
    string errProfileBattery;
    string errProfileBatPct;
    string errOldPass;
    string errNewPass;

    // --- Du lieu Bien lai Hoa don (Receipt) sau khi dung sac / doi pin ---
    string receiptInvoiceId;
    string receiptStationName;
    string receiptPortId;
    float receiptKWh;
    float receiptCost;
    float receiptRemainingBal;
    float receiptFinalBatPct;
    string receiptStopReason;

    // --- Trang thai Ban do, Chi duong (OSRM) & Dong bo API VinFast ---
    struct CachedTile {
        string key;
        Texture2D tex;
        unsigned int lastUsedFrame;
    };
    MyVector<CachedTile> tileCache;
    MyHashMap<size_t> tileCacheIndex;
    unsigned int mapFrameCounter;

    double mapCenterLat;
    double mapCenterLon;
    int mapZoom;
    bool mapDragging;
    Vector2 mapDragStartMouse;
    double mapDragStartWorldX;
    double mapDragStartWorldY;
    bool mapPickLocationMode;
    bool mapAutoLocated;

    UserLocation userLocation;
    string selectedMapStationId;
    bool selectedMapIsSwap;
    RouteResult activeRoute;
    string activeRouteStationId;
    char mapSearch[128];
    float scrollMapList;

    bool showApiSyncPanel;
    int selectedSyncRegion;     // 0: Da Nang, 1: Quanh vi tri toi, 2: Ha Noi, 3: TP.HCM

    // --- Hop thoai xac nhan thao tac nguy hiem (Xoa / Dang xuat) ---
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
    AppUI(UserManager& u, StationManager& s, SessionManager& se);
    ~AppUI();

    void Init();
    void UpdateDrawFrame();

    void DrawTextUI(const string& text, float posX, float posY, float fontSize, Color color);
    void DrawTextUICentered(const string& text, float posY, float fontSize, Color color);

private:
    void DrawLogin();
    void DrawAdminDashboard();
    void DrawAdminStations();
    void DrawAdminMap();
    void DrawAdminCustomers();
    void DrawAdminInvoices();

    void DrawCustomerMenu();
    void DrawCustomerCharging();
    void DrawCustomerReceipt();

    void DrawStationMapPanel(Rectangle area, bool isAdmin);
    void PollMapAsyncEvents();
    void SelectMapStation(const string& stationId, bool isSwap, bool centerOnMap);
    void FocusNearestStation(bool requireAvailable);
    void FitMapToPoints(double lat1, double lon1, double lat2, double lon2, float mapW, float mapH);
    void UnloadTileCache();

    void DrawAdminSidebar();
    void DrawAdminHeader(const string& pageTitle, const string& subtitle);
    void DrawAdminTopupModal();
    void DrawConfirmModal();
    void AskConfirm(ConfirmAction action, const string& title, const string& msg,
                    const string& okLabel, const string& id1 = "", const string& id2 = "");
    void ClearStationForms();
    void loadCustomerProfileFields(Customer* c);
    void DrawVerticalScrollbar(Rectangle viewArea, float contentHeight, float& scrollOffset);
};
