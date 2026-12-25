#pragma once
#include "Managers.h"
#include "MapService.h"
#include "Theme.h"
#include "UIComponents.h"
#include "raylib.h"
#include <string>

using namespace std;

// =====================================================================
// HAM TIEN ICH DINH DANG DUNG CHUNG CHO CAC MODULE UI
// =====================================================================

namespace UIHelpers {
    string formatMoney(float amount);
    string formatTime(long long ts);
    float drawPortStatusBadge(float x, float y, PortStatus st);
    Color portStatusColor(PortStatus st);
}

// =====================================================================
// ENUM TRANG THAI MAN HINH GIAO DIEN (APP STATE)
// =====================================================================

enum AppState {
    STATE_LOGIN = 0,            // Man hinh Dang nhap
    STATE_ADMIN_DASHBOARD,      // Man hinh Tong quan (Dashboard) cho Admin
    STATE_ADMIN_STATIONS,       // Man hinh Quan ly tram sac & tu doi pin cho Admin
    STATE_ADMIN_MAP,            // Man hinh Ban do tram sac VinFast & Chi duong cho Admin
    STATE_ADMIN_CUSTOMERS,      // Man hinh Quan ly khach hang & nap tien cho Admin
    STATE_ADMIN_INVOICES,       // Man hinh Quan ly hoa don toan he thong cho Admin
    STATE_CUSTOMER_MENU,        // Man hinh Menu chinh cho Khach hang
    STATE_CUSTOMER_CHARGING,    // Man hinh Dang thuc hien sac xe cho Khach hang
    STATE_CUSTOMER_RECEIPT,     // Man hinh Bien lai hoa don sau khi dung sac / doi pin
    STATE_COUNT                 // Tong so trang thai man hinh
};

// =====================================================================
// OOP5 & OOP6: LOP CO SO TRUU TUONG CHO MOI MAN HINH (STATE / STRATEGY)
// - Loai bo switch(currentState) va chuoi if-else phim tat khong lo
// - Moi man hinh dong goi logic ve, phim tat, va thanh huong dan rieng
// =====================================================================

class IScreen {
public:
    virtual ~IScreen() = default;
    virtual void draw() = 0;
    virtual void handleShortcuts() {}
    virtual string getHelpText() const = 0;
    virtual bool usesMapKeyboard() const { return false; }
};

// =====================================================================
// LOP DIEU PHOI GIAO DIEN NGUOI DUNG (APP UI)
// Tach cai dat thanh 4 module: UI.cpp, UIAdmin.cpp, UICustomer.cpp, UIMap.cpp
// =====================================================================

class AppUI {
private:
    struct Screens; // Cac lop man hinh ke thua IScreen (dinh nghia trong UI.cpp)

    UserManager& um;
    StationManager& sm;
    SessionManager& sem;

    AppState currentState;      // Trang thai man hinh hien tai
    IScreen* screens[STATE_COUNT]; // Bang con tro da hinh toi tung man hinh (OOP6)
    Texture2D loginBgTexture;   // Anh nen toa nha truong Bach Khoa cho man hinh dang nhap
    UI::ToastManager toast;     // Thong bao toast tu bien mat sau vai giay

    void autoSave() {
        DataManager::saveAll(um, sm, sem);
    }

    // --- Trang thai Man hinh Dang nhap ---
    char loginUsername[64];
    char loginPassword[64];
    bool showLoginPassword;     // Bat/tat hien thi mat khau o DrawLogin
    bool loginError;
    string loginErrorMsg;
    string errLoginUser;
    string errLoginPass;

    // --- Trang thai Cuon Danh Sach (Keyboard Scroll Offsets) ---
    float scrollAdminDashboard;
    float scrollAdminStations;
    float scrollAdminCustomers;
    float scrollAdminInvoices;
    float scrollCustomerStations;
    float scrollCustomerInvoices;

    // --- Trang thai Sap xep hien tai ---
    int customerBalanceSortState;   // 0: chua sap xep, 1: tang dan, -1: giam dan

    // --- Trang thai Form Them / Sua Tram sac (Admin) ---
    char newStationName[128];
    char newStationAddress[128];
    string stationStatusMsg;
    bool showAddStationForm;
    string errStationName;
    string errStationAddress;

    bool showEditStationForm;
    string editStationId;
    char editStationName[128];
    char editStationAddress[128];

    // --- Trang thai Form Them / Sua Tu Doi Pin (Admin) ---
    bool showAddSwapForm;
    bool showEditSwapForm;
    string editSwapStationId;
    char swapStationName[128];
    char swapStationAddress[128];
    char swapStationSlots[32];
    char swapStationFee[32];
    string errSwapName;
    string errSwapAddress;
    string errSwapSlots;
    string errSwapFee;

    // --- Trang thai Form Them / Sua Cong sac (Admin) ---
    string targetStationIdForPort;
    int selectedPortType;       // 0: AC Standard, 1: DC Fast, 2: Supercharge
    char newPortPower[32];
    char newPortPrice[32];
    bool showAddPortForm;
    string errPortPower;
    string errPortPrice;

    bool showEditPortPriceForm;
    string editPortStationId;
    string editPortId;
    char editPortPriceBuf[32];

    // --- Trang thai Quan ly & Them/Sua Khach hang (Admin) ---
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
    int newCustVehicleType;     // 0: O to dien, 1: Xe may dien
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
    int editCustVehicleType;    // 0: O to dien, 1: Xe may dien

    // --- Trang thai Tim kiem/Loc Hoa don & Nap tien (Admin) ---
    char invoiceSearch[128];
    bool showTopupModal;
    string topupTargetCustomerId;
    char adminTopupAmount[32];
    string adminTopupMsg;

    // --- Trang thai Giao dien Khach hang ---
    int customerTab;            // 0: Sac/Doi pin, 1: Lich su hoa don, 2: Tai khoan, 3: Ban do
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
    string errProfileName;
    string errProfileBattery;
    string errProfileBatPct;
    string errOldPass;
    string errNewPass;

    // --- Du lieu Bien lai Hoa don (Receipt) ---
    string receiptInvoiceId;
    string receiptStationName;
    string receiptPortId;
    float receiptKWh;
    float receiptCost;
    float receiptRemainingBal;
    float receiptFinalBatPct;
    string receiptStopReason;

    // --- Trang thai Ban do, Chi duong (OSRM) & Bo dem Cache O(1) ---
    struct CachedTile {
        string key;
        Texture2D tex;
        unsigned int lastUsedFrame;
    };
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
        string statusSummary;
        Color pinColor;
    };

    MyVector<CachedTile> tileCache;
    MyHashMap<size_t> tileCacheIndex;
    unsigned int mapFrameCounter;

    // Dirty-Flag Memoization Cache: tranh chay MergeSort O(n log n) 60 lan/giay tren Map
    MyVector<MapStationEntry> cachedMapEntries;
    bool mapEntriesCacheReady;
    unsigned int cachedMapStationVersion;
    double cachedMapUserLat;
    double cachedMapUserLon;
    unsigned int cachedMapEntriesSeq;
    MyVector<int> cachedMapFilteredIdx;
    string cachedMapSearchKey;
    unsigned int cachedMapFilterSeq;

    double mapCenterLat;
    double mapCenterLon;
    int mapZoom;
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
    void ensureMapEntriesCache();
    void ensureMapFilterCache(const string& kw);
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
