#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <sql.h>
#include <sqlext.h>

#include "Database.h"

#include <fstream>
#include <iostream>
#include <cstring>

using namespace std;

namespace {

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
        int needed = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), nullptr, 0);
        if (needed <= 0) {
            needed = MultiByteToWideChar(CP_ACP, 0, str.c_str(), (int)str.size(), nullptr, 0);
            if (needed <= 0) return L"";
            wstring res(needed, L'\0');
            MultiByteToWideChar(CP_ACP, 0, str.c_str(), (int)str.size(), &res[0], needed);
            return res;
        }
        wstring res(needed, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), &res[0], needed);
        return res;
    }

    string wideToUtf8(const wchar_t* wstr, int wcharLen = -1) {
        if (!wstr) return "";
        if (wcharLen == 0) return "";
        int needed = WideCharToMultiByte(CP_UTF8, 0, wstr, wcharLen, nullptr, 0, nullptr, nullptr);
        if (needed <= 0) return "";
        string res(needed, '\0');
        WideCharToMultiByte(CP_UTF8, 0, wstr, wcharLen, &res[0], needed, nullptr, nullptr);
        if (wcharLen == -1 && !res.empty() && res.back() == '\0') {
            res.pop_back();
        }
        return res;
    }

    string extractOdbcError(SQLSMALLINT handleType, SQLHANDLE handle) {
        if (handle == SQL_NULL_HANDLE) return "";
        SQLWCHAR sqlState[6] = {0};
        SQLINTEGER nativeError = 0;
        SQLWCHAR msg[1024] = {0};
        SQLSMALLINT msgLen = 0;
        string full;
        SQLSMALLINT idx = 1;
        while (SQLGetDiagRecW(handleType, handle, idx, sqlState, &nativeError, msg, 1024, &msgLen) == SQL_SUCCESS) {
            if (!full.empty()) full += " | ";
            full += "[" + wideToUtf8(sqlState) + "] " + wideToUtf8(msg);
            idx++;
        }
        return full;
    }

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
        string cs = "Driver={" + driverName + "};"
                    "Server=" + cfg.server + ";"
                    "Database=" + dbName + ";";
        if (cfg.trustedConnection) {
            cs += "Trusted_Connection=yes;";
        } else {
            cs += "Uid=" + cfg.uid + ";Pwd=" + cfg.pwd + ";";
        }
        if (driverName.find("18") != string::npos || driverName.find("17") != string::npos) {
            cs += "Encrypt=yes;TrustServerCertificate=yes;";
        }
        return cs;
    }

    void disconnectHandles() {
        if (g_hDbc != SQL_NULL_HDBC) {
            if (g_connected) {
                SQLDisconnect(g_hDbc);
            }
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

        SQLRETURN rc = SQLDriverConnectW(
            g_hDbc,
            nullptr,
            (SQLWCHAR*)connW.c_str(),
            SQL_NTS,
            outConn,
            1024,
            &outLen,
            SQL_DRIVER_NOPROMPT
        );

        if (SQL_SUCCEEDED(rc)) {
            g_connected = true;
            g_activeDriver = driverName;
            return true;
        }

        g_lastError = extractOdbcError(SQL_HANDLE_DBC, g_hDbc);
        disconnectHandles();
        return false;
    }

    bool execSqlImmediate(const wstring& sqlW) {
        if (!g_connected || g_hDbc == SQL_NULL_HDBC) return false;
        SQLHSTMT hStmt = SQL_NULL_HSTMT;
        if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT, g_hDbc, &hStmt))) {
            g_lastError = extractOdbcError(SQL_HANDLE_DBC, g_hDbc);
            return false;
        }
        SQLRETURN rc = SQLExecDirectW(hStmt, (SQLWCHAR*)sqlW.c_str(), SQL_NTS);
        if (!SQL_SUCCEEDED(rc) && rc != SQL_NO_DATA) {
            g_lastError = extractOdbcError(SQL_HANDLE_STMT, hStmt);
            SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
            return false;
        }
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
        return true;
    }

    bool ensureTables() {
        const wchar_t* ddlQueries[] = {
            L"IF OBJECT_ID(N'dbo.Admins', N'U') IS NULL "
            L"CREATE TABLE dbo.Admins ("
            L"id NVARCHAR(32) NOT NULL, "
            L"username NVARCHAR(64) NOT NULL, "
            L"password NVARCHAR(128) NOT NULL, "
            L"CONSTRAINT PK_Admins PRIMARY KEY (id), "
            L"CONSTRAINT UQ_Admins_Username UNIQUE (username), "
            L"CONSTRAINT CK_Admins_Id_NotEmpty CHECK (LEN(LTRIM(RTRIM(id))) > 0), "
            L"CONSTRAINT CK_Admins_Username_NotEmpty CHECK (LEN(LTRIM(RTRIM(username))) > 0), "
            L"CONSTRAINT CK_Admins_Password_NotEmpty CHECK (LEN(password) > 0));",

            L"IF OBJECT_ID(N'dbo.Customers', N'U') IS NULL "
            L"CREATE TABLE dbo.Customers ("
            L"id NVARCHAR(32) NOT NULL, "
            L"username NVARCHAR(64) NOT NULL, "
            L"password NVARCHAR(128) NOT NULL, "
            L"name NVARCHAR(128) NOT NULL, "
            L"phone NVARCHAR(32) NOT NULL, "
            L"licensePlate NVARCHAR(32) NOT NULL, "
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
            L"stationId NVARCHAR(32) NOT NULL, "
            L"name NVARCHAR(128) NOT NULL, "
            L"address NVARCHAR(256) NOT NULL, "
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
            L"stationId NVARCHAR(32) NOT NULL, "
            L"portId NVARCHAR(32) NOT NULL, "
            L"type INT NOT NULL, "
            L"powerKW FLOAT NOT NULL, "
            L"status INT NOT NULL CONSTRAINT DF_Ports_Status DEFAULT (0), "
            L"pricePerKWh FLOAT NOT NULL, "
            L"currentSessionId NVARCHAR(64) NOT NULL CONSTRAINT DF_Ports_CurrentSessionId DEFAULT (N''), "
            L"CONSTRAINT PK_Ports PRIMARY KEY (stationId, portId), "
            L"CONSTRAINT FK_Ports_Stations FOREIGN KEY (stationId) "
            L"REFERENCES dbo.Stations(stationId) ON DELETE CASCADE ON UPDATE CASCADE, "
            L"CONSTRAINT CK_Ports_PortId_NotEmpty CHECK (LEN(LTRIM(RTRIM(portId))) > 0), "
            L"CONSTRAINT CK_Ports_Type CHECK (type IN (0, 1, 2)), "
            L"CONSTRAINT CK_Ports_PowerKW CHECK (powerKW > 0), "
            L"CONSTRAINT CK_Ports_Status CHECK (status IN (0, 1, 2)), "
            L"CONSTRAINT CK_Ports_PricePerKWh CHECK (pricePerKWh >= 0), "
            L"CONSTRAINT CK_Ports_OccupiedSession CHECK (status <> 1 OR LEN(LTRIM(RTRIM(currentSessionId))) > 0));",

            L"IF OBJECT_ID(N'dbo.SwapStations', N'U') IS NULL "
            L"CREATE TABLE dbo.SwapStations ("
            L"stationId NVARCHAR(32) NOT NULL, "
            L"name NVARCHAR(128) NOT NULL, "
            L"address NVARCHAR(256) NOT NULL, "
            L"totalSlots INT NOT NULL, "
            L"availableBatteries INT NOT NULL, "
            L"swapFee FLOAT NOT NULL, "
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
            L"sessionId NVARCHAR(64) NOT NULL, "
            L"customerId NVARCHAR(32) NOT NULL, "
            L"stationId NVARCHAR(32) NOT NULL, "
            L"portId NVARCHAR(32) NOT NULL, "
            L"startTime BIGINT NOT NULL, "
            L"endTime BIGINT NOT NULL CONSTRAINT DF_Sessions_EndTime DEFAULT (0), "
            L"energyKWh FLOAT NOT NULL CONSTRAINT DF_Sessions_EnergyKWh DEFAULT (0.0), "
            L"cost FLOAT NOT NULL CONSTRAINT DF_Sessions_Cost DEFAULT (0.0), "
            L"isActive BIT NOT NULL CONSTRAINT DF_Sessions_IsActive DEFAULT (1), "
            L"CONSTRAINT PK_Sessions PRIMARY KEY (sessionId), "
            L"CONSTRAINT FK_Sessions_Customers FOREIGN KEY (customerId) "
            L"REFERENCES dbo.Customers(id) ON DELETE CASCADE ON UPDATE CASCADE, "
            L"CONSTRAINT CK_Sessions_Id_NotEmpty CHECK (LEN(LTRIM(RTRIM(sessionId))) > 0), "
            L"CONSTRAINT CK_Sessions_StationId_NotEmpty CHECK (LEN(LTRIM(RTRIM(stationId))) > 0), "
            L"CONSTRAINT CK_Sessions_PortId_NotEmpty CHECK (LEN(LTRIM(RTRIM(portId))) > 0), "
            L"CONSTRAINT CK_Sessions_StartTime CHECK (startTime > 0), "
            L"CONSTRAINT CK_Sessions_EndTime CHECK ((isActive = 1 AND endTime = 0) OR (isActive = 0 AND endTime >= startTime)), "
            L"CONSTRAINT CK_Sessions_EnergyKWh CHECK (energyKWh >= 0), "
            L"CONSTRAINT CK_Sessions_Cost CHECK (cost >= 0));",

            L"IF OBJECT_ID(N'dbo.Invoices', N'U') IS NULL "
            L"CREATE TABLE dbo.Invoices ("
            L"invoiceId NVARCHAR(64) NOT NULL, "
            L"sessionId NVARCHAR(64) NOT NULL, "
            L"customerId NVARCHAR(32) NOT NULL, "
            L"totalAmount FLOAT NOT NULL, "
            L"date BIGINT NOT NULL, "
            L"CONSTRAINT PK_Invoices PRIMARY KEY (invoiceId), "
            L"CONSTRAINT UQ_Invoices_SessionId UNIQUE (sessionId), "
            L"CONSTRAINT FK_Invoices_Sessions FOREIGN KEY (sessionId) "
            L"REFERENCES dbo.Sessions(sessionId) ON DELETE CASCADE ON UPDATE CASCADE, "
            L"CONSTRAINT FK_Invoices_Customers FOREIGN KEY (customerId) "
            L"REFERENCES dbo.Customers(id), "
            L"CONSTRAINT CK_Invoices_Id_NotEmpty CHECK (LEN(LTRIM(RTRIM(invoiceId))) > 0), "
            L"CONSTRAINT CK_Invoices_TotalAmount CHECK (totalAmount >= 0), "
            L"CONSTRAINT CK_Invoices_Date CHECK (date > 0));"
        };

        for (size_t i = 0; i < sizeof(ddlQueries) / sizeof(ddlQueries[0]); ++i) {
            if (!execSqlImmediate(ddlQueries[i])) {
                return false;
            }
        }
        return true;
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

    bool beginTx() {
        SQLRETURN rc = SQLSetConnectAttr(g_hDbc, SQL_ATTR_AUTOCOMMIT, (SQLPOINTER)SQL_AUTOCOMMIT_OFF, 0);
        if (!SQL_SUCCEEDED(rc)) {
            g_lastError = extractOdbcError(SQL_HANDLE_DBC, g_hDbc);
            return false;
        }
        return true;
    }

    void endTx(bool commit) {
        SQLEndTran(SQL_HANDLE_DBC, g_hDbc, commit ? SQL_COMMIT : SQL_ROLLBACK);
        SQLSetConnectAttr(g_hDbc, SQL_ATTR_AUTOCOMMIT, (SQLPOINTER)SQL_AUTOCOMMIT_ON, 0);
    }

    // --- Doc cot tu SQLHSTMT ---
    string getColStr(SQLHSTMT hStmt, SQLUSMALLINT col) {
        wchar_t buf[512] = {0};
        SQLLEN ind = 0;
        SQLRETURN rc = SQLGetData(hStmt, col, SQL_C_WCHAR, buf, sizeof(buf), &ind);
        if (!SQL_SUCCEEDED(rc) || ind == SQL_NULL_DATA) return "";
        return wideToUtf8(buf);
    }

    int getColInt(SQLHSTMT hStmt, SQLUSMALLINT col) {
        SQLINTEGER val = 0;
        SQLLEN ind = 0;
        SQLRETURN rc = SQLGetData(hStmt, col, SQL_C_SLONG, &val, 0, &ind);
        if (!SQL_SUCCEEDED(rc) || ind == SQL_NULL_DATA) return 0;
        return (int)val;
    }

    long long getColBigInt(SQLHSTMT hStmt, SQLUSMALLINT col) {
        SQLBIGINT val = 0;
        SQLLEN ind = 0;
        SQLRETURN rc = SQLGetData(hStmt, col, SQL_C_SBIGINT, &val, 0, &ind);
        if (!SQL_SUCCEEDED(rc) || ind == SQL_NULL_DATA) return 0;
        return (long long)val;
    }

    float getColFloat(SQLHSTMT hStmt, SQLUSMALLINT col) {
        SQLDOUBLE val = 0.0;
        SQLLEN ind = 0;
        SQLRETURN rc = SQLGetData(hStmt, col, SQL_C_DOUBLE, &val, 0, &ind);
        if (!SQL_SUCCEEDED(rc) || ind == SQL_NULL_DATA) return 0.0f;
        return (float)val;
    }

    double getColDouble(SQLHSTMT hStmt, SQLUSMALLINT col) {
        SQLDOUBLE val = 0.0;
        SQLLEN ind = 0;
        SQLRETURN rc = SQLGetData(hStmt, col, SQL_C_DOUBLE, &val, 0, &ind);
        if (!SQL_SUCCEEDED(rc) || ind == SQL_NULL_DATA) return 0.0;
        return (double)val;
    }

    // --- Helper bind tham so NVARCHAR cho Prepared Statement ---
    struct WParamSlot {
        wstring text;
        SQLLEN ind = SQL_NTS;

        void set(const string& utf8) {
            text = utf8ToWide(utf8);
            ind = SQL_NTS;
        }
    };

    SQLRETURN bindWStr(SQLHSTMT hStmt, SQLUSMALLINT paramIdx, WParamSlot& slot, SQLULEN maxColChars) {
        SQLULEN colSize = slot.text.empty() ? 1 : (SQLULEN)slot.text.size();
        if (colSize < maxColChars) colSize = maxColChars;
        SQLLEN bufBytes = (SQLLEN)((slot.text.size() + 1) * sizeof(wchar_t));
        return SQLBindParameter(
            hStmt, paramIdx, SQL_PARAM_INPUT,
            SQL_C_WCHAR, SQL_WVARCHAR,
            colSize, 0,
            (SQLPOINTER)slot.text.c_str(), bufBytes, &slot.ind
        );
    }

    SQLRETURN bindInt(SQLHSTMT hStmt, SQLUSMALLINT paramIdx, SQLINTEGER& val) {
        return SQLBindParameter(
            hStmt, paramIdx, SQL_PARAM_INPUT,
            SQL_C_SLONG, SQL_INTEGER,
            0, 0, &val, 0, nullptr
        );
    }

    SQLRETURN bindBit(SQLHSTMT hStmt, SQLUSMALLINT paramIdx, SQLINTEGER& val) {
        return SQLBindParameter(
            hStmt, paramIdx, SQL_PARAM_INPUT,
            SQL_C_SLONG, SQL_BIT,
            0, 0, &val, 0, nullptr
        );
    }

    SQLRETURN bindBigInt(SQLHSTMT hStmt, SQLUSMALLINT paramIdx, SQLBIGINT& val) {
        return SQLBindParameter(
            hStmt, paramIdx, SQL_PARAM_INPUT,
            SQL_C_SBIGINT, SQL_BIGINT,
            0, 0, &val, 0, nullptr
        );
    }

    SQLRETURN bindDouble(SQLHSTMT hStmt, SQLUSMALLINT paramIdx, SQLDOUBLE& val) {
        return SQLBindParameter(
            hStmt, paramIdx, SQL_PARAM_INPUT,
            SQL_C_DOUBLE, SQL_DOUBLE,
            0, 0, &val, 0, nullptr
        );
    }

    bool insertAdmins(const MyVector<Admin>& admins) {
        SQLHSTMT hStmt = SQL_NULL_HSTMT;
        if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT, g_hDbc, &hStmt))) return false;
        const wchar_t* sql = L"INSERT INTO dbo.Admins (id, username, password) VALUES (?, ?, ?)";
        if (!SQL_SUCCEEDED(SQLPrepareW(hStmt, (SQLWCHAR*)sql, SQL_NTS))) {
            g_lastError = extractOdbcError(SQL_HANDLE_STMT, hStmt);
            SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
            return false;
        }
        for (size_t i = 0; i < admins.size(); ++i) {
            WParamSlot pId, pUser, pPass;
            pId.set(admins[i].getId());
            pUser.set(admins[i].getUsername());
            pPass.set(admins[i].getPassword());
            bindWStr(hStmt, 1, pId, 32);
            bindWStr(hStmt, 2, pUser, 64);
            bindWStr(hStmt, 3, pPass, 128);
            if (!SQL_SUCCEEDED(SQLExecute(hStmt))) {
                g_lastError = extractOdbcError(SQL_HANDLE_STMT, hStmt);
                SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
                return false;
            }
            SQLFreeStmt(hStmt, SQL_RESET_PARAMS);
        }
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
        return true;
    }

    bool upsertCustomers(const MyVector<Customer>& customers, bool pureInsert) {
        SQLHSTMT hStmt = SQL_NULL_HSTMT;
        if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT, g_hDbc, &hStmt))) return false;
        const wchar_t* sql = pureInsert
            ? L"INSERT INTO dbo.Customers "
              L"(id, username, password, name, phone, licensePlate, carModel, "
              L"batteryCapacity, balance, batteryPercent, vehicleType) "
              L"VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"
            : L"MERGE dbo.Customers WITH (HOLDLOCK) AS t "
              L"USING (SELECT ? AS id, ? AS username, ? AS password, ? AS name, ? AS phone, "
              L"? AS licensePlate, ? AS carModel, ? AS batteryCapacity, ? AS balance, "
              L"? AS batteryPercent, ? AS vehicleType) AS s "
              L"ON t.id = s.id "
              L"WHEN MATCHED THEN UPDATE SET "
              L"username = s.username, password = s.password, name = s.name, phone = s.phone, "
              L"licensePlate = s.licensePlate, carModel = s.carModel, batteryCapacity = s.batteryCapacity, "
              L"balance = s.balance, batteryPercent = s.batteryPercent, vehicleType = s.vehicleType "
              L"WHEN NOT MATCHED THEN INSERT "
              L"(id, username, password, name, phone, licensePlate, carModel, "
              L"batteryCapacity, balance, batteryPercent, vehicleType) "
              L"VALUES (s.id, s.username, s.password, s.name, s.phone, s.licensePlate, "
              L"s.carModel, s.batteryCapacity, s.balance, s.batteryPercent, s.vehicleType);";
        if (!SQL_SUCCEEDED(SQLPrepareW(hStmt, (SQLWCHAR*)sql, SQL_NTS))) {
            g_lastError = extractOdbcError(SQL_HANDLE_STMT, hStmt);
            SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
            return false;
        }
        for (size_t i = 0; i < customers.size(); ++i) {
            const Customer& c = customers[i];
            WParamSlot pId, pUser, pPass, pName, pPhone, pPlate, pModel;
            pId.set(c.getId());
            pUser.set(c.getUsername());
            pPass.set(c.getPassword());
            pName.set(c.getName());
            pPhone.set(c.getPhone());
            pPlate.set(c.getLicensePlate());
            pModel.set(c.getCarModel());

            SQLDOUBLE cap = (SQLDOUBLE)c.getBatteryCapacity();
            SQLDOUBLE bal = (SQLDOUBLE)c.getBalance();
            SQLDOUBLE batPct = (SQLDOUBLE)c.getBatteryPercent();
            SQLINTEGER vType = (SQLINTEGER)c.getVehicleType();

            bindWStr(hStmt, 1, pId, 32);
            bindWStr(hStmt, 2, pUser, 64);
            bindWStr(hStmt, 3, pPass, 128);
            bindWStr(hStmt, 4, pName, 128);
            bindWStr(hStmt, 5, pPhone, 32);
            bindWStr(hStmt, 6, pPlate, 32);
            bindWStr(hStmt, 7, pModel, 128);
            bindDouble(hStmt, 8, cap);
            bindDouble(hStmt, 9, bal);
            bindDouble(hStmt, 10, batPct);
            bindInt(hStmt, 11, vType);

            if (!SQL_SUCCEEDED(SQLExecute(hStmt))) {
                g_lastError = extractOdbcError(SQL_HANDLE_STMT, hStmt);
                SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
                return false;
            }
            SQLFreeStmt(hStmt, SQL_RESET_PARAMS);
        }
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
        return true;
    }

    bool insertStationsAndPorts(const MyVector<ChargingStation>& stations) {
        SQLHSTMT hStmt = SQL_NULL_HSTMT;
        if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT, g_hDbc, &hStmt))) return false;
        const wchar_t* sqlSt = L"INSERT INTO dbo.Stations (stationId, name, address, totalKWh, latitude, longitude) VALUES (?, ?, ?, ?, ?, ?)";
        if (!SQL_SUCCEEDED(SQLPrepareW(hStmt, (SQLWCHAR*)sqlSt, SQL_NTS))) {
            g_lastError = extractOdbcError(SQL_HANDLE_STMT, hStmt);
            SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
            return false;
        }
        for (size_t i = 0; i < stations.size(); ++i) {
            const ChargingStation& st = stations[i];
            WParamSlot pId, pName, pAddr;
            pId.set(st.getStationId());
            pName.set(st.getName());
            pAddr.set(st.getAddress());
            SQLDOUBLE totalKWh = (SQLDOUBLE)st.getTotalKWh();
            SQLDOUBLE lat = (SQLDOUBLE)st.getLatitude();
            SQLDOUBLE lon = (SQLDOUBLE)st.getLongitude();
            bindWStr(hStmt, 1, pId, 32);
            bindWStr(hStmt, 2, pName, 128);
            bindWStr(hStmt, 3, pAddr, 256);
            bindDouble(hStmt, 4, totalKWh);
            bindDouble(hStmt, 5, lat);
            bindDouble(hStmt, 6, lon);
            if (!SQL_SUCCEEDED(SQLExecute(hStmt))) {
                g_lastError = extractOdbcError(SQL_HANDLE_STMT, hStmt);
                SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
                return false;
            }
            SQLFreeStmt(hStmt, SQL_RESET_PARAMS);
        }
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);

        SQLHSTMT hPort = SQL_NULL_HSTMT;
        if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT, g_hDbc, &hPort))) return false;
        const wchar_t* sqlPort =
            L"INSERT INTO dbo.Ports "
            L"(stationId, portId, type, powerKW, status, pricePerKWh, currentSessionId) "
            L"VALUES (?, ?, ?, ?, ?, ?, ?)";
        if (!SQL_SUCCEEDED(SQLPrepareW(hPort, (SQLWCHAR*)sqlPort, SQL_NTS))) {
            g_lastError = extractOdbcError(SQL_HANDLE_STMT, hPort);
            SQLFreeHandle(SQL_HANDLE_STMT, hPort);
            return false;
        }
        for (size_t i = 0; i < stations.size(); ++i) {
            const ChargingStation& st = stations[i];
            const MyVector<ChargingPort>& ports = st.getPorts();
            for (size_t j = 0; j < ports.size(); ++j) {
                const ChargingPort& p = ports[j];
                WParamSlot pStId, pPortId, pSessId;
                pStId.set(st.getStationId());
                pPortId.set(p.getPortId());
                pSessId.set(p.getCurrentSessionId());
                SQLINTEGER pType = (SQLINTEGER)p.getType();
                SQLDOUBLE pwr = (SQLDOUBLE)p.getPowerKW();
                SQLINTEGER status = (SQLINTEGER)p.getStatus();
                SQLDOUBLE price = (SQLDOUBLE)p.getPricePerKWh();

                bindWStr(hPort, 1, pStId, 32);
                bindWStr(hPort, 2, pPortId, 32);
                bindInt(hPort, 3, pType);
                bindDouble(hPort, 4, pwr);
                bindInt(hPort, 5, status);
                bindDouble(hPort, 6, price);
                bindWStr(hPort, 7, pSessId, 64);

                if (!SQL_SUCCEEDED(SQLExecute(hPort))) {
                    g_lastError = extractOdbcError(SQL_HANDLE_STMT, hPort);
                    SQLFreeHandle(SQL_HANDLE_STMT, hPort);
                    return false;
                }
                SQLFreeStmt(hPort, SQL_RESET_PARAMS);
            }
        }
        SQLFreeHandle(SQL_HANDLE_STMT, hPort);
        return true;
    }

    bool insertSwapStations(const MyVector<SwapStation>& swapStations) {
        SQLHSTMT hStmt = SQL_NULL_HSTMT;
        if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT, g_hDbc, &hStmt))) return false;
        const wchar_t* sql =
            L"INSERT INTO dbo.SwapStations "
            L"(stationId, name, address, totalSlots, availableBatteries, swapFee, totalKWh, latitude, longitude) "
            L"VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)";
        if (!SQL_SUCCEEDED(SQLPrepareW(hStmt, (SQLWCHAR*)sql, SQL_NTS))) {
            g_lastError = extractOdbcError(SQL_HANDLE_STMT, hStmt);
            SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
            return false;
        }
        for (size_t i = 0; i < swapStations.size(); ++i) {
            const SwapStation& sw = swapStations[i];
            WParamSlot pId, pName, pAddr;
            pId.set(sw.getStationId());
            pName.set(sw.getName());
            pAddr.set(sw.getAddress());
            SQLINTEGER slots = (SQLINTEGER)sw.getTotalSlots();
            SQLINTEGER avail = (SQLINTEGER)sw.getAvailableBatteries();
            SQLDOUBLE fee = (SQLDOUBLE)sw.getSwapFee();
            SQLDOUBLE totalKWh = (SQLDOUBLE)sw.getTotalKWh();
            SQLDOUBLE lat = (SQLDOUBLE)sw.getLatitude();
            SQLDOUBLE lon = (SQLDOUBLE)sw.getLongitude();

            bindWStr(hStmt, 1, pId, 32);
            bindWStr(hStmt, 2, pName, 128);
            bindWStr(hStmt, 3, pAddr, 256);
            bindInt(hStmt, 4, slots);
            bindInt(hStmt, 5, avail);
            bindDouble(hStmt, 6, fee);
            bindDouble(hStmt, 7, totalKWh);
            bindDouble(hStmt, 8, lat);
            bindDouble(hStmt, 9, lon);

            if (!SQL_SUCCEEDED(SQLExecute(hStmt))) {
                g_lastError = extractOdbcError(SQL_HANDLE_STMT, hStmt);
                SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
                return false;
            }
            SQLFreeStmt(hStmt, SQL_RESET_PARAMS);
        }
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
        return true;
    }

    bool insertSessionsAndInvoices(const MyVector<ChargingSession>& sessions, const MyVector<Invoice>& invoices) {
        SQLHSTMT hSes = SQL_NULL_HSTMT;
        if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT, g_hDbc, &hSes))) return false;
        const wchar_t* sqlSes =
            L"INSERT INTO dbo.Sessions "
            L"(sessionId, customerId, stationId, portId, startTime, endTime, energyKWh, cost, isActive) "
            L"VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)";
        if (!SQL_SUCCEEDED(SQLPrepareW(hSes, (SQLWCHAR*)sqlSes, SQL_NTS))) {
            g_lastError = extractOdbcError(SQL_HANDLE_STMT, hSes);
            SQLFreeHandle(SQL_HANDLE_STMT, hSes);
            return false;
        }
        for (size_t i = 0; i < sessions.size(); ++i) {
            const ChargingSession& s = sessions[i];
            WParamSlot pSesId, pCustId, pStId, pPortId;
            pSesId.set(s.getSessionId());
            pCustId.set(s.getCustomerId());
            pStId.set(s.getStationId());
            pPortId.set(s.getPortId());
            SQLBIGINT startT = (SQLBIGINT)s.getStartTime();
            SQLBIGINT endT = (SQLBIGINT)s.getEndTime();
            SQLDOUBLE energy = (SQLDOUBLE)s.getEnergyKWh();
            SQLDOUBLE cost = (SQLDOUBLE)s.getCost();
            SQLINTEGER active = s.getIsActive() ? 1 : 0;

            bindWStr(hSes, 1, pSesId, 64);
            bindWStr(hSes, 2, pCustId, 32);
            bindWStr(hSes, 3, pStId, 32);
            bindWStr(hSes, 4, pPortId, 32);
            bindBigInt(hSes, 5, startT);
            bindBigInt(hSes, 6, endT);
            bindDouble(hSes, 7, energy);
            bindDouble(hSes, 8, cost);
            bindBit(hSes, 9, active);

            if (!SQL_SUCCEEDED(SQLExecute(hSes))) {
                g_lastError = extractOdbcError(SQL_HANDLE_STMT, hSes);
                SQLFreeHandle(SQL_HANDLE_STMT, hSes);
                return false;
            }
            SQLFreeStmt(hSes, SQL_RESET_PARAMS);
        }
        SQLFreeHandle(SQL_HANDLE_STMT, hSes);

        SQLHSTMT hInv = SQL_NULL_HSTMT;
        if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT, g_hDbc, &hInv))) return false;
        const wchar_t* sqlInv =
            L"INSERT INTO dbo.Invoices (invoiceId, sessionId, customerId, totalAmount, date) "
            L"VALUES (?, ?, ?, ?, ?)";
        if (!SQL_SUCCEEDED(SQLPrepareW(hInv, (SQLWCHAR*)sqlInv, SQL_NTS))) {
            g_lastError = extractOdbcError(SQL_HANDLE_STMT, hInv);
            SQLFreeHandle(SQL_HANDLE_STMT, hInv);
            return false;
        }
        for (size_t i = 0; i < invoices.size(); ++i) {
            const Invoice& inv = invoices[i];
            WParamSlot pInvId, pSesId, pCustId;
            pInvId.set(inv.getInvoiceId());
            pSesId.set(inv.getSessionId());
            pCustId.set(inv.getCustomerId());
            SQLDOUBLE amount = (SQLDOUBLE)inv.getTotalAmount();
            SQLBIGINT date = (SQLBIGINT)inv.getDate();

            bindWStr(hInv, 1, pInvId, 64);
            bindWStr(hInv, 2, pSesId, 64);
            bindWStr(hInv, 3, pCustId, 32);
            bindDouble(hInv, 4, amount);
            bindBigInt(hInv, 5, date);

            if (!SQL_SUCCEEDED(SQLExecute(hInv))) {
                g_lastError = extractOdbcError(SQL_HANDLE_STMT, hInv);
                SQLFreeHandle(SQL_HANDLE_STMT, hInv);
                return false;
            }
            SQLFreeStmt(hInv, SQL_RESET_PARAMS);
        }
        SQLFreeHandle(SQL_HANDLE_STMT, hInv);
        return true;
    }
}

bool Database::initialize() {
    if (g_connected && g_schemaReady) return true;

    DbConfig cfg = loadDbConfig();
    if (!isSafeSqlIdentifier(cfg.database)) {
        cfg.database = "EVC_System";
    }

    const char* defaultDrivers[] = {
        "ODBC Driver 18 for SQL Server",
        "ODBC Driver 17 for SQL Server",
        "SQL Server"
    };

    bool ok = false;
    if (!cfg.driver.empty()) {
        ok = tryConnectWithDriver(cfg, cfg.driver, cfg.database);
        if (!ok && tryConnectWithDriver(cfg, cfg.driver, "master")) {
            wstring createDbSql = L"IF DB_ID(N'" + utf8ToWide(cfg.database) + L"') IS NULL "
                                  L"CREATE DATABASE [" + utf8ToWide(cfg.database) + L"];";
            if (execSqlImmediate(createDbSql)) {
                ok = tryConnectWithDriver(cfg, cfg.driver, cfg.database);
            }
        }
    } else {
        for (size_t i = 0; i < sizeof(defaultDrivers) / sizeof(defaultDrivers[0]); ++i) {
            if (tryConnectWithDriver(cfg, defaultDrivers[i], cfg.database)) {
                ok = true;
                break;
            }
            // Neu DB chua ton tai, thu ket noi master de tao DB
            if (tryConnectWithDriver(cfg, defaultDrivers[i], "master")) {
                wstring createDbSql = L"IF DB_ID(N'" + utf8ToWide(cfg.database) + L"') IS NULL "
                                      L"CREATE DATABASE [" + utf8ToWide(cfg.database) + L"];";
                if (execSqlImmediate(createDbSql) &&
                    tryConnectWithDriver(cfg, defaultDrivers[i], cfg.database)) {
                    ok = true;
                    break;
                }
            }
        }
    }

    if (!ok) {
        cerr << "[SQL Server] Loi ket noi: " << g_lastError << endl;
        return false;
    }

    if (!ensureTables()) {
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

bool Database::isConnected() {
    return g_connected;
}

string Database::getLastError() {
    return g_lastError;
}

bool Database::loadUsers(MyVector<Admin>& admins, MyVector<Customer>& customers) {
    if (!ensureConnected()) return false;

    // 1. Doc bang dbo.Admins
    {
        SQLHSTMT hStmt = SQL_NULL_HSTMT;
        if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT, g_hDbc, &hStmt))) return false;
        const wchar_t* sql = L"SELECT id, username, password FROM dbo.Admins ORDER BY id";
        if (!SQL_SUCCEEDED(SQLExecDirectW(hStmt, (SQLWCHAR*)sql, SQL_NTS))) {
            g_lastError = extractOdbcError(SQL_HANDLE_STMT, hStmt);
            SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
            return false;
        }
        while (SQLFetch(hStmt) == SQL_SUCCESS) {
            string id = getColStr(hStmt, 1);
            string user = getColStr(hStmt, 2);
            string pass = getColStr(hStmt, 3);
            admins.push_back(Admin(id, user, pass));
        }
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
    }

    // 2. Doc bang dbo.Customers
    {
        SQLHSTMT hStmt = SQL_NULL_HSTMT;
        if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT, g_hDbc, &hStmt))) return false;
        const wchar_t* sql =
            L"SELECT id, username, password, name, phone, licensePlate, carModel, "
            L"batteryCapacity, balance, batteryPercent, vehicleType "
            L"FROM dbo.Customers ORDER BY id";
        if (!SQL_SUCCEEDED(SQLExecDirectW(hStmt, (SQLWCHAR*)sql, SQL_NTS))) {
            g_lastError = extractOdbcError(SQL_HANDLE_STMT, hStmt);
            SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
            return false;
        }
        while (SQLFetch(hStmt) == SQL_SUCCESS) {
            string id = getColStr(hStmt, 1);
            string user = getColStr(hStmt, 2);
            string pass = getColStr(hStmt, 3);
            string name = getColStr(hStmt, 4);
            string phone = getColStr(hStmt, 5);
            string plate = getColStr(hStmt, 6);
            string model = getColStr(hStmt, 7);
            float cap = getColFloat(hStmt, 8);
            float bal = getColFloat(hStmt, 9);
            float batPct = getColFloat(hStmt, 10);
            int vtInt = getColInt(hStmt, 11);
            VehicleType vType = (vtInt == 1) ? VEHICLE_MOTORBIKE : VEHICLE_CAR;
            customers.push_back(Customer(id, user, pass, name, phone, plate, model, cap, bal, batPct, vType));
        }
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
    }

    return true;
}

bool Database::saveUsers(const MyVector<Admin>& admins, const MyVector<Customer>& customers) {
    if (!ensureConnected()) return false;
    if (!beginTx()) return false;

    // Xoa Admins va cac Customers khong con rang buoc lich su giao dich; dong bo bang MERGE de khong vi pham FK
    if (!execSqlImmediate(L"DELETE FROM dbo.Admins;") ||
        !execSqlImmediate(
            L"DELETE FROM dbo.Customers WHERE id NOT IN ("
            L"SELECT customerId FROM dbo.Sessions UNION SELECT customerId FROM dbo.Invoices);")) {
        endTx(false);
        return false;
    }

    if (!insertAdmins(admins) || !upsertCustomers(customers, false)) {
        endTx(false);
        return false;
    }

    endTx(true);
    return true;
}

bool Database::loadStations(MyVector<ChargingStation>& stations, MyVector<SwapStation>& swapStations) {
    if (!ensureConnected()) return false;

    MyHashMap<size_t> stIndex;

    // 1. Doc bang dbo.Stations
    {
        SQLHSTMT hStmt = SQL_NULL_HSTMT;
        if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT, g_hDbc, &hStmt))) return false;
        const wchar_t* sql = L"SELECT stationId, name, address, totalKWh, latitude, longitude FROM dbo.Stations ORDER BY stationId";
        if (!SQL_SUCCEEDED(SQLExecDirectW(hStmt, (SQLWCHAR*)sql, SQL_NTS))) {
            g_lastError = extractOdbcError(SQL_HANDLE_STMT, hStmt);
            SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
            return false;
        }
        while (SQLFetch(hStmt) == SQL_SUCCESS) {
            string id = getColStr(hStmt, 1);
            string name = getColStr(hStmt, 2);
            string addr = getColStr(hStmt, 3);
            float totalKWh = getColFloat(hStmt, 4);
            double lat = getColDouble(hStmt, 5);
            double lon = getColDouble(hStmt, 6);
            stations.push_back(ChargingStation(id, name, addr, totalKWh, lat, lon));
            stIndex.put(id, stations.size() - 1);
        }
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
    }

    // 2. Doc bang dbo.Ports
    {
        SQLHSTMT hStmt = SQL_NULL_HSTMT;
        if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT, g_hDbc, &hStmt))) return false;
        const wchar_t* sql =
            L"SELECT stationId, portId, type, powerKW, status, pricePerKWh, currentSessionId "
            L"FROM dbo.Ports ORDER BY stationId, portId";
        if (!SQL_SUCCEEDED(SQLExecDirectW(hStmt, (SQLWCHAR*)sql, SQL_NTS))) {
            g_lastError = extractOdbcError(SQL_HANDLE_STMT, hStmt);
            SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
            return false;
        }
        while (SQLFetch(hStmt) == SQL_SUCCESS) {
            string stId = getColStr(hStmt, 1);
            string pId = getColStr(hStmt, 2);
            int pType = getColInt(hStmt, 3);
            float pwr = getColFloat(hStmt, 4);
            int pStatus = getColInt(hStmt, 5);
            float price = getColFloat(hStmt, 6);
            string sessId = getColStr(hStmt, 7);

            size_t idx = 0;
            if (stIndex.get(stId, idx) && idx < stations.size()) {
                stations[idx].addPort(ChargingPort(
                    pId, (PortType)pType, pwr, price, (PortStatus)pStatus, sessId
                ));
            }
        }
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
    }

    // 3. Doc bang dbo.SwapStations
    {
        SQLHSTMT hStmt = SQL_NULL_HSTMT;
        if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT, g_hDbc, &hStmt))) return false;
        const wchar_t* sql =
            L"SELECT stationId, name, address, totalSlots, availableBatteries, swapFee, totalKWh, latitude, longitude "
            L"FROM dbo.SwapStations ORDER BY stationId";
        if (!SQL_SUCCEEDED(SQLExecDirectW(hStmt, (SQLWCHAR*)sql, SQL_NTS))) {
            g_lastError = extractOdbcError(SQL_HANDLE_STMT, hStmt);
            SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
            return false;
        }
        while (SQLFetch(hStmt) == SQL_SUCCESS) {
            string id = getColStr(hStmt, 1);
            string name = getColStr(hStmt, 2);
            string addr = getColStr(hStmt, 3);
            int slots = getColInt(hStmt, 4);
            int avail = getColInt(hStmt, 5);
            float fee = getColFloat(hStmt, 6);
            float totalKWh = getColFloat(hStmt, 7);
            double lat = getColDouble(hStmt, 8);
            double lon = getColDouble(hStmt, 9);
            swapStations.push_back(SwapStation(id, name, addr, slots, avail, fee, totalKWh, lat, lon));
        }
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
    }

    return true;
}

bool Database::saveStations(const MyVector<ChargingStation>& stations, const MyVector<SwapStation>& swapStations) {
    if (!ensureConnected()) return false;
    if (!beginTx()) return false;

    if (!execSqlImmediate(L"DELETE FROM dbo.Ports;") ||
        !execSqlImmediate(L"DELETE FROM dbo.Stations;") ||
        !execSqlImmediate(L"DELETE FROM dbo.SwapStations;")) {
        endTx(false);
        return false;
    }

    if (!insertStationsAndPorts(stations) || !insertSwapStations(swapStations)) {
        endTx(false);
        return false;
    }

    endTx(true);
    return true;
}

bool Database::loadSessionsAndInvoices(MyVector<ChargingSession>& sessions, MyVector<Invoice>& invoices) {
    if (!ensureConnected()) return false;

    // 1. Doc bang dbo.Sessions
    {
        SQLHSTMT hStmt = SQL_NULL_HSTMT;
        if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT, g_hDbc, &hStmt))) return false;
        const wchar_t* sql =
            L"SELECT sessionId, customerId, stationId, portId, startTime, endTime, energyKWh, cost, isActive "
            L"FROM dbo.Sessions ORDER BY startTime";
        if (!SQL_SUCCEEDED(SQLExecDirectW(hStmt, (SQLWCHAR*)sql, SQL_NTS))) {
            g_lastError = extractOdbcError(SQL_HANDLE_STMT, hStmt);
            SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
            return false;
        }
        while (SQLFetch(hStmt) == SQL_SUCCESS) {
            string sesId = getColStr(hStmt, 1);
            string custId = getColStr(hStmt, 2);
            string stId = getColStr(hStmt, 3);
            string portId = getColStr(hStmt, 4);
            long long startT = getColBigInt(hStmt, 5);
            long long endT = getColBigInt(hStmt, 6);
            float energy = getColFloat(hStmt, 7);
            float cost = getColFloat(hStmt, 8);
            int active = getColInt(hStmt, 9);

            ChargingSession ses(sesId, custId, stId, portId, startT);
            ses.setEndTime(endT);
            ses.setEnergyKWh(energy);
            ses.setCost(cost);
            ses.setIsActive(active != 0);
            sessions.push_back(ses);
        }
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
    }

    // 2. Doc bang dbo.Invoices
    {
        SQLHSTMT hStmt = SQL_NULL_HSTMT;
        if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT, g_hDbc, &hStmt))) return false;
        const wchar_t* sql =
            L"SELECT invoiceId, sessionId, customerId, totalAmount, date "
            L"FROM dbo.Invoices ORDER BY date";
        if (!SQL_SUCCEEDED(SQLExecDirectW(hStmt, (SQLWCHAR*)sql, SQL_NTS))) {
            g_lastError = extractOdbcError(SQL_HANDLE_STMT, hStmt);
            SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
            return false;
        }
        while (SQLFetch(hStmt) == SQL_SUCCESS) {
            string invId = getColStr(hStmt, 1);
            string sesId = getColStr(hStmt, 2);
            string custId = getColStr(hStmt, 3);
            float amount = getColFloat(hStmt, 4);
            long long date = getColBigInt(hStmt, 5);
            invoices.push_back(Invoice(invId, sesId, custId, amount, date));
        }
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
    }

    return true;
}

bool Database::saveSessionsAndInvoices(const MyVector<ChargingSession>& sessions, const MyVector<Invoice>& invoices) {
    if (!ensureConnected()) return false;
    if (!beginTx()) return false;

    // Xoa bang con Invoices truoc Sessions de dam bao rang buoc FK_Invoices_Sessions
    if (!execSqlImmediate(L"DELETE FROM dbo.Invoices;") ||
        !execSqlImmediate(L"DELETE FROM dbo.Sessions;")) {
        endTx(false);
        return false;
    }

    if (!insertSessionsAndInvoices(sessions, invoices)) {
        endTx(false);
        return false;
    }

    endTx(true);
    return true;
}

bool Database::saveAll(const MyVector<Admin>& admins,
                       const MyVector<Customer>& customers,
                       const MyVector<ChargingStation>& stations,
                       const MyVector<SwapStation>& swapStations,
                       const MyVector<ChargingSession>& sessions,
                       const MyVector<Invoice>& invoices) {
    if (!ensureConnected()) return false;
    if (!beginTx()) return false;

    // Xoa theo thu tu bang con -> bang cha de tuan thu toan ven khoa ngoai
    if (!execSqlImmediate(L"DELETE FROM dbo.Invoices;") ||
        !execSqlImmediate(L"DELETE FROM dbo.Sessions;") ||
        !execSqlImmediate(L"DELETE FROM dbo.Ports;") ||
        !execSqlImmediate(L"DELETE FROM dbo.Stations;") ||
        !execSqlImmediate(L"DELETE FROM dbo.SwapStations;") ||
        !execSqlImmediate(L"DELETE FROM dbo.Customers;") ||
        !execSqlImmediate(L"DELETE FROM dbo.Admins;")) {
        endTx(false);
        return false;
    }

    // Chen theo thu tu bang cha -> bang con
    if (!insertAdmins(admins) ||
        !upsertCustomers(customers, true) ||
        !insertStationsAndPorts(stations) ||
        !insertSwapStations(swapStations) ||
        !insertSessionsAndInvoices(sessions, invoices)) {
        endTx(false);
        return false;
    }

    endTx(true);
    return true;
}
