#pragma once
#include <string>
#include <iostream>

using namespace std;

// =====================================================================
// LOP TEMPLATE TU CAI DAT: MYVECTOR<T> (THAY THE STD::VECTOR CHO PBL2)
// =====================================================================

/**
 * @brief Lop Template MyVector<T> tu cai dat mang dong thay the std::vector.
 * Ho tro day du: them (push_back), xoa (erase, removeAt, clear),
 * duyet (begin, end cho range-based for), truy cap chi so (operator[]),
 * va sap xep (sortAscending, sortDescending, sort voi comparator).
 */
template <typename T>
class MyVector {
private:
    T* data;        // Con tro vung nho dong luu tru cac phan tu
    size_t count;   // So luong phan tu hien tai
    size_t cap;     // Dung luong vung nho da cap phat

    /**
     * @brief Mo rong dung luong mang dong khi day
     */
    void reserve(size_t newCap) {
        if (newCap <= cap) return;
        T* newData = new T[newCap];
        for (size_t i = 0; i < count; ++i) {
            newData[i] = data[i];
        }
        if (data) delete[] data;
        data = newData;
        cap = newCap;
    }

public:
    /**
     * @brief Constructor mac dinh
     */
    MyVector() : data(nullptr), count(0), cap(0) {}

    /**
     * @brief Copy Constructor (Sao chep sau - Deep Copy)
     */
    MyVector(const MyVector<T>& other) : data(nullptr), count(0), cap(0) {
        if (other.count > 0) {
            reserve(other.count);
            for (size_t i = 0; i < other.count; ++i) {
                data[i] = other.data[i];
            }
            count = other.count;
        }
    }

    /**
     * @brief Toan tu gan sao chep (Copy Assignment Operator)
     */
    MyVector<T>& operator=(const MyVector<T>& other) {
        if (this != &other) {
            clear();
            if (other.count > 0) {
                reserve(other.count);
                for (size_t i = 0; i < other.count; ++i) {
                    data[i] = other.data[i];
                }
                count = other.count;
            }
        }
        return *this;
    }

    /**
     * @brief Destructor giai phong vung nho dong
     */
    ~MyVector() {
        if (data) {
            delete[] data;
            data = nullptr;
        }
        count = 0;
        cap = 0;
    }

    /**
     * @brief Them mot phan tu vao cuoi danh sach
     */
    void push_back(const T& item) {
        if (count >= cap) {
            size_t nextCap = (cap == 0) ? 8 : (cap * 2);
            reserve(nextCap);
        }
        data[count++] = item;
    }

    /**
     * @brief Xoa phan tu tai vi tri con tro iterator (tuong thich cu phap erase)
     */
    T* erase(T* pos) {
        if (!data || pos < data || pos >= data + count) return end();
        size_t idx = (size_t)(pos - data);
        for (size_t i = idx; i + 1 < count; ++i) {
            data[i] = data[i + 1];
        }
        count--;
        return data + idx;
    }

    /**
     * @brief Xoa phan tu theo chi so index
     */
    void removeAt(size_t index) {
        if (index >= count) return;
        for (size_t i = index; i + 1 < count; ++i) {
            data[i] = data[i + 1];
        }
        count--;
    }

    /**
     * @brief Xoa toan bo phan tu trong danh sach
     */
    void clear() {
        if (data) {
            delete[] data;
            data = nullptr;
        }
        count = 0;
        cap = 0;
    }

    /**
     * @brief Lay so luong phan tu hien co
     */
    size_t size() const { return count; }

    /**
     * @brief Kiem tra danh sach rong
     */
    bool empty() const { return count == 0; }

    /**
     * @brief Nap chong toan tu truy cap theo chi so []
     */
    T& operator[](size_t index) { return data[index]; }
    const T& operator[](size_t index) const { return data[index]; }

    /**
     * @brief Cac phuong thuc Iterator ho tro duyet range-based for
     */
    T* begin() { return data; }
    T* end() { return data + count; }
    const T* begin() const { return data; }
    const T* end() const { return data + count; }

    /**
     * @brief Sap xep tang dan su dung toan tu > da nap chong tren T
     */
    void sortAscending() {
        if (count < 2) return;
        for (size_t i = 0; i + 1 < count; ++i) {
            for (size_t j = i + 1; j < count; ++j) {
                if (data[i] > data[j]) {
                    T tmp = data[i];
                    data[i] = data[j];
                    data[j] = tmp;
                }
            }
        }
    }

    /**
     * @brief Sap xep giam dan su dung toan tu < da nap chong tren T
     */
    void sortDescending() {
        if (count < 2) return;
        for (size_t i = 0; i + 1 < count; ++i) {
            for (size_t j = i + 1; j < count; ++j) {
                if (data[i] < data[j]) {
                    T tmp = data[i];
                    data[i] = data[j];
                    data[j] = tmp;
                }
            }
        }
    }

    /**
     * @brief Sap xep tuy chinh voi ham/functor so sanh Compare
     */
    template <typename Compare>
    void sort(Compare comp) {
        if (count < 2) return;
        for (size_t i = 0; i + 1 < count; ++i) {
            for (size_t j = i + 1; j < count; ++j) {
                if (comp(data[j], data[i])) {
                    T tmp = data[i];
                    data[i] = data[j];
                    data[j] = tmp;
                }
            }
        }
    }
};

// =====================================================================
// ENUM DINH NGHIA CAC KIEU DU LIEU CO SO
// =====================================================================

enum UserRole {
    ROLE_ADMIN,     // Quan tri vien he thong
    ROLE_CUSTOMER   // Khach hang su dung tram sac
};

enum PortType {
    AC_STANDARD = 0,    // Sac tieu chuan AC (Cham/Trung binh, ~11-22kW)
    DC_FAST = 1,        // Sac nhanh DC (~50-60kW)
    DC_SUPERCHARGE = 2  // Sac sieu nhanh DC Supercharge (~150-250kW)
};

enum PortStatus {
    AVAILABLE = 0,      // Cong trong, san sang phuc vu
    OCCUPIED = 1,       // Cong dang duoc xe ket noi va sac
    MAINTENANCE = 2     // Cong dang bao tri hoac gap su co ky thuat
};

enum VehicleType {
    VEHICLE_CAR = 0,        // O to dien: chi sac dien bang cong sac o tram sac
    VEHICLE_MOTORBIKE = 1   // Xe may dien: sac dien o tram sac HOAC thay pin o tu doi pin
};

// =====================================================================
// LOP DONG HO DIEN (ELECTRIC METER - THEO GHICHEP_YTUONG.TXT)
// =====================================================================

class ElectricMeter {
private:
    float totalKWh;     // Tong luong dien tieu thu (kWh)

public:
    ElectricMeter(float initialKWh = 0.0f);

    float getTotalKWh() const;
    void setTotalKWh(float kwh);
    void addKWh(float kwh);
};

// =====================================================================
// LOP CO SO PHUONG TIEN & DA HINH (VEHICLE HIERARCHY)
// =====================================================================

class Vehicle {
protected:
    string licensePlate;    // Bien so xe
    string model;           // Ten dong xe (VF8, Feliz S, Evo200...)
    float batteryCapacity;  // Dung luong pin toi da (kWh)
    float batteryPercent;   // Phan tram pin hien tai (0% - 100%)
    VehicleType type;       // Loai phuong tien (VEHICLE_CAR / VEHICLE_MOTORBIKE)

public:
    Vehicle(const string& plate, const string& mdl, float cap, float pct, VehicleType t);
    virtual ~Vehicle() = default;

    string getLicensePlate() const;
    string getModel() const;
    float getBatteryCapacity() const;
    float getBatteryPercent() const;
    VehicleType getType() const;

    void setLicensePlate(const string& plate);
    void setModel(const string& mdl);
    void setBatteryCapacity(float cap);
    void setBatteryPercent(float pct);

    virtual string getVehicleTypeName() const = 0;
    virtual bool canSwapBattery() const = 0;
    virtual bool canChargeAtStation() const = 0;
    virtual Vehicle* clone() const = 0;
};

class ElectricCar : public Vehicle {
public:
    ElectricCar(const string& plate = "", const string& mdl = "", float cap = 75.0f, float pct = 30.0f);

    virtual string getVehicleTypeName() const override;
    virtual bool canSwapBattery() const override;
    virtual bool canChargeAtStation() const override;
    virtual Vehicle* clone() const override;
};

class ElectricMotorbike : public Vehicle {
public:
    ElectricMotorbike(const string& plate = "", const string& mdl = "", float cap = 3.5f, float pct = 30.0f);

    virtual string getVehicleTypeName() const override;
    virtual bool canSwapBattery() const override;
    virtual bool canChargeAtStation() const override;
    virtual Vehicle* clone() const override;
};

// =====================================================================
// LOP CO SO NGUOI DUNG (OOP: BASE CLASS & ABSTRACTION)
// =====================================================================

class User {
protected:
    string id;          // Ma dinh danh nguoi dung (PK)
    string username;    // Ten dang nhap duy nhat
    string password;    // Mat khau tai khoan
    UserRole role;      // Vai tro trong he thong

public:
    User();
    User(const string& id, const string& user, const string& pass, UserRole r);
    virtual ~User() = default;

    string getId() const;
    string getUsername() const;
    string getPassword() const;
    UserRole getRole() const;

    bool checkPassword(const string& pass) const;
    void setPassword(const string& newPass);

    // Nap chong toan tu == so sanh theo ID nguoi dung
    bool operator==(const User& other) const;

    virtual string getRoleName() const = 0;
};

// =====================================================================
// LOP ADMIN (OOP: INHERITANCE)
// =====================================================================

class Admin : public User {
public:
    Admin();
    Admin(const string& id, const string& user, const string& pass);
    virtual string getRoleName() const override;
};

// =====================================================================
// LOP CUSTOMER (OOP: INHERITANCE, ENCAPSULATION & OPERATOR OVERLOADING)
// =====================================================================

class Customer : public User {
private:
    string name;            // Ho va ten khach hang
    string phone;           // So dien thoai lien he
    float balance;          // So du tai khoan vi dien tu (VND)
    Vehicle* vehicle;       // Con tro da hinh toi phuong tien (ElectricCar / ElectricMotorbike)

    void createVehicle(const string& license, const string& model, float cap, float pct, VehicleType vType);

public:
    Customer();
    Customer(const string& id, const string& user, const string& pass,
             const string& name, const string& phone, const string& license,
             const string& carModel, float capacity, float bal,
             float batPct = 30.0f, VehicleType vType = VEHICLE_CAR);

    Customer(const Customer& other);
    Customer& operator=(const Customer& other);
    virtual ~Customer() override;

    // --- Cac ham Getter ---
    string getName() const;
    string getPhone() const;
    string getLicensePlate() const;
    string getCarModel() const;
    float getBatteryCapacity() const;
    float getBalance() const;
    float getBatteryPercent() const;
    VehicleType getVehicleType() const;
    string getVehicleTypeName() const;
    const Vehicle* getVehicle() const;

    // --- Cac ham Setter / Mutator nghiep vu ---
    void setName(const string& n);
    void setPhone(const string& p);
    void setLicensePlate(const string& lp);
    void setCarModel(const string& cm);
    void setBatteryCapacity(float cap);
    void setBalance(float bal);
    void setBatteryPercent(float pct);
    void setVehicleType(VehicleType vType);

    void deductBalance(float amount);
    void addBalance(float amount);

    virtual string getRoleName() const override;

    // --- Nap chong toan tu (Operator Overloading cho PBL2) ---
    /**
     * @brief So sanh 2 khach hang theo ID hoac Bien so xe
     */
    bool operator==(const Customer& other) const;
    bool operator==(const string& idOrPlate) const;

    /**
     * @brief So sanh khach hang theo so du vi (phuc vu sap xep danh sach khach hang)
     */
    bool operator<(const Customer& other) const;
    bool operator>(const Customer& other) const;

    /**
     * @brief Nap chong toan tu xuat luong << de in thong tin khach hang
     */
    friend ostream& operator<<(ostream& os, const Customer& c);
};

// =====================================================================
// LOP CHARGING PORT (CONG SAC)
// =====================================================================

class ChargingPort {
private:
    string portId;              // Ma cong sac trong tram (vi du: P01, P02)
    PortType type;              // Loai cong sac (AC, DC Fast, DC Supercharge)
    float powerKW;              // Cong suat toi da cua cong (kW)
    PortStatus status;          // Trang thai hien tai (Available, Occupied, Maintenance)
    float pricePerKWh;          // Don gia dien tai cong (VND/kWh)
    string currentSessionId;    // Ma phien sac dang thuc hien (neu dang sac)

public:
    ChargingPort();
    ChargingPort(const string& id, PortType type, float pwr, float price,
                 PortStatus st = AVAILABLE, const string& sessId = "");

    string getPortId() const;
    PortType getType() const;
    float getPowerKW() const;
    PortStatus getStatus() const;
    float getPricePerKWh() const;
    string getCurrentSessionId() const;

    void setStatus(PortStatus newStatus);
    void setPricePerKWh(float newPrice);
    void setCurrentSessionId(const string& sessId);

    bool operator==(const ChargingPort& other) const;
    bool operator==(const string& pId) const;
};

// =====================================================================
// LOP CO SO TRAM DICH VU & DA HINH (STATION BASE HIERARCHY)
// =====================================================================

class StationBase {
protected:
    string stationId;       // Ma tram (ST01, SW01...)
    string name;            // Ten tram
    string address;         // Dia chi tram
    ElectricMeter meter;    // Dong ho dien do tong kWh cua tram

public:
    StationBase();
    StationBase(const string& id, const string& n, const string& addr, float totalKWh = 0.0f);
    virtual ~StationBase() = default;

    string getStationId() const;
    string getName() const;
    string getAddress() const;
    float getTotalKWh() const;

    void setName(const string& n);
    void setAddress(const string& addr);
    void setTotalKWh(float kwh);
    void addMeterKWh(float kwh);

    bool operator==(const StationBase& other) const;
    bool operator==(const string& stId) const;

    virtual string getStationCategory() const = 0;
    virtual bool isVehicleSupported(const Vehicle& v) const = 0;
    virtual float calculateServiceCost(float energyKWh, float unitPrice) const = 0;
};

// =====================================================================
// LOP CHARGING STATION (TRAM SAC DIEN - KE THUA STATION BASE)
// =====================================================================

class ChargingStation : public StationBase {
private:
    MyVector<ChargingPort> ports;   // Su dung Template MyVector<ChargingPort>

public:
    ChargingStation();
    ChargingStation(const string& id, const string& n, const string& addr, float totalKWh = 0.0f);

    const MyVector<ChargingPort>& getPorts() const;
    MyVector<ChargingPort>& getPorts();

    void addPort(const ChargingPort& port);
    bool removePort(const string& portId);
    ChargingPort* getPortById(const string& portId);

    virtual string getStationCategory() const override;
    virtual bool isVehicleSupported(const Vehicle& v) const override;
    virtual float calculateServiceCost(float energyKWh, float unitPrice) const override;

    friend ostream& operator<<(ostream& os, const ChargingStation& st);
};

// =====================================================================
// LOP SWAP STATION (TRAM / TU DOI PIN XE MAY - KE THUA STATION BASE)
// =====================================================================

class SwapStation : public StationBase {
private:
    int totalSlots;             // Tong so ngan chua pin cua tu
    int availableBatteries;     // So luong pin day san sang de doi
    float swapFee;              // Phi doi pin cho 1 lan doi (VND)

public:
    SwapStation();
    SwapStation(const string& id, const string& n, const string& addr,
                int slots = 10, int avail = 8, float fee = 25000.0f, float totalKWh = 0.0f);

    int getTotalSlots() const;
    int getAvailableBatteries() const;
    float getSwapFee() const;

    void setTotalSlots(int slots);
    void setAvailableBatteries(int avail);
    void setSwapFee(float fee);

    bool consumeOneBattery();
    void restockAllBatteries();

    virtual string getStationCategory() const override;
    virtual bool isVehicleSupported(const Vehicle& v) const override;
    virtual float calculateServiceCost(float energyKWh, float unitPrice) const override;

    friend ostream& operator<<(ostream& os, const SwapStation& sw);
};

// =====================================================================
// LOP CHARGING SESSION (PHIEN SAC / DOI PIN)
// =====================================================================

class ChargingSession {
private:
    string sessionId;       // Ma phien sac duy nhat (PK)
    string customerId;      // Ma khach hang thuc hien sac (FK)
    string stationId;       // Ma tram sac hoac tu doi pin (FK)
    string portId;          // Ma cong sac hoac "SWAP" neu doi pin
    long long startTime;    // Thoi gian bat dau sac (timestamp)
    long long endTime;      // Thoi gian ket thuc sac (timestamp)
    float energyKWh;        // Tong dien nang tieu thu trong phien (kWh)
    float cost;             // Tong chi phi phien sac/doi pin (VND)
    bool isActive;          // Trang thai phien sac (true: dang dien ra, false: da ket thuc)

public:
    ChargingSession();
    ChargingSession(const string& sId, const string& cId, const string& stId,
                    const string& pId, long long start);

    string getSessionId() const;
    string getCustomerId() const;
    string getStationId() const;
    string getPortId() const;
    long long getStartTime() const;
    long long getEndTime() const;
    float getEnergyKWh() const;
    float getCost() const;
    bool getIsActive() const;

    void setEndTime(long long endT);
    void setEnergyKWh(float energy);
    void setCost(float c);
    void setIsActive(bool active);

    void endSession(long long endT, float energy, float totalCost);

    bool operator==(const ChargingSession& other) const;
};

// =====================================================================
// LOP INVOICE (HOA DON THANH TOAN - OPERATOR OVERLOADING)
// =====================================================================

class Invoice {
private:
    string invoiceId;   // Ma hoa don duy nhat (PK)
    string sessionId;   // Ma phien sac tuong ung (FK)
    string customerId;  // Ma khach hang thanh toan (FK)
    float totalAmount;  // Tong so tien thanh toan (VND)
    long long date;     // Ngay gio lap hoa don (timestamp)

public:
    Invoice();
    Invoice(const string& id, const string& sId, const string& cId, float amount, long long d);

    string getInvoiceId() const;
    string getSessionId() const;
    string getCustomerId() const;
    float getTotalAmount() const;
    long long getDate() const;

    // --- Nap chong toan tu (Operator Overloading cho PBL2) ---
    bool operator==(const Invoice& other) const;
    bool operator==(const string& invId) const;

    /**
     * @brief So sanh hoa don theo tong tien (neu bang nhau thi so sanh theo thoi gian)
     */
    bool operator<(const Invoice& other) const;
    bool operator>(const Invoice& other) const;

    /**
     * @brief Nap chong toan tu xuat luong << de in thong tin hoa don
     */
    friend ostream& operator<<(ostream& os, const Invoice& inv);
};
