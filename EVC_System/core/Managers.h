#pragma once
#include "Models.h"
#include "MapService.h"
#include <string>

using namespace std;

// =====================================================================
// CAC FUNCTOR TRICH XUAT KHOA CHINH CHO CLASS TEMPLATE INDEXEDSTORE<T>
// (OOP7 Template: Tai su dung chung MyVector + MyHashMap cho moi Manager)
// =====================================================================

struct UserIdKey {
    string operator()(const User& u) const { return u.getId(); }
};

struct StationIdKey {
    string operator()(const StationBase& s) const { return s.getStationId(); }
};

struct SessionIdKey {
    string operator()(const ChargingSession& s) const { return s.getSessionId(); }
};

// =====================================================================
// LOP QUAN LY NGUOI DUNG (USER MANAGER - SU DUNG INDEXEDSTORE<T>)
// =====================================================================

class UserManager {
private:
    IndexedStore<Admin, UserIdKey> adminStore;       // Mang dong + Bang bam ID O(1)
    IndexedStore<Customer, UserIdKey> customerStore; // Mang dong + Bang bam ID O(1)
    MyHashMap<size_t> customerUserIndex;             // Bang bam username -> chi so Customer O(1)
    MyHashMap<size_t> adminUserIndex;                // Bang bam username -> chi so Admin O(1)
    User* loggedInUser;                              // Con tro da hinh toi nguoi dung dang dang nhap

    void rebuildCustomerUserIndex();
    void rebuildAdminUserIndex();
    void refreshLoggedInPointer(const string& loggedInId, UserRole role);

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
     * @brief Them admin moi (tu choi neu trung ID hoac trung username - O(1))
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
     * @brief Sap xep danh sach khach hang theo so du vi bang MergeSort/InsertionSort O(n log n)
     */
    void sortCustomersByBalance(bool ascending);
};

// =====================================================================
// LOP QUAN LY TRAM SAC, CONG SAC & TU DOI PIN (STATION MANAGER)
// =====================================================================

class StationManager {
private:
    IndexedStore<ChargingStation, StationIdKey> stationStore; // Mang dong + Bang bam stationId O(1)
    IndexedStore<SwapStation, StationIdKey> swapStore;        // Mang dong + Bang bam swapId O(1)
    unsigned int dataVersion;                                 // Bo dem phien ban phuc vu cache Map O(1)

public:
    StationManager();

    void loadData();
    void saveData();

    unsigned int getVersion() const { return dataVersion; }
    void markModified() { ++dataVersion; }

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
     */
    int syncStationsFromApi(const MyVector<ApiStationInfo>& apiList, int& outAdded, int& outUpdated);

    /**
     * @brief Tu dong bo sung / chuan hoa toa do GPS tai Da Nang bang bang tra cuu tinh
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
    IndexedStore<ChargingSession, SessionIdKey> sessionStore; // Mang dong + Bang bam sessionId O(1)
    MyVector<Invoice> invoices;             // Danh sach hoa don (giu thu tu goc theo thoi gian)
    MyHashMap<size_t> activeCustIndex;      // Bang bam customerId -> chi so phien dang sac O(1)
    MyHashMap<bool> customerHistorySet;     // Bang bam kiem tra khach hang da co lich su O(1)
    MyHashMap<float> stationKWhMap;         // Bang bam tong dien nang (kWh) theo stationId O(1)
    float cachedTotalRevenue;               // Bo nho dem tong doanh thu O(1)
    float cachedTotalEnergy;                // Bo nho dem tong dien nang tieu thu O(1)
    int invoiceSortMode;                    // 0 goc, 1/2 tien tang/giam, 3/4 ngay tang/giam

    // --- Memoization / Dirty-Flag Cache cho danh sach hoa don hien thi ---
    mutable MyVector<Invoice> cachedDisplayInvoices;
    mutable int cachedSortMode;
    mutable bool displayCacheDirty;

    void rebuildSessionDerivedIndexes();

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

    void sortInvoicesByAmount(bool ascending);
    void sortInvoicesByDate(bool ascending);
    int getInvoiceSortMode() const;
    void resetInvoiceSort();
    MyVector<Invoice> getInvoicesForDisplay() const;

    // --- Cac ham thong ke O(1) ---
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
