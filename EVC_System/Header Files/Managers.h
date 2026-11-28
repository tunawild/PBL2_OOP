#pragma once
#include "Models.h"
#include "MapService.h"
#include <string>

using namespace std;

// =====================================================================
// LOP QUAN LY NGUOI DUNG (USER MANAGER - SU DUNG TEMPLATE MYVECTOR<T>)
// =====================================================================

class UserManager {
private:
    MyVector<Admin> admins;             // Danh sach quan tri vien (CTDL Mang dong MyVector)
    MyVector<Customer> customers;       // Danh sach khach hang (CTDL Mang dong MyVector)
    MyHashMap<size_t> customerIdIndex;  // CTDL Bang bam anh xa customerId -> chi so trong customers O(1)
    MyHashMap<size_t> customerUserIndex;// CTDL Bang bam anh xa username -> chi so trong customers O(1)
    MyHashMap<size_t> adminUserIndex;   // CTDL Bang bam anh xa username -> chi so trong admins O(1)
    User* loggedInUser;                 // Con tro toi nguoi dung hien dang dang nhap

    void rebuildCustomerIndex();
    void rebuildAdminIndex();

public:
    UserManager();

    void loadData();
    void saveData();

    bool login(const string& username, const string& password);
    void logout();
    User* getLoggedInUser();

    MyVector<Customer>& getCustomers();
    const MyVector<Admin>& getAdmins() const;
    Customer* getCustomerById(const string& id);

    /**
     * @brief Them admin moi (tu choi neu trung ID hoac trung username)
     */
    bool addAdmin(const Admin& a);
    bool adminIdExists(const string& id) const;

    void addCustomer(const Customer& c);

    bool updateCustomer(const string& id, const string& name, const string& phone,
                        const string& licensePlate, const string& carModel,
                        float capacity, float batPct, const string& newPass = "",
                        int vehicleTypeInt = -1);

    bool deleteCustomer(const string& id);
    bool usernameExists(const string& username);
    string generateNextCustomerId();
    bool topupCustomerBalance(const string& customerId, float amount);

    /**
     * @brief Sap xep danh sach khach hang theo so du vi su dung MyVector::sort va operator<, operator>
     */
    void sortCustomersByBalance(bool ascending);
};

// =====================================================================
// LOP QUAN LY TRAM SAC, CONG SAC & TU DOI PIN (STATION MANAGER)
// =====================================================================

class StationManager {
private:
    MyVector<ChargingStation> stations; // Danh sach cac tram sac dien (CTDL Mang dong MyVector)
    MyVector<SwapStation> swapStations; // Danh sach cac tram/tu doi pin xe may (CTDL Mang dong MyVector)
    MyHashMap<size_t> stationIdIndex;   // CTDL Bang bam anh xa stationId -> chi so trong stations O(1)
    MyHashMap<size_t> swapIdIndex;      // CTDL Bang bam anh xa swapStationId -> chi so trong swapStations O(1)

    void rebuildStationIndex();
    void rebuildSwapIndex();

public:
    StationManager();

    void loadData();
    void saveData();

    // --- Quan ly Tram sac dien ---
    MyVector<ChargingStation>& getStations();
    ChargingStation* getStationById(const string& id);
    void addStation(const ChargingStation& st);
    bool deleteStation(const string& id);
    void updateStation(const string& id, const string& name, const string& address);

    void addPortToStation(const string& stationId, const ChargingPort& port);
    bool deletePort(const string& stationId, const string& portId);
    void updatePortStatus(const string& stationId, const string& portId, PortStatus newStatus);
    void updatePortPrice(const string& stationId, const string& portId, float newPrice);

    string generateNextStationId();
    string generateNextPortId(const string& stationId);

    /**
     * @brief Dong bo danh sach tram sac VinFast / V-Green tu API vao he thong
     * (cap nhat toa do cho tram cu, them tram moi kem cong sac tieu chuan)
     */
    int syncStationsFromApi(const MyVector<ApiStationInfo>& apiList, int& outAdded, int& outUpdated);

    /**
     * @brief Tu dong bo sung toa do GPS cho cac tram cu trong SQL Server chua co lat/lon
     */
    void ensureDefaultCoordinates();

    // --- Quan ly Tram/Tu doi pin (SwapStation) ---
    MyVector<SwapStation>& getSwapStations();
    SwapStation* getSwapStationById(const string& id);
    void addSwapStation(const SwapStation& sw);
    bool deleteSwapStation(const string& id);
    void updateSwapStation(const string& id, const string& name, const string& address, int totalSlots, float swapFee);
    void restockSwapStation(const string& id);
    string generateNextSwapStationId();

    // --- Cac ham thong ke cho Admin Dashboard ---
    int getTotalStations() const;
    int getTotalSwapStations() const;
    int getTotalPorts() const;
    int getPortsByStatus(PortStatus status) const;
};

// =====================================================================
// LOP QUAN LY PHIEN SAC, DOI PIN VA HOA DON (SESSION MANAGER)
// =====================================================================

class SessionManager {
private:
    MyVector<ChargingSession> sessions; // Danh sach toan bo phien sac / doi pin (CTDL Mang dong MyVector)
    MyVector<Invoice> invoices;         // Danh sach toan bo hoa don (CTDL Mang dong MyVector) - luon giu thu tu goc
    MyHashMap<size_t> sessionIdIndex;   // CTDL Bang bam anh xa sessionId -> chi so trong sessions O(1)
    MyHashMap<size_t> activeCustIndex;  // CTDL Bang bam anh xa customerId -> phien dang sac (isActive) O(1)
    MyHashMap<float> stationKWhMap;     // CTDL Bang bam luu tong dien nang (kWh) theo stationId O(1)
    float cachedTotalRevenue;           // Bo nho dem tong doanh thu O(1)
    float cachedTotalEnergy;            // Bo nho dem tong dien nang tieu thu O(1)
    int invoiceSortMode;                // Che do sap xep hien thi: 0 goc, 1/2 tien tang/giam, 3/4 ngay tang/giam

    // --- Memoization / Dirty-Flag Cache cho danh sach hoa don hien thi ---
    mutable MyVector<Invoice> cachedDisplayInvoices;
    mutable int cachedSortMode;
    mutable bool displayCacheDirty;

    void rebuildSessionIndex();

public:
    SessionManager();

    void loadData();
    void saveData();

    MyVector<ChargingSession>& getSessions();
    MyVector<Invoice>& getInvoices();
    ChargingSession* getSessionById(const string& sessionId);

    bool startSession(const string& customerId, const string& stationId,
                      const string& portId, StationManager& sm, UserManager& um);

    bool endSession(const string& customerId, StationManager& sm, UserManager& um);

    bool swapBattery(const string& customerId, const string& swapStationId,
                     StationManager& sm, UserManager& um,
                     string& outMsg, float& outKWh, float& outCost);

    ChargingSession* getActiveSession(const string& customerId);
    bool hasCustomerHistory(const string& customerId) const;
    Invoice* getLastInvoice(const string& customerId);
    MyVector<Invoice> getInvoicesByCustomer(const string& customerId);

    /**
     * @brief Chon che do sap xep hoa don theo tong tien (su dung operator< va operator> cua Invoice).
     * Chi anh huong ban sao hien thi (getInvoicesForDisplay), KHONG sap xep mang goc.
     */
    void sortInvoicesByAmount(bool ascending);

    /**
     * @brief Chon che do sap xep hoa don theo thoi gian lap (chi anh huong ban sao hien thi)
     */
    void sortInvoicesByDate(bool ascending);

    int getInvoiceSortMode() const;
    void resetInvoiceSort();

    /**
     * @brief Tra ve BAN SAO danh sach hoa don da sap xep theo che do hien tai
     */
    MyVector<Invoice> getInvoicesForDisplay() const;

    // --- Cac ham thong ke cho Admin Dashboard & Dong ho dien tram ---
    float getTotalRevenue() const;
    float getTotalEnergyConsumed() const;
    float getStationTotalKWh(const string& stationId) const;
};

// =====================================================================
// LOP DIEU PHOI DU LIEU TONG THE (DATA MANAGER)
// =====================================================================

class DataManager {
public:
    static void loadAll(UserManager& um, StationManager& sm, SessionManager& sem);
    static void saveAll(UserManager& um, StationManager& sm, SessionManager& sem);
    static void shutdown();
};
