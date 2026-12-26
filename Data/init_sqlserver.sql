-- =====================================================================
-- SQL SERVER DATABASE SCHEMA, CONSTRAINTS & INITIAL DATA FOR EVC_System
-- Run with: sqlcmd -S ".\SQLEXPRESS" -E -C -f 65001 -i Data\init_sqlserver.sql
-- =====================================================================

IF DB_ID(N'EVC_System') IS NULL
BEGIN
    CREATE DATABASE [EVC_System];
END
GO

USE [EVC_System];
GO

-- 1. Bang Admins
IF OBJECT_ID(N'dbo.Admins', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.Admins (
        id       NVARCHAR(32)  NOT NULL,
        username NVARCHAR(64)  NOT NULL,
        password NVARCHAR(128) NOT NULL,
        CONSTRAINT PK_Admins PRIMARY KEY (id),
        CONSTRAINT UQ_Admins_Username UNIQUE (username),
        CONSTRAINT CK_Admins_Id_NotEmpty CHECK (LEN(LTRIM(RTRIM(id))) > 0),
        CONSTRAINT CK_Admins_Username_NotEmpty CHECK (LEN(LTRIM(RTRIM(username))) > 0),
        CONSTRAINT CK_Admins_Password_NotEmpty CHECK (LEN(password) > 0)
    );
END
GO

-- 2. Bang Customers
IF OBJECT_ID(N'dbo.Customers', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.Customers (
        id              NVARCHAR(32)  NOT NULL,
        username        NVARCHAR(64)  NOT NULL,
        password        NVARCHAR(128) NOT NULL,
        name            NVARCHAR(128) NOT NULL,
        phone           NVARCHAR(32)  NOT NULL,
        licensePlate    NVARCHAR(32)  NOT NULL,
        carModel        NVARCHAR(128) NOT NULL,
        batteryCapacity FLOAT         NOT NULL CONSTRAINT DF_Customers_BatteryCapacity DEFAULT (75.0),
        balance         FLOAT         NOT NULL CONSTRAINT DF_Customers_Balance DEFAULT (0.0),
        batteryPercent  FLOAT         NOT NULL CONSTRAINT DF_Customers_BatteryPercent DEFAULT (30.0),
        vehicleType     INT           NOT NULL CONSTRAINT DF_Customers_VehicleType DEFAULT (0),
        CONSTRAINT PK_Customers PRIMARY KEY (id),
        CONSTRAINT UQ_Customers_Username UNIQUE (username),
        CONSTRAINT CK_Customers_Id_NotEmpty CHECK (LEN(LTRIM(RTRIM(id))) > 0),
        CONSTRAINT CK_Customers_Username_NotEmpty CHECK (LEN(LTRIM(RTRIM(username))) > 0),
        CONSTRAINT CK_Customers_Password_NotEmpty CHECK (LEN(password) > 0),
        CONSTRAINT CK_Customers_Name_NotEmpty CHECK (LEN(LTRIM(RTRIM(name))) > 0),
        CONSTRAINT CK_Customers_BatteryCapacity CHECK (batteryCapacity > 0),
        CONSTRAINT CK_Customers_Balance CHECK (balance >= 0),
        CONSTRAINT CK_Customers_BatteryPercent CHECK (batteryPercent >= 0 AND batteryPercent <= 100),
        CONSTRAINT CK_Customers_VehicleType CHECK (vehicleType IN (0, 1))
    );
END
GO

-- 3. Bang Stations (Tram sac dien)
IF OBJECT_ID(N'dbo.Stations', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.Stations (
        stationId NVARCHAR(32)  NOT NULL,
        name      NVARCHAR(128) NOT NULL,
        address   NVARCHAR(256) NOT NULL,
        totalKWh  FLOAT         NOT NULL CONSTRAINT DF_Stations_TotalKWh DEFAULT (0.0),
        latitude  FLOAT         NOT NULL CONSTRAINT DF_Stations_Latitude DEFAULT (0.0),
        longitude FLOAT         NOT NULL CONSTRAINT DF_Stations_Longitude DEFAULT (0.0),
        CONSTRAINT PK_Stations PRIMARY KEY (stationId),
        CONSTRAINT CK_Stations_Id_NotEmpty CHECK (LEN(LTRIM(RTRIM(stationId))) > 0),
        CONSTRAINT CK_Stations_Name_NotEmpty CHECK (LEN(LTRIM(RTRIM(name))) > 0),
        CONSTRAINT CK_Stations_TotalKWh CHECK (totalKWh >= 0)
    );
END
GO

-- 4. Bang Ports (Cong sac thuoc tram sac dien)
IF OBJECT_ID(N'dbo.Ports', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.Ports (
        stationId        NVARCHAR(32) NOT NULL,
        portId           NVARCHAR(32) NOT NULL,
        type             INT          NOT NULL,
        powerKW          FLOAT        NOT NULL,
        status           INT          NOT NULL CONSTRAINT DF_Ports_Status DEFAULT (0),
        pricePerKWh      FLOAT        NOT NULL,
        currentSessionId NVARCHAR(64) NOT NULL CONSTRAINT DF_Ports_CurrentSessionId DEFAULT (N''),
        CONSTRAINT PK_Ports PRIMARY KEY (stationId, portId),
        CONSTRAINT FK_Ports_Stations FOREIGN KEY (stationId)
            REFERENCES dbo.Stations(stationId) ON DELETE CASCADE ON UPDATE CASCADE,
        CONSTRAINT CK_Ports_PortId_NotEmpty CHECK (LEN(LTRIM(RTRIM(portId))) > 0),
        CONSTRAINT CK_Ports_Type CHECK (type IN (0, 1, 2)),
        CONSTRAINT CK_Ports_PowerKW CHECK (powerKW > 0),
        CONSTRAINT CK_Ports_Status CHECK (status IN (0, 1, 2)),
        CONSTRAINT CK_Ports_PricePerKWh CHECK (pricePerKWh >= 0),
        CONSTRAINT CK_Ports_OccupiedSession CHECK (status <> 1 OR LEN(LTRIM(RTRIM(currentSessionId))) > 0)
    );
END
GO

-- 5. Bang SwapStations (Tu doi pin xe may)
IF OBJECT_ID(N'dbo.SwapStations', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.SwapStations (
        stationId          NVARCHAR(32)  NOT NULL,
        name               NVARCHAR(128) NOT NULL,
        address            NVARCHAR(256) NOT NULL,
        totalSlots         INT           NOT NULL,
        availableBatteries INT           NOT NULL,
        swapFee            FLOAT         NOT NULL,
        totalKWh           FLOAT         NOT NULL CONSTRAINT DF_SwapStations_TotalKWh DEFAULT (0.0),
        latitude           FLOAT         NOT NULL CONSTRAINT DF_SwapStations_Latitude DEFAULT (0.0),
        longitude          FLOAT         NOT NULL CONSTRAINT DF_SwapStations_Longitude DEFAULT (0.0),
        CONSTRAINT PK_SwapStations PRIMARY KEY (stationId),
        CONSTRAINT CK_SwapStations_Id_NotEmpty CHECK (LEN(LTRIM(RTRIM(stationId))) > 0),
        CONSTRAINT CK_SwapStations_Name_NotEmpty CHECK (LEN(LTRIM(RTRIM(name))) > 0),
        CONSTRAINT CK_SwapStations_TotalSlots CHECK (totalSlots > 0),
        CONSTRAINT CK_SwapStations_AvailableBatteries CHECK (availableBatteries >= 0 AND availableBatteries <= totalSlots),
        CONSTRAINT CK_SwapStations_SwapFee CHECK (swapFee > 0),
        CONSTRAINT CK_SwapStations_TotalKWh CHECK (totalKWh >= 0)
    );
END
GO

-- 6. Bang Sessions (Phien sac / doi pin)
IF OBJECT_ID(N'dbo.Sessions', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.Sessions (
        sessionId  NVARCHAR(64) NOT NULL,
        customerId NVARCHAR(32) NOT NULL,
        stationId  NVARCHAR(32) NOT NULL,
        portId     NVARCHAR(32) NOT NULL,
        startTime  BIGINT       NOT NULL,
        endTime    BIGINT       NOT NULL CONSTRAINT DF_Sessions_EndTime DEFAULT (0),
        energyKWh  FLOAT        NOT NULL CONSTRAINT DF_Sessions_EnergyKWh DEFAULT (0.0),
        cost       FLOAT        NOT NULL CONSTRAINT DF_Sessions_Cost DEFAULT (0.0),
        isActive   BIT          NOT NULL CONSTRAINT DF_Sessions_IsActive DEFAULT (1),
        CONSTRAINT PK_Sessions PRIMARY KEY (sessionId),
        CONSTRAINT FK_Sessions_Customers FOREIGN KEY (customerId)
            REFERENCES dbo.Customers(id) ON DELETE CASCADE ON UPDATE CASCADE,
        CONSTRAINT CK_Sessions_Id_NotEmpty CHECK (LEN(LTRIM(RTRIM(sessionId))) > 0),
        CONSTRAINT CK_Sessions_StationId_NotEmpty CHECK (LEN(LTRIM(RTRIM(stationId))) > 0),
        CONSTRAINT CK_Sessions_PortId_NotEmpty CHECK (LEN(LTRIM(RTRIM(portId))) > 0),
        CONSTRAINT CK_Sessions_StartTime CHECK (startTime > 0),
        CONSTRAINT CK_Sessions_EndTime CHECK ((isActive = 1 AND endTime = 0) OR (isActive = 0 AND endTime >= startTime)),
        CONSTRAINT CK_Sessions_EnergyKWh CHECK (energyKWh >= 0),
        CONSTRAINT CK_Sessions_Cost CHECK (cost >= 0)
    );
END
GO

-- 7. Bang Invoices (Hoa don thanh toan)
IF OBJECT_ID(N'dbo.Invoices', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.Invoices (
        invoiceId   NVARCHAR(64) NOT NULL,
        sessionId   NVARCHAR(64) NOT NULL,
        customerId  NVARCHAR(32) NOT NULL,
        totalAmount FLOAT        NOT NULL,
        date        BIGINT       NOT NULL,
        CONSTRAINT PK_Invoices PRIMARY KEY (invoiceId),
        CONSTRAINT UQ_Invoices_SessionId UNIQUE (sessionId),
        CONSTRAINT FK_Invoices_Sessions FOREIGN KEY (sessionId)
            REFERENCES dbo.Sessions(sessionId) ON DELETE CASCADE ON UPDATE CASCADE,
        CONSTRAINT FK_Invoices_Customers FOREIGN KEY (customerId)
            REFERENCES dbo.Customers(id),
        CONSTRAINT CK_Invoices_Id_NotEmpty CHECK (LEN(LTRIM(RTRIM(invoiceId))) > 0),
        CONSTRAINT CK_Invoices_TotalAmount CHECK (totalAmount >= 0),
        CONSTRAINT CK_Invoices_Date CHECK (date > 0)
    );
END
GO

-- =====================================================================
-- NAP DU LIEU MAU BAN DAU (CHI CHEN NEU BANG DANG TRONG)
-- =====================================================================

IF NOT EXISTS (SELECT 1 FROM dbo.Admins)
BEGIN
    INSERT INTO dbo.Admins (id, username, password) VALUES
    (N'A01', N'admin', N'admin123'),
    (N'A02', N'a',     N'a');
END
GO

IF NOT EXISTS (SELECT 1 FROM dbo.Customers)
BEGIN
    INSERT INTO dbo.Customers (id, username, password, name, phone, licensePlate, carModel, batteryCapacity, balance, batteryPercent, vehicleType) VALUES
    (N'C01', N'khach1', N'123', N'Nguyen Van A',   N'0901234567', N'43A-12345',  N'VinFast VF8',      82.0, 6518734, 30.0,  0),
    (N'C02', N'khach2', N'123', N'Tran Thi Binh',  N'0912345678', N'43A-56789',  N'VinFast VF5 Plus', 37.2, 1500000, 45.0,  0),
    (N'C03', N'xemay1', N'123', N'Le Minh Tuan',   N'0987654321', N'43K1-88999', N'VinFast Evo200',   3.5,  500000,  20.0,  1),
    (N'C04', N'xemay2', N'123', N'Pham Hoang Nam', N'0935112233', N'43D1-66778', N'Honda EM1 e',      1.5,  350000,  15.0,  1),
    (N'C05', N'k',      N'k',   N'Pham Hoang Nam', N'0935112233', N'43D1-66778', N'Honda EM1 e',      1.5,  3845538, 100.0, 1);
END
GO

IF NOT EXISTS (SELECT 1 FROM dbo.Stations)
BEGIN
    INSERT INTO dbo.Stations (stationId, name, address, totalKWh, latitude, longitude) VALUES
    (N'ST01', N'Trạm sạc ĐH Bách Khoa',     N'54 Nguyễn Lương Bằng, Liên Chiểu, Đà Nẵng',         34.65, 16.075016, 108.152724),
    (N'ST02', N'Trạm sạc Cầu Rồng (APEC)',  N'Đường 2 Tháng 9, Công viên APEC, Hải Châu, Đà Nẵng', 18.50, 16.058753, 108.223512),
    (N'ST03', N'Trạm sạc Vincom Plaza',     N'910A Ngô Quyền, Sơn Trà, Đà Nẵng',                   0.00, 16.071360, 108.230259),
    (N'ST04', N'Trạm sạc Sân bay Đà Nẵng',  N'Đường Duy Tân, Hải Châu, Đà Nẵng',                   0.00, 16.055420, 108.202380),
    (N'ST05', N'Trạm sạc Biển Mỹ Khê',      N'Công viên Biển Đông, Võ Nguyên Giáp, Sơn Trà',       0.00, 16.068351, 108.245934),
    (N'ST06', N'Trạm sạc Lotte Mart',       N'6 Nại Nam, Hòa Cường Bắc, Hải Châu, Đà Nẵng',        0.00, 16.034935, 108.229229),
    (N'ST07', N'Trạm sạc KCN Hòa Khánh',    N'Đường số 2, KCN Hòa Khánh, Liên Chiểu, Đà Nẵng',     0.00, 16.082950, 108.134621),
    (N'ST08', N'Trạm sạc FPT Complex',      N'Nam Kỳ Khởi Nghĩa, Ngũ Hành Sơn, Đà Nẵng',           0.00, 15.979590, 108.262048);
END
GO

IF NOT EXISTS (SELECT 1 FROM dbo.Ports)
BEGIN
    INSERT INTO dbo.Ports (stationId, portId, type, powerKW, status, pricePerKWh, currentSessionId) VALUES
    (N'ST01', N'P01', 0, 22.0,  0, 3500, N''),
    (N'ST01', N'P02', 1, 60.0,  0, 4200, N''),
    (N'ST01', N'P03', 2, 150.0, 0, 5000, N''),
    (N'ST02', N'P01', 0, 22.0,  0, 3500, N''),
    (N'ST02', N'P02', 1, 60.0,  0, 4200, N''),
    (N'ST03', N'P01', 0, 22.0,  0, 3500, N''),
    (N'ST03', N'P02', 1, 60.0,  0, 4200, N''),
    (N'ST03', N'P03', 2, 150.0, 0, 5000, N''),
    (N'ST04', N'P01', 1, 60.0,  0, 4200, N''),
    (N'ST04', N'P02', 2, 150.0, 0, 5000, N''),
    (N'ST05', N'P01', 0, 22.0,  0, 3500, N''),
    (N'ST05', N'P02', 1, 60.0,  0, 4200, N''),
    (N'ST06', N'P01', 0, 22.0,  0, 3500, N''),
    (N'ST06', N'P02', 1, 60.0,  0, 4200, N''),
    (N'ST07', N'P01', 0, 22.0,  0, 3500, N''),
    (N'ST07', N'P02', 1, 60.0,  0, 4200, N''),
    (N'ST08', N'P01', 1, 60.0,  0, 4200, N''),
    (N'ST08', N'P02', 2, 150.0, 0, 5000, N'');
END
GO

IF NOT EXISTS (SELECT 1 FROM dbo.SwapStations)
BEGIN
    INSERT INTO dbo.SwapStations (stationId, name, address, totalSlots, availableBatteries, swapFee, totalKWh, latitude, longitude) VALUES
    (N'SW01', N'Tủ Đổi Pin Bách Khoa', N'54 Nguyễn Lương Bằng, Liên Chiểu, Đà Nẵng', 12, 12, 25000, 0.00, 16.074620, 108.153450),
    (N'SW02', N'Tủ Đổi Pin Cầu Rồng',  N'Đường 2 Tháng 9, Công viên APEC, Hải Châu, Đà Nẵng', 10, 7, 25000, 0.00, 16.059450, 108.223250);
END
GO

IF NOT EXISTS (SELECT 1 FROM dbo.Sessions)
BEGIN
    INSERT INTO dbo.Sessions (sessionId, customerId, stationId, portId, startTime, endTime, energyKWh, cost, isActive) VALUES
    (N'SES_1792830300', N'C01', N'ST01', N'P01', 1792830300, 1792830315, 5.50,  19250, 0),
    (N'SES_1793362182', N'C01', N'ST01', N'P01', 1793362182, 1793362188, 2.20,  7700,  0),
    (N'SES_1793363791', N'C02', N'ST01', N'P01', 1793363791, 1793363797, 2.20,  7700,  0),
    (N'SES_1793365871', N'C02', N'ST01', N'P01', 1793365871, 1793365877, 2.20,  7700,  0),
    (N'SES_1793368938', N'C02', N'ST01', N'P01', 1793368938, 1793368941, 1.10,  3850,  0),
    (N'SES_1793412585', N'C02', N'ST01', N'P01', 1793412585, 1793412640, 20.17, 70583, 0),
    (N'SES_1795775374', N'C05', N'ST01', N'P01', 1795775374, 1795775378, 1.27,  4462,  0);
END
GO

IF NOT EXISTS (SELECT 1 FROM dbo.Invoices)
BEGIN
    INSERT INTO dbo.Invoices (invoiceId, sessionId, customerId, totalAmount, date) VALUES
    (N'INV_1792830315', N'SES_1792830300', N'C01', 19250, 1792830315),
    (N'INV_1793362188', N'SES_1793362182', N'C01', 7700,  1793362188),
    (N'INV_1793363797', N'SES_1793363791', N'C02', 7700,  1793363797),
    (N'INV_1793365877', N'SES_1793365871', N'C02', 7700,  1793365877),
    (N'INV_1793368941', N'SES_1793368938', N'C02', 3850,  1793368941),
    (N'INV_1793412640', N'SES_1793412585', N'C02', 70583, 1793412640),
    (N'INV_1795775378', N'SES_1795775374', N'C05', 4462,  1795775378);
END
GO
