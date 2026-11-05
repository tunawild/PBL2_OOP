#pragma once
#include "Managers.h"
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

    // --- Trang thai Cuon Chuot (Mouse Wheel Scroll Offsets) ---
    float scrollAdminDashboard;
    float scrollAdminStations;
    float scrollAdminCustomers;
    float scrollAdminInvoices;
    float scrollCustomerStations;
    float scrollCustomerInvoices;

    // --- Trang thai Sidebar Admin ---
    int adminMenuSelected;

    // --- Trang thai Form Them Tram sac (Admin) ---
    char newStationName[128];
    char newStationAddress[128];
    bool activeStationName;
    bool activeStationAddress;
    string stationStatusMsg;
    bool showAddStationForm;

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

    // --- Trang thai Form Them Cong sac vao Tram (Admin) ---
    string targetStationIdForPort;
    int selectedPortType;       // 0: AC Standard, 1: DC Fast, 2: Supercharge
    char newPortPower[32];
    char newPortPrice[32];
    bool activePortPower;
    bool activePortPrice;
    bool showAddPortForm;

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

    // --- Du lieu Bien lai Hoa don (Receipt) sau khi dung sac / doi pin ---
    string receiptInvoiceId;
    string receiptStationName;
    string receiptPortId;
    float receiptKWh;
    float receiptCost;
    float receiptRemainingBal;
    float receiptFinalBatPct;
    string receiptStopReason;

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
    void DrawAdminCustomers();
    void DrawAdminInvoices();

    void DrawCustomerMenu();
    void DrawCustomerCharging();
    void DrawCustomerReceipt();

    void DrawAdminSidebar();
    void DrawAdminTopupModal();
    void loadCustomerProfileFields(Customer* c);
    void DrawVerticalScrollbar(Rectangle viewArea, float contentHeight, float& scrollOffset);
};
