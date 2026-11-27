#pragma once
#include "Models.h"
#include <string>

using namespace std;

/**
 * @brief Lop giao tiep SQL Server qua ODBC API (Windows odbc32).
 * Tach biet hoan toan cac header Windows/ODBC khoi giao dien Raylib de tranh xung dot ky hieu.
 */
class Database {
public:
    /**
     * @brief Khoi tao ket noi SQL Server, tu dong tao CSDL va bang neu chua ton tai.
     */
    static bool initialize();

    /**
     * @brief Dong ket noi va giai phong tai nguyen ODBC.
     */
    static void shutdown();

    /**
     * @brief Kiem tra trang thai ket noi hien tai.
     */
    static bool isConnected();

    /**
     * @brief Lay thong bao loi gan nhat (neu co).
     */
    static string getLastError();

    // --- Doc / Ghi du lieu tung nhom nghiep vu ---
    static bool loadUsers(MyVector<Admin>& admins, MyVector<Customer>& customers);
    static bool saveUsers(const MyVector<Admin>& admins, const MyVector<Customer>& customers);

    static bool loadStations(MyVector<ChargingStation>& stations, MyVector<SwapStation>& swapStations);
    static bool saveStations(const MyVector<ChargingStation>& stations, const MyVector<SwapStation>& swapStations);

    static bool loadSessionsAndInvoices(MyVector<ChargingSession>& sessions, MyVector<Invoice>& invoices);
    static bool saveSessionsAndInvoices(const MyVector<ChargingSession>& sessions, const MyVector<Invoice>& invoices);

    /**
     * @brief Luu toan bo 7 bang trong mot giao dich (Transaction) duy nhat theo thu tu toan ven khoa ngoai.
     */
    static bool saveAll(const MyVector<Admin>& admins,
                        const MyVector<Customer>& customers,
                        const MyVector<ChargingStation>& stations,
                        const MyVector<SwapStation>& swapStations,
                        const MyVector<ChargingSession>& sessions,
                        const MyVector<Invoice>& invoices);
};
