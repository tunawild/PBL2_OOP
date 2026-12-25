#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <sql.h>
#include <sqlext.h>

#include "Database.h"

#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace std;

namespace {

    // =====================================================================
    // OOP8 EXCEPTION: LOP NGOAI LE CHUYEN BIET CHO LOI ODBC / SQL SERVER
    // =====================================================================
    class DbException : public runtime_error {
    public:
        explicit DbException(const string& msg) : runtime_error(msg) {}
    };

    struct DbConfig {
        string server = ".\\SQLEXPRESS";
        string database = "EVC_System";
        bool trustedConnection = true;
        string uid = "";
        string pwd = "";
        string driver = "";
    };

    SQLHENV g_hEnv = SQL_NULL_HENV;
    SQLHDBC g_hDbc = SQL_NULL_HDBC;
    bool g_connected = false;
    bool g_schemaReady = false;
    string g_activeDriver = "";
    string g_lastError = "";

    string trimStr(const string& s) {
        size_t start = s.find_first_not_of(" \t\r\n");
        if (start == string::npos) return "";
        size_t end = s.find_last_not_of(" \t\r\n");
        return s.substr(start, end - start + 1);
    }

    wstring utf8ToWide(const string& str) {
        if (str.empty()) return L"";
        UINT cp = CP_UTF8;
        int needed = MultiByteToWideChar(cp, 0, str.c_str(), (int)str.size(), nullptr, 0);
        if (needed <= 0) {
            cp = CP_ACP;
            needed = MultiByteToWideChar(cp, 0, str.c_str(), (int)str.size(), nullptr, 0);
            if (needed <= 0) return L"";
        }
        wstring res(needed, L'\0');
        MultiByteToWideChar(cp, 0, str.c_str(), (int)str.size(), &res[0], needed);
        return res;
    }

    string wideToUtf8(const wchar_t* wstr, int wcharLen = -1) {
        if (!wstr || wcharLen == 0) return "";
        int needed = WideCharToMultiByte(CP_UTF8, 0, wstr, wcharLen, nullptr, 0, nullptr, nullptr);
        if (needed <= 0) return "";
        string res(needed, '\0');
        WideCharToMultiByte(CP_UTF8, 0, wstr, wcharLen, &res[0], needed, nullptr, nullptr);
        if (wcharLen == -1 && !res.empty() && res.back() == '\0') res.pop_back();
        return res;
    }

    string extractOdbcError(SQLSMALLINT handleType, SQLHANDLE handle) {
        if (handle == SQL_NULL_HANDLE) return "";
        SQLWCHAR sqlState[6] = {0};
        SQLINTEGER nativeError = 0;
        SQLWCHAR msg[1024] = {0};
        SQLSMALLINT msgLen = 0;
        string full;
        for (SQLSMALLINT idx = 1;
             SQLGetDiagRecW(handleType, handle, idx, sqlState, &nativeError, msg, 1024, &msgLen) == SQL_SUCCESS;
             ++idx) {
            if (!full.empty()) full += " | ";
            full += "[" + wideToUtf8(sqlState) + "] " + wideToUtf8(msg);
        }
        return full;
    }

    struct WParamSlot {
        wstring text;
        SQLLEN ind = SQL_NTS;
    };

    // =====================================================================
    // OOP3 RAII + DESTRUCTOR: QUAN LY TU DONG SQLHSTMT (KHONG RO RI HANDLE)
    // =====================================================================
    class OdbcStmt {
    private:
        SQLHSTMT hStmt;

        OdbcStmt(const OdbcStmt&) = delete;
        OdbcStmt& operator=(const OdbcStmt&) = delete;

    public:
        OdbcStmt() : hStmt(SQL_NULL_HSTMT) {
            if (!g_connected || g_hDbc == SQL_NULL_HDBC) {
                throw DbException("Chua ket noi toi SQL Server.");
            }
            if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT, g_hDbc, &hStmt))) {
                throw DbException(extractOdbcError(SQL_HANDLE_DBC, g_hDbc));
            }
        }

        ~OdbcStmt() {
            if (hStmt != SQL_NULL_HSTMT) {
                SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
                hStmt = SQL_NULL_HSTMT;
            }
        }

        void prepare(const wchar_t* sql) {
            if (!SQL_SUCCEEDED(SQLPrepareW(hStmt, (SQLWCHAR*)sql, SQL_NTS))) {
                throw DbException(extractOdbcError(SQL_HANDLE_STMT, hStmt));
            }
        }

        void execDirect(const wchar_t* sql) {
            SQLRETURN rc = SQLExecDirectW(hStmt, (SQLWCHAR*)sql, SQL_NTS);
            if (!SQL_SUCCEEDED(rc) && rc != SQL_NO_DATA) {
                throw DbException(extractOdbcError(SQL_HANDLE_STMT, hStmt));
            }
        }

        void execute() {
            SQLRETURN rc = SQLExecute(hStmt);
            if (!SQL_SUCCEEDED(rc) && rc != SQL_NO_DATA) {
                throw DbException(extractOdbcError(SQL_HANDLE_STMT, hStmt));
            }
        }

        void resetParams() {
            SQLFreeStmt(hStmt, SQL_RESET_PARAMS);
        }

        bool fetch() {
            return SQLFetch(hStmt) == SQL_SUCCESS;
        }

        // --- Doc cot du lieu ---
        string getStr(SQLUSMALLINT col) const {
            wchar_t buf[512] = {0};
            SQLLEN ind = 0;
            SQLRETURN rc = SQLGetData(hStmt, col, SQL_C_WCHAR, buf, sizeof(buf), &ind);
            return (!SQL_SUCCEEDED(rc) || ind == SQL_NULL_DATA) ? "" : wideToUtf8(buf);
        }

        int getInt(SQLUSMALLINT col) const {
            SQLINTEGER val = 0;
            SQLLEN ind = 0;
            SQLRETURN rc = SQLGetData(hStmt, col, SQL_C_SLONG, &val, 0, &ind);
            return (!SQL_SUCCEEDED(rc) || ind == SQL_NULL_DATA) ? 0 : (int)val;
        }

        long long getBigInt(SQLUSMALLINT col) const {
            SQLBIGINT val = 0;
            SQLLEN ind = 0;
            SQLRETURN rc = SQLGetData(hStmt, col, SQL_C_SBIGINT, &val, 0, &ind);
            return (!SQL_SUCCEEDED(rc) || ind == SQL_NULL_DATA) ? 0 : (long long)val;
        }

        double getDouble(SQLUSMALLINT col) const {
            SQLDOUBLE val = 0.0;
            SQLLEN ind = 0;
            SQLRETURN rc = SQLGetData(hStmt, col, SQL_C_DOUBLE, &val, 0, &ind);
            return (!SQL_SUCCEEDED(rc) || ind == SQL_NULL_DATA) ? 0.0 : (double)val;
        }

        float getFloat(SQLUSMALLINT col) const {
            return (float)getDouble(col);
        }

        // --- Bind tham so Prepared Statement ---
        void bindStr(SQLUSMALLINT idx, WParamSlot& slot, const string& utf8, SQLULEN maxCols) {
            slot.text = utf8ToWide(utf8);
            slot.ind = SQL_NTS;
            SQLULEN colSize = slot.text.empty() ? 1 : (SQLULEN)slot.text.size();
            if (colSize < maxCols) colSize = maxCols;
            SQLLEN bufBytes = (SQLLEN)((slot.text.size() + 1) * sizeof(wchar_t));
            SQLBindParameter(hStmt, idx, SQL_PARAM_INPUT, SQL_C_WCHAR, SQL_WVARCHAR,
                             colSize, 0, (SQLPOINTER)slot.text.c_str(), bufBytes, &slot.ind);
        }

        void bindInt(SQLUSMALLINT idx, SQLINTEGER& val) {
            SQLBindParameter(hStmt, idx, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &val, 0, nullptr);
        }

        void bindBit(SQLUSMALLINT idx, SQLINTEGER& val) {
            SQLBindParameter(hStmt, idx, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_BIT, 0, 0, &val, 0, nullptr);
        }

        void bindBigInt(SQLUSMALLINT idx, SQLBIGINT& val) {
            SQLBindParameter(hStmt, idx, SQL_PARAM_INPUT, SQL_C_SBIGINT, SQL_BIGINT, 0, 0, &val, 0, nullptr);
        }

        void bindDouble(SQLUSMALLINT idx, SQLDOUBLE& val) {
            SQLBindParameter(hStmt, idx, SQL_PARAM_INPUT, SQL_C_DOUBLE, SQL_DOUBLE, 0, 0, &val, 0, nullptr);
        }
    };

    // =====================================================================
    // OOP3 RAII GUARD: TU DONG ROLLBACK GIAO DICH NEU PHAT SINH NGOAI LE
    // =====================================================================
    class OdbcTransaction {
    private:
        bool committed;

        OdbcTransaction(const OdbcTransaction&) = delete;
        OdbcTransaction& operator=(const OdbcTransaction&) = delete;

    public:
        OdbcTransaction() : committed(false) {
            SQLRETURN rc = SQLSetConnectAttr(g_hDbc, SQL_ATTR_AUTOCOMMIT, (SQLPOINTER)SQL_AUTOCOMMIT_OFF, 0);
            if (!SQL_SUCCEEDED(rc)) {
                throw DbException(extractOdbcError(SQL_HANDLE_DBC, g_hDbc));
            }
        }

        void commit() {
            SQLRETURN rc = SQLEndTran(SQL_HANDLE_DBC, g_hDbc, SQL_COMMIT);
            SQLSetConnectAttr(g_hDbc, SQL_ATTR_AUTOCOMMIT, (SQLPOINTER)SQL_AUTOCOMMIT_ON, 0);
            committed = true;
            if (!SQL_SUCCEEDED(rc)) {
                throw DbException(extractOdbcError(SQL_HANDLE_DBC, g_hDbc));
            }
        }

        ~OdbcTransaction() {
            if (!committed && g_hDbc != SQL_NULL_HDBC) {
                SQLEndTran(SQL_HANDLE_DBC, g_hDbc, SQL_ROLLBACK);
                SQLSetConnectAttr(g_hDbc, SQL_ATTR_AUTOCOMMIT, (SQLPOINTER)SQL_AUTOCOMMIT_ON, 0);
            }
        }
    };

    // =====================================================================
    // OOP7 FUNCTION TEMPLATES: DUNG CHUNG CHO MOI TRUY VAN SELECT / INSERT
    // =====================================================================
    void execImmediate(const wchar_t* sql) {
        OdbcStmt stmt;
        stmt.execDirect(sql);
    }

    template <typename RowHandler>
    void queryRows(const wchar_t* sql, RowHandler onRow) {
        OdbcStmt stmt;
        stmt.execDirect(sql);
        while (stmt.fetch()) {
            onRow(stmt);
        }
    }

    template <typename T, typename RowExec>
    void execBatch(const wchar_t* sql, const MyVector<T>& items, RowExec execRow) {
        OdbcStmt stmt;
        stmt.prepare(sql);
        for (size_t i = 0; i < items.size(); ++i) {
            execRow(stmt, items[i]);
            stmt.resetParams();
        }
    }

    // --- Cau hinh & Ket noi ODBC ---
    DbConfig loadDbConfig() {
        DbConfig cfg;
        ifstream f("Data/db_config.txt");
        if (!f.is_open()) return cfg;
        string line;
        while (getline(f, line)) {
            line = trimStr(line);
            if (line.empty() || line[0] == '#' || line[0] == ';') continue;
            size_t eq = line.find('=');
            if (eq == string::npos) continue;
            string k = trimStr(line.substr(0, eq));
            string v = trimStr(line.substr(eq + 1));
            if (k == "Server") cfg.server = v;
            else if (k == "Database") cfg.database = v;
            else if (k == "Trusted_Connection") cfg.trustedConnection = (v == "yes" || v == "YES" || v == "true" || v == "1");
            else if (k == "Uid") cfg.uid = v;
            else if (k == "Pwd") cfg.pwd = v;
            else if (k == "Driver") cfg.driver = v;
        }
        return cfg;
    }

    bool isSafeSqlIdentifier(const string& name) {
        if (name.empty()) return false;
        for (char c : name) {
            bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                      (c >= '0' && c <= '9') || c == '_';
            if (!ok) return false;
        }
        return true;
    }

    string buildConnStr(const DbConfig& cfg, const string& driverName, const string& dbName) {
        string cs = "Driver={" + driverName + "};Server=" + cfg.server + ";Database=" + dbName + ";";
        cs += cfg.trustedConnection ? "Trusted_Connection=yes;" : ("Uid=" + cfg.uid + ";Pwd=" + cfg.pwd + ";");
        if (driverName.find("18") != string::npos || driverName.find("17") != string::npos) {
            cs += "Encrypt=yes;TrustServerCertificate=yes;";
        }
        return cs;
    }

    void disconnectHandles() {
        if (g_hDbc != SQL_NULL_HDBC) {
            if (g_connected) SQLDisconnect(g_hDbc);
            SQLFreeHandle(SQL_HANDLE_DBC, g_hDbc);
            g_hDbc = SQL_NULL_HDBC;
        }
        g_connected = false;
    }

    bool tryConnectWithDriver(const DbConfig& cfg, const string& driverName, const string& dbName) {
        disconnectHandles();
        if (g_hEnv == SQL_NULL_HENV) {
            if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &g_hEnv))) {
                g_lastError = "Khong the cap phat SQLHENV.";
                return false;
            }
            SQLSetEnvAttr(g_hEnv, SQL_ATTR_ODBC_VERSION, (SQLPOINTER)SQL_OV_ODBC3, 0);
        }
        if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_DBC, g_hEnv, &g_hDbc))) {
            g_lastError = "Khong the cap phat SQLHDBC.";
            return false;
        }
        SQLSetConnectAttr(g_hDbc, SQL_LOGIN_TIMEOUT, (SQLPOINTER)5, 0);
        SQLSetConnectAttr(g_hDbc, SQL_ATTR_CONNECTION_TIMEOUT, (SQLPOINTER)5, 0);

        wstring connW = utf8ToWide(buildConnStr(cfg, driverName, dbName));
        SQLWCHAR outConn[1024] = {0};
        SQLSMALLINT outLen = 0;
        SQLRETURN rc = SQLDriverConnectW(g_hDbc, nullptr, (SQLWCHAR*)connW.c_str(), SQL_NTS,
                                         outConn, 1024, &outLen, SQL_DRIVER_NOPROMPT);
        if (SQL_SUCCEEDED(rc)) {
            g_connected = true;
            g_activeDriver = driverName;
            return true;
        }
        g_lastError = extractOdbcError(SQL_HANDLE_DBC, g_hDbc);
        disconnectHandles();
        return false;
    }

    bool tryConnectOrCreateDb(const DbConfig& cfg, const string& driverName) {
        if (tryConnectWithDriver(cfg, driverName, cfg.database)) return true;
        if (!tryConnectWithDriver(cfg, driverName, "master")) return false;
        try {
            wstring createDbSql = L"IF DB_ID(N'" + utf8ToWide(cfg.database) + L"') IS NULL "
                                  L"CREATE DATABASE [" + utf8ToWide(cfg.database) + L"];";
            execImmediate(createDbSql.c_str());
            return tryConnectWithDriver(cfg, driverName, cfg.database);
        } catch (const DbException& ex) {
            g_lastError = ex.what();
            return false;
        }
    }

    void ensureTables() {
        const wchar_t* ddlQueries[] = {
            L"IF OBJECT_ID(N'dbo.Admins', N'U') IS NULL "
            L"CREATE TABLE dbo.Admins ("
            L"id NVARCHAR(32) NOT NULL, username NVARCHAR(64) NOT NULL, password NVARCHAR(128) NOT NULL, "
            L"CONSTRAINT PK_Admins PRIMARY KEY (id), "
            L"CONSTRAINT UQ_Admins_Username UNIQUE (username), "
            L"CONSTRAINT CK_Admins_Id_NotEmpty CHECK (LEN(LTRIM(RTRIM(id))) > 0), "
            L"CONSTRAINT CK_Admins_Username_NotEmpty CHECK (LEN(LTRIM(RTRIM(username))) > 0), "
            L"CONSTRAINT CK_Admins_Password_NotEmpty CHECK (LEN(password) > 0));",

            L"IF OBJECT_ID(N'dbo.Customers', N'U') IS NULL "
            L"CREATE TABLE dbo.Customers ("
            L"id NVARCHAR(32) NOT NULL, username NVARCHAR(64) NOT NULL, password NVARCHAR(128) NOT NULL, "
            L"name NVARCHAR(128) NOT NULL, phone NVARCHAR(32) NOT NULL, licensePlate NVARCHAR(32) NOT NULL, "
            L"carModel NVARCHAR(128) NOT NULL, "
            L"batteryCapacity FLOAT NOT NULL CONSTRAINT DF_Customers_BatteryCapacity DEFAULT (75.0), "
            L"balance FLOAT NOT NULL CONSTRAINT DF_Customers_Balance DEFAULT (0.0), "
            L"batteryPercent FLOAT NOT NULL CONSTRAINT DF_Customers_BatteryPercent DEFAULT (30.0), "
            L"vehicleType INT NOT NULL CONSTRAINT DF_Customers_VehicleType DEFAULT (0), "
            L"CONSTRAINT PK_Customers PRIMARY KEY (id), "
            L"CONSTRAINT UQ_Customers_Username UNIQUE (username), "
            L"CONSTRAINT CK_Customers_Id_NotEmpty CHECK (LEN(LTRIM(RTRIM(id))) > 0), "
            L"CONSTRAINT CK_Customers_Username_NotEmpty CHECK (LEN(LTRIM(RTRIM(username))) > 0), "
            L"CONSTRAINT CK_Customers_Password_NotEmpty CHECK (LEN(password) > 0), "
            L"CONSTRAINT CK_Customers_Name_NotEmpty CHECK (LEN(LTRIM(RTRIM(name))) > 0), "
            L"CONSTRAINT CK_Customers_BatteryCapacity CHECK (batteryCapacity > 0), "
            L"CONSTRAINT CK_Customers_Balance CHECK (balance >= 0), "
            L"CONSTRAINT CK_Customers_BatteryPercent CHECK (batteryPercent >= 0 AND batteryPercent <= 100), "
            L"CONSTRAINT CK_Customers_VehicleType CHECK (vehicleType IN (0, 1)));",

            L"IF OBJECT_ID(N'dbo.Stations', N'U') IS NULL "
            L"CREATE TABLE dbo.Stations ("
            L"stationId NVARCHAR(32) NOT NULL, name NVARCHAR(128) NOT NULL, address NVARCHAR(256) NOT NULL, "
            L"totalKWh FLOAT NOT NULL CONSTRAINT DF_Stations_TotalKWh DEFAULT (0.0), "
            L"latitude FLOAT NOT NULL CONSTRAINT DF_Stations_Latitude DEFAULT (0.0), "
            L"longitude FLOAT NOT NULL CONSTRAINT DF_Stations_Longitude DEFAULT (0.0), "
            L"CONSTRAINT PK_Stations PRIMARY KEY (stationId), "
            L"CONSTRAINT CK_Stations_Id_NotEmpty CHECK (LEN(LTRIM(RTRIM(stationId))) > 0), "
            L"CONSTRAINT CK_Stations_Name_NotEmpty CHECK (LEN(LTRIM(RTRIM(name))) > 0), "
            L"CONSTRAINT CK_Stations_TotalKWh CHECK (totalKWh >= 0));",

            L"IF COL_LENGTH(N'dbo.Stations', N'latitude') IS NULL "
            L"ALTER TABLE dbo.Stations ADD latitude FLOAT NOT NULL CONSTRAINT DF_Stations_Latitude DEFAULT (0.0);",
            L"IF COL_LENGTH(N'dbo.Stations', N'longitude') IS NULL "
            L"ALTER TABLE dbo.Stations ADD longitude FLOAT NOT NULL CONSTRAINT DF_Stations_Longitude DEFAULT (0.0);",

            L"IF OBJECT_ID(N'dbo.Ports', N'U') IS NULL "
            L"CREATE TABLE dbo.Ports ("
            L"stationId NVARCHAR(32) NOT NULL, portId NVARCHAR(32) NOT NULL, type INT NOT NULL, "
            L"powerKW FLOAT NOT NULL, status INT NOT NULL CONSTRAINT DF_Ports_Status DEFAULT (0), "
            L"pricePerKWh FLOAT NOT NULL, currentSessionId NVARCHAR(64) NOT NULL CONSTRAINT DF_Ports_CurrentSessionId DEFAULT (N''), "
            L"CONSTRAINT PK_Ports PRIMARY KEY (stationId, portId), "
            L"CONSTRAINT FK_Ports_Stations FOREIGN KEY (stationId) REFERENCES dbo.Stations(stationId) ON DELETE CASCADE ON UPDATE CASCADE, "
            L"CONSTRAINT CK_Ports_PortId_NotEmpty CHECK (LEN(LTRIM(RTRIM(portId))) > 0), "
            L"CONSTRAINT CK_Ports_Type CHECK (type IN (0, 1, 2)), "
            L"CONSTRAINT CK_Ports_PowerKW CHECK (powerKW > 0), "
            L"CONSTRAINT CK_Ports_Status CHECK (status IN (0, 1, 2)), "
            L"CONSTRAINT CK_Ports_PricePerKWh CHECK (pricePerKWh >= 0), "
            L"CONSTRAINT CK_Ports_OccupiedSession CHECK (status <> 1 OR LEN(LTRIM(RTRIM(currentSessionId))) > 0));",

            L"IF OBJECT_ID(N'dbo.SwapStations', N'U') IS NULL "
            L"CREATE TABLE dbo.SwapStations ("
            L"stationId NVARCHAR(32) NOT NULL, name NVARCHAR(128) NOT NULL, address NVARCHAR(256) NOT NULL, "
            L"totalSlots INT NOT NULL, availableBatteries INT NOT NULL, swapFee FLOAT NOT NULL, "
            L"totalKWh FLOAT NOT NULL CONSTRAINT DF_SwapStations_TotalKWh DEFAULT (0.0), "
            L"latitude FLOAT NOT NULL CONSTRAINT DF_SwapStations_Latitude DEFAULT (0.0), "
            L"longitude FLOAT NOT NULL CONSTRAINT DF_SwapStations_Longitude DEFAULT (0.0), "
            L"CONSTRAINT PK_SwapStations PRIMARY KEY (stationId), "
            L"CONSTRAINT CK_SwapStations_Id_NotEmpty CHECK (LEN(LTRIM(RTRIM(stationId))) > 0), "
            L"CONSTRAINT CK_SwapStations_Name_NotEmpty CHECK (LEN(LTRIM(RTRIM(name))) > 0), "
            L"CONSTRAINT CK_SwapStations_TotalSlots CHECK (totalSlots > 0), "
            L"CONSTRAINT CK_SwapStations_AvailableBatteries CHECK (availableBatteries >= 0 AND availableBatteries <= totalSlots), "
            L"CONSTRAINT CK_SwapStations_SwapFee CHECK (swapFee > 0), "
            L"CONSTRAINT CK_SwapStations_TotalKWh CHECK (totalKWh >= 0));",

            L"IF COL_LENGTH(N'dbo.SwapStations', N'latitude') IS NULL "
            L"ALTER TABLE dbo.SwapStations ADD latitude FLOAT NOT NULL CONSTRAINT DF_SwapStations_Latitude DEFAULT (0.0);",
            L"IF COL_LENGTH(N'dbo.SwapStations', N'longitude') IS NULL "
            L"ALTER TABLE dbo.SwapStations ADD longitude FLOAT NOT NULL CONSTRAINT DF_SwapStations_Longitude DEFAULT (0.0);",

            L"IF OBJECT_ID(N'dbo.Sessions', N'U') IS NULL "
            L"CREATE TABLE dbo.Sessions ("
            L"sessionId NVARCHAR(64) NOT NULL, customerId NVARCHAR(32) NOT NULL, "
            L"stationId NVARCHAR(32) NOT NULL, portId NVARCHAR(32) NOT NULL, "
            L"startTime BIGINT NOT NULL, endTime BIGINT NOT NULL CONSTRAINT DF_Sessions_EndTime DEFAULT (0), "
            L"energyKWh FLOAT NOT NULL CONSTRAINT DF_Sessions_EnergyKWh DEFAULT (0.0), "
            L"cost FLOAT NOT NULL CONSTRAINT DF_Sessions_Cost DEFAULT (0.0), "
            L"isActive BIT NOT NULL CONSTRAINT DF_Sessions_IsActive DEFAULT (1), "
            L"CONSTRAINT PK_Sessions PRIMARY KEY (sessionId), "
            L"CONSTRAINT FK_Sessions_Customers FOREIGN KEY (customerId) REFERENCES dbo.Customers(id) ON DELETE CASCADE ON UPDATE CASCADE, "
            L"CONSTRAINT CK_Sessions_Id_NotEmpty CHECK (LEN(LTRIM(RTRIM(sessionId))) > 0), "
            L"CONSTRAINT CK_Sessions_StationId_NotEmpty CHECK (LEN(LTRIM(RTRIM(stationId))) > 0), "
            L"CONSTRAINT CK_Sessions_PortId_NotEmpty CHECK (LEN(LTRIM(RTRIM(portId))) > 0), "
            L"CONSTRAINT CK_Sessions_StartTime CHECK (startTime > 0), "
            L"CONSTRAINT CK_Sessions_EndTime CHECK ((isActive = 1 AND endTime = 0) OR (isActive = 0 AND endTime >= startTime)), "
            L"CONSTRAINT CK_Sessions_EnergyKWh CHECK (energyKWh >= 0), "
            L"CONSTRAINT CK_Sessions_Cost CHECK (cost >= 0));",

            L"IF OBJECT_ID(N'dbo.Invoices', N'U') IS NULL "
            L"CREATE TABLE dbo.Invoices ("
            L"invoiceId NVARCHAR(64) NOT NULL, sessionId NVARCHAR(64) NOT NULL, customerId NVARCHAR(32) NOT NULL, "
            L"totalAmount FLOAT NOT NULL, date BIGINT NOT NULL, "
            L"CONSTRAINT PK_Invoices PRIMARY KEY (invoiceId), "
            L"CONSTRAINT UQ_Invoices_SessionId UNIQUE (sessionId), "
            L"CONSTRAINT FK_Invoices_Sessions FOREIGN KEY (sessionId) REFERENCES dbo.Sessions(sessionId) ON DELETE CASCADE ON UPDATE CASCADE, "
            L"CONSTRAINT FK_Invoices_Customers FOREIGN KEY (customerId) REFERENCES dbo.Customers(id), "
            L"CONSTRAINT CK_Invoices_Id_NotEmpty CHECK (LEN(LTRIM(RTRIM(invoiceId))) > 0), "
            L"CONSTRAINT CK_Invoices_TotalAmount CHECK (totalAmount >= 0), "
            L"CONSTRAINT CK_Invoices_Date CHECK (date > 0));"
        };

        for (size_t i = 0; i < sizeof(ddlQueries) / sizeof(ddlQueries[0]); ++i) {
            execImmediate(ddlQueries[i]);
        }
    }

    bool ensureConnected() {
        if (g_connected && g_hDbc != SQL_NULL_HDBC) {
            SQLUINTEGER dead = SQL_CD_FALSE;
            if (SQL_SUCCEEDED(SQLGetConnectAttr(g_hDbc, SQL_ATTR_CONNECTION_DEAD, &dead, 0, nullptr)) &&
                dead == SQL_CD_FALSE) {
                return true;
            }
            disconnectHandles();
        }
        return Database::initialize();
    }

    // --- Ham ghi tung bang su dung execBatch<T> (OOP7 Template + RAII) ---
    void insertAdmins(const MyVector<Admin>& admins) {
        execBatch(
            L"INSERT INTO dbo.Admins (id, username, password) VALUES (?, ?, ?)",
            admins,
            [](OdbcStmt& stmt, const Admin& a) {
                WParamSlot pId, pUser, pPass;
                stmt.bindStr(1, pId, a.getId(), 32);
                stmt.bindStr(2, pUser, a.getUsername(), 64);
                stmt.bindStr(3, pPass, a.getPassword(), 128);
                stmt.execute();
            }
        );
    }

    void upsertCustomers(const MyVector<Customer>& customers, bool pureInsert) {
        const wchar_t* sql = pureInsert
            ? L"INSERT INTO dbo.Customers "
              L"(id, username, password, name, phone, licensePlate, carModel, "
              L"batteryCapacity, balance, batteryPercent, vehicleType) "
              L"VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"
            : L"MERGE dbo.Customers WITH (HOLDLOCK) AS t "
              L"USING (SELECT ? AS id, ? AS username, ? AS password, ? AS name, ? AS phone, "
              L"? AS licensePlate, ? AS carModel, ? AS batteryCapacity, ? AS balance, "
              L"? AS batteryPercent, ? AS vehicleType) AS s ON t.id = s.id "
              L"WHEN MATCHED THEN UPDATE SET "
              L"username = s.username, password = s.password, name = s.name, phone = s.phone, "
              L"licensePlate = s.licensePlate, carModel = s.carModel, batteryCapacity = s.batteryCapacity, "
              L"balance = s.balance, batteryPercent = s.batteryPercent, vehicleType = s.vehicleType "
              L"WHEN NOT MATCHED THEN INSERT "
              L"(id, username, password, name, phone, licensePlate, carModel, "
              L"batteryCapacity, balance, batteryPercent, vehicleType) "
              L"VALUES (s.id, s.username, s.password, s.name, s.phone, s.licensePlate, "
              L"s.carModel, s.batteryCapacity, s.balance, s.batteryPercent, s.vehicleType);";

        execBatch(sql, customers, [](OdbcStmt& stmt, const Customer& c) {
            WParamSlot pId, pUser, pPass, pName, pPhone, pPlate, pModel;
            SQLDOUBLE cap = c.getBatteryCapacity(), bal = c.getBalance(), batPct = c.getBatteryPercent();
            SQLINTEGER vType = (SQLINTEGER)c.getVehicleType();
            stmt.bindStr(1, pId, c.getId(), 32);
            stmt.bindStr(2, pUser, c.getUsername(), 64);
            stmt.bindStr(3, pPass, c.getPassword(), 128);
            stmt.bindStr(4, pName, c.getName(), 128);
            stmt.bindStr(5, pPhone, c.getPhone(), 32);
            stmt.bindStr(6, pPlate, c.getLicensePlate(), 32);
            stmt.bindStr(7, pModel, c.getCarModel(), 128);
            stmt.bindDouble(8, cap);
            stmt.bindDouble(9, bal);
            stmt.bindDouble(10, batPct);
            stmt.bindInt(11, vType);
            stmt.execute();
        });
    }

    void insertStationsAndPorts(const MyVector<ChargingStation>& stations) {
        execBatch(
            L"INSERT INTO dbo.Stations (stationId, name, address, totalKWh, latitude, longitude) VALUES (?, ?, ?, ?, ?, ?)",
            stations,
            [](OdbcStmt& stmt, const ChargingStation& st) {
                WParamSlot pId, pName, pAddr;
                SQLDOUBLE totalKWh = st.getTotalKWh(), lat = st.getLatitude(), lon = st.getLongitude();
                stmt.bindStr(1, pId, st.getStationId(), 32);
                stmt.bindStr(2, pName, st.getName(), 128);
                stmt.bindStr(3, pAddr, st.getAddress(), 256);
                stmt.bindDouble(4, totalKWh);
                stmt.bindDouble(5, lat);
                stmt.bindDouble(6, lon);
                stmt.execute();
            }
        );

        OdbcStmt hPort;
        hPort.prepare(
            L"INSERT INTO dbo.Ports "
            L"(stationId, portId, type, powerKW, status, pricePerKWh, currentSessionId) "
            L"VALUES (?, ?, ?, ?, ?, ?, ?)"
        );
        for (size_t i = 0; i < stations.size(); ++i) {
            const ChargingStation& st = stations[i];
            const MyVector<ChargingPort>& ports = st.getPorts();
            for (size_t j = 0; j < ports.size(); ++j) {
                const ChargingPort& p = ports[j];
                WParamSlot pStId, pPortId, pSessId;
                SQLINTEGER pType = (SQLINTEGER)p.getType(), status = (SQLINTEGER)p.getStatus();
                SQLDOUBLE pwr = p.getPowerKW(), price = p.getPricePerKWh();
                hPort.bindStr(1, pStId, st.getStationId(), 32);
                hPort.bindStr(2, pPortId, p.getPortId(), 32);
                hPort.bindInt(3, pType);
                hPort.bindDouble(4, pwr);
                hPort.bindInt(5, status);
                hPort.bindDouble(6, price);
                hPort.bindStr(7, pSessId, p.getCurrentSessionId(), 64);
                hPort.execute();
                hPort.resetParams();
            }
        }
    }

    void insertSwapStations(const MyVector<SwapStation>& swapStations) {
        execBatch(
            L"INSERT INTO dbo.SwapStations "
            L"(stationId, name, address, totalSlots, availableBatteries, swapFee, totalKWh, latitude, longitude) "
            L"VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)",
            swapStations,
            [](OdbcStmt& stmt, const SwapStation& sw) {
                WParamSlot pId, pName, pAddr;
                SQLINTEGER slots = sw.getTotalSlots(), avail = sw.getAvailableBatteries();
                SQLDOUBLE fee = sw.getSwapFee(), totalKWh = sw.getTotalKWh(), lat = sw.getLatitude(), lon = sw.getLongitude();
                stmt.bindStr(1, pId, sw.getStationId(), 32);
                stmt.bindStr(2, pName, sw.getName(), 128);
                stmt.bindStr(3, pAddr, sw.getAddress(), 256);
                stmt.bindInt(4, slots);
                stmt.bindInt(5, avail);
                stmt.bindDouble(6, fee);
                stmt.bindDouble(7, totalKWh);
                stmt.bindDouble(8, lat);
                stmt.bindDouble(9, lon);
                stmt.execute();
            }
        );
    }

    void insertSessionsAndInvoices(const MyVector<ChargingSession>& sessions, const MyVector<Invoice>& invoices) {
        execBatch(
            L"INSERT INTO dbo.Sessions "
            L"(sessionId, customerId, stationId, portId, startTime, endTime, energyKWh, cost, isActive) "
            L"VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)",
            sessions,
            [](OdbcStmt& stmt, const ChargingSession& s) {
                WParamSlot pSesId, pCustId, pStId, pPortId;
                SQLBIGINT startT = s.getStartTime(), endT = s.getEndTime();
                SQLDOUBLE energy = s.getEnergyKWh(), cost = s.getCost();
                SQLINTEGER active = s.getIsActive() ? 1 : 0;
                stmt.bindStr(1, pSesId, s.getSessionId(), 64);
                stmt.bindStr(2, pCustId, s.getCustomerId(), 32);
                stmt.bindStr(3, pStId, s.getStationId(), 32);
                stmt.bindStr(4, pPortId, s.getPortId(), 32);
                stmt.bindBigInt(5, startT);
                stmt.bindBigInt(6, endT);
                stmt.bindDouble(7, energy);
                stmt.bindDouble(8, cost);
                stmt.bindBit(9, active);
                stmt.execute();
            }
        );

        execBatch(
            L"INSERT INTO dbo.Invoices (invoiceId, sessionId, customerId, totalAmount, date) VALUES (?, ?, ?, ?, ?)",
            invoices,
            [](OdbcStmt& stmt, const Invoice& inv) {
                WParamSlot pInvId, pSesId, pCustId;
                SQLDOUBLE amount = inv.getTotalAmount();
                SQLBIGINT date = inv.getDate();
                stmt.bindStr(1, pInvId, inv.getInvoiceId(), 64);
                stmt.bindStr(2, pSesId, inv.getSessionId(), 64);
                stmt.bindStr(3, pCustId, inv.getCustomerId(), 32);
                stmt.bindDouble(4, amount);
                stmt.bindBigInt(5, date);
                stmt.execute();
            }
        );
    }

    // --- Boc xu ly ngoai le tap trung tai ranh gioi API (OOP8 try-catch) ---
    template <typename Action>
    bool runDbAction(Action fn) {
        if (!ensureConnected()) return false;
        try {
            fn();
            return true;
        } catch (const exception& ex) {
            g_lastError = ex.what();
            return false;
        }
    }
}

// =====================================================================
// API CONG KHAI CUA DATABASE (GIU NGUYEN CHU KY HAM DE TUONG THICH)
// =====================================================================

bool Database::initialize() {
    if (g_connected && g_schemaReady) return true;

    DbConfig cfg = loadDbConfig();
    if (!isSafeSqlIdentifier(cfg.database)) cfg.database = "EVC_System";

    bool ok = false;
    if (!cfg.driver.empty()) {
        ok = tryConnectOrCreateDb(cfg, cfg.driver);
    } else {
        const char* defaultDrivers[] = {
            "ODBC Driver 18 for SQL Server",
            "ODBC Driver 17 for SQL Server",
            "SQL Server"
        };
        for (size_t i = 0; i < sizeof(defaultDrivers) / sizeof(defaultDrivers[0]); ++i) {
            if (tryConnectOrCreateDb(cfg, defaultDrivers[i])) {
                ok = true;
                break;
            }
        }
    }

    if (!ok) {
        cerr << "[SQL Server] Loi ket noi: " << g_lastError << endl;
        return false;
    }

    try {
        ensureTables();
    } catch (const exception& ex) {
        g_lastError = ex.what();
        cerr << "[SQL Server] Loi khoi tao bang: " << g_lastError << endl;
        return false;
    }

    g_schemaReady = true;
    return true;
}

void Database::shutdown() {
    disconnectHandles();
    if (g_hEnv != SQL_NULL_HENV) {
        SQLFreeHandle(SQL_HANDLE_ENV, g_hEnv);
        g_hEnv = SQL_NULL_HENV;
    }
    g_schemaReady = false;
}

bool Database::isConnected() { return g_connected; }
string Database::getLastError() { return g_lastError; }

bool Database::loadUsers(MyVector<Admin>& admins, MyVector<Customer>& customers) {
    return runDbAction([&]() {
        // LUU Y ODBC: SQLGetData bat buoc phai doc tung cot theo thu tu tang dan (1 -> N),
        // khong truyen truc tiep vao tham so constructor vi C++11 khong dam bao thu tu danh gia tham so.
        queryRows(L"SELECT id, username, password FROM dbo.Admins ORDER BY id", [&](const OdbcStmt& s) {
            string id = s.getStr(1);
            string user = s.getStr(2);
            string pass = s.getStr(3);
            admins.push_back(Admin(id, user, pass));
        });
        queryRows(
            L"SELECT id, username, password, name, phone, licensePlate, carModel, "
            L"batteryCapacity, balance, batteryPercent, vehicleType FROM dbo.Customers ORDER BY id",
            [&](const OdbcStmt& s) {
                string id = s.getStr(1);
                string user = s.getStr(2);
                string pass = s.getStr(3);
                string name = s.getStr(4);
                string phone = s.getStr(5);
                string plate = s.getStr(6);
                string model = s.getStr(7);
                float cap = s.getFloat(8);
                float bal = s.getFloat(9);
                float batPct = s.getFloat(10);
                VehicleType vType = (s.getInt(11) == 1) ? VEHICLE_MOTORBIKE : VEHICLE_CAR;
                customers.push_back(Customer(id, user, pass, name, phone, plate, model, cap, bal, batPct, vType));
            }
        );
    });
}

bool Database::saveUsers(const MyVector<Admin>& admins, const MyVector<Customer>& customers) {
    return runDbAction([&]() {
        OdbcTransaction tx;
        execImmediate(L"DELETE FROM dbo.Admins;");
        execImmediate(
            L"DELETE FROM dbo.Customers WHERE id NOT IN ("
            L"SELECT customerId FROM dbo.Sessions UNION SELECT customerId FROM dbo.Invoices);"
        );
        insertAdmins(admins);
        upsertCustomers(customers, false);
        tx.commit();
    });
}

bool Database::loadStations(MyVector<ChargingStation>& stations, MyVector<SwapStation>& swapStations) {
    return runDbAction([&]() {
        MyHashMap<size_t> stIndex;
        queryRows(
            L"SELECT stationId, name, address, totalKWh, latitude, longitude FROM dbo.Stations ORDER BY stationId",
            [&](const OdbcStmt& s) {
                string id = s.getStr(1);
                string name = s.getStr(2);
                string addr = s.getStr(3);
                float totalKWh = s.getFloat(4);
                double lat = s.getDouble(5);
                double lon = s.getDouble(6);
                stations.push_back(ChargingStation(id, name, addr, totalKWh, lat, lon));
                stIndex.put(id, stations.size() - 1);
            }
        );
        queryRows(
            L"SELECT stationId, portId, type, powerKW, status, pricePerKWh, currentSessionId "
            L"FROM dbo.Ports ORDER BY stationId, portId",
            [&](const OdbcStmt& s) {
                string stId = s.getStr(1);
                string pId = s.getStr(2);
                PortType pType = (PortType)s.getInt(3);
                float pwr = s.getFloat(4);
                PortStatus pStatus = (PortStatus)s.getInt(5);
                float price = s.getFloat(6);
                string sessId = s.getStr(7);
                size_t idx = 0;
                if (stIndex.get(stId, idx) && idx < stations.size()) {
                    stations[idx].addPort(ChargingPort(pId, pType, pwr, price, pStatus, sessId));
                }
            }
        );
        queryRows(
            L"SELECT stationId, name, address, totalSlots, availableBatteries, swapFee, totalKWh, latitude, longitude "
            L"FROM dbo.SwapStations ORDER BY stationId",
            [&](const OdbcStmt& s) {
                string id = s.getStr(1);
                string name = s.getStr(2);
                string addr = s.getStr(3);
                int slots = s.getInt(4);
                int avail = s.getInt(5);
                float fee = s.getFloat(6);
                float totalKWh = s.getFloat(7);
                double lat = s.getDouble(8);
                double lon = s.getDouble(9);
                swapStations.push_back(SwapStation(id, name, addr, slots, avail, fee, totalKWh, lat, lon));
            }
        );
    });
}

bool Database::saveStations(const MyVector<ChargingStation>& stations, const MyVector<SwapStation>& swapStations) {
    return runDbAction([&]() {
        OdbcTransaction tx;
        execImmediate(L"DELETE FROM dbo.Ports;");
        execImmediate(L"DELETE FROM dbo.Stations;");
        execImmediate(L"DELETE FROM dbo.SwapStations;");
        insertStationsAndPorts(stations);
        insertSwapStations(swapStations);
        tx.commit();
    });
}

bool Database::loadSessionsAndInvoices(MyVector<ChargingSession>& sessions, MyVector<Invoice>& invoices) {
    return runDbAction([&]() {
        queryRows(
            L"SELECT sessionId, customerId, stationId, portId, startTime, endTime, energyKWh, cost, isActive "
            L"FROM dbo.Sessions ORDER BY startTime",
            [&](const OdbcStmt& s) {
                string sesId = s.getStr(1);
                string custId = s.getStr(2);
                string stId = s.getStr(3);
                string portId = s.getStr(4);
                long long startT = s.getBigInt(5);
                long long endT = s.getBigInt(6);
                float energy = s.getFloat(7);
                float cost = s.getFloat(8);
                int active = s.getInt(9);
                ChargingSession ses(sesId, custId, stId, portId, startT);
                ses.setEndTime(endT);
                ses.setEnergyKWh(energy);
                ses.setCost(cost);
                ses.setIsActive(active != 0);
                sessions.push_back(ses);
            }
        );
        queryRows(
            L"SELECT invoiceId, sessionId, customerId, totalAmount, date FROM dbo.Invoices ORDER BY date",
            [&](const OdbcStmt& s) {
                string invId = s.getStr(1);
                string sesId = s.getStr(2);
                string custId = s.getStr(3);
                float amount = s.getFloat(4);
                long long date = s.getBigInt(5);
                invoices.push_back(Invoice(invId, sesId, custId, amount, date));
            }
        );
    });
}

bool Database::saveSessionsAndInvoices(const MyVector<ChargingSession>& sessions, const MyVector<Invoice>& invoices) {
    return runDbAction([&]() {
        OdbcTransaction tx;
        execImmediate(L"DELETE FROM dbo.Invoices;");
        execImmediate(L"DELETE FROM dbo.Sessions;");
        insertSessionsAndInvoices(sessions, invoices);
        tx.commit();
    });
}

bool Database::saveAll(const MyVector<Admin>& admins,
                       const MyVector<Customer>& customers,
                       const MyVector<ChargingStation>& stations,
                       const MyVector<SwapStation>& swapStations,
                       const MyVector<ChargingSession>& sessions,
                       const MyVector<Invoice>& invoices) {
    return runDbAction([&]() {
        OdbcTransaction tx;
        execImmediate(L"DELETE FROM dbo.Invoices;");
        execImmediate(L"DELETE FROM dbo.Sessions;");
        execImmediate(L"DELETE FROM dbo.Ports;");
        execImmediate(L"DELETE FROM dbo.Stations;");
        execImmediate(L"DELETE FROM dbo.SwapStations;");
        execImmediate(L"DELETE FROM dbo.Customers;");
        execImmediate(L"DELETE FROM dbo.Admins;");

        insertAdmins(admins);
        upsertCustomers(customers, true);
        insertStationsAndPorts(stations);
        insertSwapStations(swapStations);
        insertSessionsAndInvoices(sessions, invoices);
        tx.commit();
    });
}
