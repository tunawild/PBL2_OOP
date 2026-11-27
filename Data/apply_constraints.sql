-- =====================================================================
-- SCRIPT BO SUNG DAY DU RANG BUOC CHO CSDL EVC_System HIEN CO (IDEMPOTENT)
-- Giu nguyen toan bo du lieu va sysdiagrams dang co.
-- =====================================================================

USE [EVC_System];
GO

-- Chuan hoa ten PK / UQ / DF tu sinh thanh ten ro rang (neu dang la ten tu sinh)
DECLARE @sql NVARCHAR(MAX) = N'';

-- Doi ten PK auto-generated
IF EXISTS (SELECT 1 FROM sys.key_constraints WHERE parent_object_id = OBJECT_ID(N'dbo.Admins') AND type = 'PK' AND name <> N'PK_Admins')
BEGIN
    SELECT @sql = N'EXEC sp_rename N''dbo.' + name + N''', N''PK_Admins'', N''OBJECT'';'
    FROM sys.key_constraints WHERE parent_object_id = OBJECT_ID(N'dbo.Admins') AND type = 'PK';
    EXEC sp_executesql @sql;
END
IF EXISTS (SELECT 1 FROM sys.key_constraints WHERE parent_object_id = OBJECT_ID(N'dbo.Customers') AND type = 'PK' AND name <> N'PK_Customers')
BEGIN
    SELECT @sql = N'EXEC sp_rename N''dbo.' + name + N''', N''PK_Customers'', N''OBJECT'';'
    FROM sys.key_constraints WHERE parent_object_id = OBJECT_ID(N'dbo.Customers') AND type = 'PK';
    EXEC sp_executesql @sql;
END
IF EXISTS (SELECT 1 FROM sys.key_constraints WHERE parent_object_id = OBJECT_ID(N'dbo.Stations') AND type = 'PK' AND name <> N'PK_Stations')
BEGIN
    SELECT @sql = N'EXEC sp_rename N''dbo.' + name + N''', N''PK_Stations'', N''OBJECT'';'
    FROM sys.key_constraints WHERE parent_object_id = OBJECT_ID(N'dbo.Stations') AND type = 'PK';
    EXEC sp_executesql @sql;
END
IF EXISTS (SELECT 1 FROM sys.key_constraints WHERE parent_object_id = OBJECT_ID(N'dbo.SwapStations') AND type = 'PK' AND name <> N'PK_SwapStations')
BEGIN
    SELECT @sql = N'EXEC sp_rename N''dbo.' + name + N''', N''PK_SwapStations'', N''OBJECT'';'
    FROM sys.key_constraints WHERE parent_object_id = OBJECT_ID(N'dbo.SwapStations') AND type = 'PK';
    EXEC sp_executesql @sql;
END
IF EXISTS (SELECT 1 FROM sys.key_constraints WHERE parent_object_id = OBJECT_ID(N'dbo.Sessions') AND type = 'PK' AND name <> N'PK_Sessions')
BEGIN
    SELECT @sql = N'EXEC sp_rename N''dbo.' + name + N''', N''PK_Sessions'', N''OBJECT'';'
    FROM sys.key_constraints WHERE parent_object_id = OBJECT_ID(N'dbo.Sessions') AND type = 'PK';
    EXEC sp_executesql @sql;
END
IF EXISTS (SELECT 1 FROM sys.key_constraints WHERE parent_object_id = OBJECT_ID(N'dbo.Invoices') AND type = 'PK' AND name <> N'PK_Invoices')
BEGIN
    SELECT @sql = N'EXEC sp_rename N''dbo.' + name + N''', N''PK_Invoices'', N''OBJECT'';'
    FROM sys.key_constraints WHERE parent_object_id = OBJECT_ID(N'dbo.Invoices') AND type = 'PK';
    EXEC sp_executesql @sql;
END

-- Doi ten UQ auto-generated
IF EXISTS (SELECT 1 FROM sys.key_constraints WHERE parent_object_id = OBJECT_ID(N'dbo.Admins') AND type = 'UQ' AND name <> N'UQ_Admins_Username')
BEGIN
    SELECT @sql = N'EXEC sp_rename N''dbo.' + name + N''', N''UQ_Admins_Username'', N''OBJECT'';'
    FROM sys.key_constraints WHERE parent_object_id = OBJECT_ID(N'dbo.Admins') AND type = 'UQ';
    EXEC sp_executesql @sql;
END
IF EXISTS (SELECT 1 FROM sys.key_constraints WHERE parent_object_id = OBJECT_ID(N'dbo.Customers') AND type = 'UQ' AND name <> N'UQ_Customers_Username')
BEGIN
    SELECT @sql = N'EXEC sp_rename N''dbo.' + name + N''', N''UQ_Customers_Username'', N''OBJECT'';'
    FROM sys.key_constraints WHERE parent_object_id = OBJECT_ID(N'dbo.Customers') AND type = 'UQ';
    EXEC sp_executesql @sql;
END

-- Doi ten DF auto-generated
IF EXISTS (SELECT 1 FROM sys.default_constraints WHERE parent_object_id = OBJECT_ID(N'dbo.Stations') AND name <> N'DF_Stations_TotalKWh')
BEGIN
    SELECT @sql = N'EXEC sp_rename N''dbo.' + name + N''', N''DF_Stations_TotalKWh'', N''OBJECT'';'
    FROM sys.default_constraints WHERE parent_object_id = OBJECT_ID(N'dbo.Stations');
    EXEC sp_executesql @sql;
END
IF EXISTS (SELECT 1 FROM sys.default_constraints WHERE parent_object_id = OBJECT_ID(N'dbo.Ports') AND name <> N'DF_Ports_CurrentSessionId')
BEGIN
    SELECT @sql = N'EXEC sp_rename N''dbo.' + name + N''', N''DF_Ports_CurrentSessionId'', N''OBJECT'';'
    FROM sys.default_constraints WHERE parent_object_id = OBJECT_ID(N'dbo.Ports') AND parent_column_id = COLUMNPROPERTY(OBJECT_ID(N'dbo.Ports'), 'currentSessionId', 'ColumnId');
    EXEC sp_executesql @sql;
END
IF EXISTS (SELECT 1 FROM sys.default_constraints WHERE parent_object_id = OBJECT_ID(N'dbo.SwapStations') AND name <> N'DF_SwapStations_TotalKWh')
BEGIN
    SELECT @sql = N'EXEC sp_rename N''dbo.' + name + N''', N''DF_SwapStations_TotalKWh'', N''OBJECT'';'
    FROM sys.default_constraints WHERE parent_object_id = OBJECT_ID(N'dbo.SwapStations');
    EXEC sp_executesql @sql;
END
GO

-- Cap nhat FK_Ports_Stations de ho tro ON DELETE CASCADE ON UPDATE CASCADE
IF OBJECT_ID(N'dbo.FK_Ports_Stations', N'F') IS NOT NULL
BEGIN
    ALTER TABLE dbo.Ports DROP CONSTRAINT FK_Ports_Stations;
END
ALTER TABLE dbo.Ports
    ADD CONSTRAINT FK_Ports_Stations FOREIGN KEY (stationId)
        REFERENCES dbo.Stations(stationId) ON DELETE CASCADE ON UPDATE CASCADE;
GO

-- Bo sung cac DEFAULT CONSTRAINTS con thieu
IF OBJECT_ID(N'dbo.DF_Customers_BatteryCapacity', N'D') IS NULL
    ALTER TABLE dbo.Customers ADD CONSTRAINT DF_Customers_BatteryCapacity DEFAULT (75.0) FOR batteryCapacity;
IF OBJECT_ID(N'dbo.DF_Customers_Balance', N'D') IS NULL
    ALTER TABLE dbo.Customers ADD CONSTRAINT DF_Customers_Balance DEFAULT (0.0) FOR balance;
IF OBJECT_ID(N'dbo.DF_Customers_BatteryPercent', N'D') IS NULL
    ALTER TABLE dbo.Customers ADD CONSTRAINT DF_Customers_BatteryPercent DEFAULT (30.0) FOR batteryPercent;
IF OBJECT_ID(N'dbo.DF_Customers_VehicleType', N'D') IS NULL
    ALTER TABLE dbo.Customers ADD CONSTRAINT DF_Customers_VehicleType DEFAULT (0) FOR vehicleType;
IF OBJECT_ID(N'dbo.DF_Ports_Status', N'D') IS NULL
    ALTER TABLE dbo.Ports ADD CONSTRAINT DF_Ports_Status DEFAULT (0) FOR status;
IF OBJECT_ID(N'dbo.DF_Sessions_EndTime', N'D') IS NULL
    ALTER TABLE dbo.Sessions ADD CONSTRAINT DF_Sessions_EndTime DEFAULT (0) FOR endTime;
IF OBJECT_ID(N'dbo.DF_Sessions_EnergyKWh', N'D') IS NULL
    ALTER TABLE dbo.Sessions ADD CONSTRAINT DF_Sessions_EnergyKWh DEFAULT (0.0) FOR energyKWh;
IF OBJECT_ID(N'dbo.DF_Sessions_Cost', N'D') IS NULL
    ALTER TABLE dbo.Sessions ADD CONSTRAINT DF_Sessions_Cost DEFAULT (0.0) FOR cost;
IF OBJECT_ID(N'dbo.DF_Sessions_IsActive', N'D') IS NULL
    ALTER TABLE dbo.Sessions ADD CONSTRAINT DF_Sessions_IsActive DEFAULT (1) FOR isActive;
GO

-- Bo sung UNIQUE & FOREIGN KEYS
IF OBJECT_ID(N'dbo.UQ_Invoices_SessionId', N'UQ') IS NULL
    ALTER TABLE dbo.Invoices ADD CONSTRAINT UQ_Invoices_SessionId UNIQUE (sessionId);

IF OBJECT_ID(N'dbo.FK_Sessions_Customers', N'F') IS NULL
    ALTER TABLE dbo.Sessions ADD CONSTRAINT FK_Sessions_Customers
        FOREIGN KEY (customerId) REFERENCES dbo.Customers(id) ON DELETE CASCADE ON UPDATE CASCADE;

IF OBJECT_ID(N'dbo.FK_Invoices_Sessions', N'F') IS NULL
    ALTER TABLE dbo.Invoices ADD CONSTRAINT FK_Invoices_Sessions
        FOREIGN KEY (sessionId) REFERENCES dbo.Sessions(sessionId) ON DELETE CASCADE ON UPDATE CASCADE;

IF OBJECT_ID(N'dbo.FK_Invoices_Customers', N'F') IS NULL
    ALTER TABLE dbo.Invoices ADD CONSTRAINT FK_Invoices_Customers
        FOREIGN KEY (customerId) REFERENCES dbo.Customers(id);
GO

-- Bo sung CHECK CONSTRAINTS cho toan bo 7 bang
-- Admins
IF OBJECT_ID(N'dbo.CK_Admins_Id_NotEmpty', N'C') IS NULL
    ALTER TABLE dbo.Admins ADD CONSTRAINT CK_Admins_Id_NotEmpty CHECK (LEN(LTRIM(RTRIM(id))) > 0);
IF OBJECT_ID(N'dbo.CK_Admins_Username_NotEmpty', N'C') IS NULL
    ALTER TABLE dbo.Admins ADD CONSTRAINT CK_Admins_Username_NotEmpty CHECK (LEN(LTRIM(RTRIM(username))) > 0);
IF OBJECT_ID(N'dbo.CK_Admins_Password_NotEmpty', N'C') IS NULL
    ALTER TABLE dbo.Admins ADD CONSTRAINT CK_Admins_Password_NotEmpty CHECK (LEN(password) > 0);

-- Customers
IF OBJECT_ID(N'dbo.CK_Customers_Id_NotEmpty', N'C') IS NULL
    ALTER TABLE dbo.Customers ADD CONSTRAINT CK_Customers_Id_NotEmpty CHECK (LEN(LTRIM(RTRIM(id))) > 0);
IF OBJECT_ID(N'dbo.CK_Customers_Username_NotEmpty', N'C') IS NULL
    ALTER TABLE dbo.Customers ADD CONSTRAINT CK_Customers_Username_NotEmpty CHECK (LEN(LTRIM(RTRIM(username))) > 0);
IF OBJECT_ID(N'dbo.CK_Customers_Password_NotEmpty', N'C') IS NULL
    ALTER TABLE dbo.Customers ADD CONSTRAINT CK_Customers_Password_NotEmpty CHECK (LEN(password) > 0);
IF OBJECT_ID(N'dbo.CK_Customers_Name_NotEmpty', N'C') IS NULL
    ALTER TABLE dbo.Customers ADD CONSTRAINT CK_Customers_Name_NotEmpty CHECK (LEN(LTRIM(RTRIM(name))) > 0);
IF OBJECT_ID(N'dbo.CK_Customers_BatteryCapacity', N'C') IS NULL
    ALTER TABLE dbo.Customers ADD CONSTRAINT CK_Customers_BatteryCapacity CHECK (batteryCapacity > 0);
IF OBJECT_ID(N'dbo.CK_Customers_Balance', N'C') IS NULL
    ALTER TABLE dbo.Customers ADD CONSTRAINT CK_Customers_Balance CHECK (balance >= 0);
IF OBJECT_ID(N'dbo.CK_Customers_BatteryPercent', N'C') IS NULL
    ALTER TABLE dbo.Customers ADD CONSTRAINT CK_Customers_BatteryPercent CHECK (batteryPercent >= 0 AND batteryPercent <= 100);
IF OBJECT_ID(N'dbo.CK_Customers_VehicleType', N'C') IS NULL
    ALTER TABLE dbo.Customers ADD CONSTRAINT CK_Customers_VehicleType CHECK (vehicleType IN (0, 1));

-- Stations
IF OBJECT_ID(N'dbo.CK_Stations_Id_NotEmpty', N'C') IS NULL
    ALTER TABLE dbo.Stations ADD CONSTRAINT CK_Stations_Id_NotEmpty CHECK (LEN(LTRIM(RTRIM(stationId))) > 0);
IF OBJECT_ID(N'dbo.CK_Stations_Name_NotEmpty', N'C') IS NULL
    ALTER TABLE dbo.Stations ADD CONSTRAINT CK_Stations_Name_NotEmpty CHECK (LEN(LTRIM(RTRIM(name))) > 0);
IF OBJECT_ID(N'dbo.CK_Stations_TotalKWh', N'C') IS NULL
    ALTER TABLE dbo.Stations ADD CONSTRAINT CK_Stations_TotalKWh CHECK (totalKWh >= 0);

-- Ports
IF OBJECT_ID(N'dbo.CK_Ports_PortId_NotEmpty', N'C') IS NULL
    ALTER TABLE dbo.Ports ADD CONSTRAINT CK_Ports_PortId_NotEmpty CHECK (LEN(LTRIM(RTRIM(portId))) > 0);
IF OBJECT_ID(N'dbo.CK_Ports_Type', N'C') IS NULL
    ALTER TABLE dbo.Ports ADD CONSTRAINT CK_Ports_Type CHECK (type IN (0, 1, 2));
IF OBJECT_ID(N'dbo.CK_Ports_PowerKW', N'C') IS NULL
    ALTER TABLE dbo.Ports ADD CONSTRAINT CK_Ports_PowerKW CHECK (powerKW > 0);
IF OBJECT_ID(N'dbo.CK_Ports_Status', N'C') IS NULL
    ALTER TABLE dbo.Ports ADD CONSTRAINT CK_Ports_Status CHECK (status IN (0, 1, 2));
IF OBJECT_ID(N'dbo.CK_Ports_PricePerKWh', N'C') IS NULL
    ALTER TABLE dbo.Ports ADD CONSTRAINT CK_Ports_PricePerKWh CHECK (pricePerKWh >= 0);
IF OBJECT_ID(N'dbo.CK_Ports_OccupiedSession', N'C') IS NULL
    ALTER TABLE dbo.Ports ADD CONSTRAINT CK_Ports_OccupiedSession CHECK (status <> 1 OR LEN(LTRIM(RTRIM(currentSessionId))) > 0);

-- SwapStations
IF OBJECT_ID(N'dbo.CK_SwapStations_Id_NotEmpty', N'C') IS NULL
    ALTER TABLE dbo.SwapStations ADD CONSTRAINT CK_SwapStations_Id_NotEmpty CHECK (LEN(LTRIM(RTRIM(stationId))) > 0);
IF OBJECT_ID(N'dbo.CK_SwapStations_Name_NotEmpty', N'C') IS NULL
    ALTER TABLE dbo.SwapStations ADD CONSTRAINT CK_SwapStations_Name_NotEmpty CHECK (LEN(LTRIM(RTRIM(name))) > 0);
IF OBJECT_ID(N'dbo.CK_SwapStations_TotalSlots', N'C') IS NULL
    ALTER TABLE dbo.SwapStations ADD CONSTRAINT CK_SwapStations_TotalSlots CHECK (totalSlots > 0);
IF OBJECT_ID(N'dbo.CK_SwapStations_AvailableBatteries', N'C') IS NULL
    ALTER TABLE dbo.SwapStations ADD CONSTRAINT CK_SwapStations_AvailableBatteries CHECK (availableBatteries >= 0 AND availableBatteries <= totalSlots);
IF OBJECT_ID(N'dbo.CK_SwapStations_SwapFee', N'C') IS NULL
    ALTER TABLE dbo.SwapStations ADD CONSTRAINT CK_SwapStations_SwapFee CHECK (swapFee > 0);
IF OBJECT_ID(N'dbo.CK_SwapStations_TotalKWh', N'C') IS NULL
    ALTER TABLE dbo.SwapStations ADD CONSTRAINT CK_SwapStations_TotalKWh CHECK (totalKWh >= 0);

-- Sessions
IF OBJECT_ID(N'dbo.CK_Sessions_Id_NotEmpty', N'C') IS NULL
    ALTER TABLE dbo.Sessions ADD CONSTRAINT CK_Sessions_Id_NotEmpty CHECK (LEN(LTRIM(RTRIM(sessionId))) > 0);
IF OBJECT_ID(N'dbo.CK_Sessions_StationId_NotEmpty', N'C') IS NULL
    ALTER TABLE dbo.Sessions ADD CONSTRAINT CK_Sessions_StationId_NotEmpty CHECK (LEN(LTRIM(RTRIM(stationId))) > 0);
IF OBJECT_ID(N'dbo.CK_Sessions_PortId_NotEmpty', N'C') IS NULL
    ALTER TABLE dbo.Sessions ADD CONSTRAINT CK_Sessions_PortId_NotEmpty CHECK (LEN(LTRIM(RTRIM(portId))) > 0);
IF OBJECT_ID(N'dbo.CK_Sessions_StartTime', N'C') IS NULL
    ALTER TABLE dbo.Sessions ADD CONSTRAINT CK_Sessions_StartTime CHECK (startTime > 0);
IF OBJECT_ID(N'dbo.CK_Sessions_EndTime', N'C') IS NULL
    ALTER TABLE dbo.Sessions ADD CONSTRAINT CK_Sessions_EndTime CHECK ((isActive = 1 AND endTime = 0) OR (isActive = 0 AND endTime >= startTime));
IF OBJECT_ID(N'dbo.CK_Sessions_EnergyKWh', N'C') IS NULL
    ALTER TABLE dbo.Sessions ADD CONSTRAINT CK_Sessions_EnergyKWh CHECK (energyKWh >= 0);
IF OBJECT_ID(N'dbo.CK_Sessions_Cost', N'C') IS NULL
    ALTER TABLE dbo.Sessions ADD CONSTRAINT CK_Sessions_Cost CHECK (cost >= 0);

-- Invoices
IF OBJECT_ID(N'dbo.CK_Invoices_Id_NotEmpty', N'C') IS NULL
    ALTER TABLE dbo.Invoices ADD CONSTRAINT CK_Invoices_Id_NotEmpty CHECK (LEN(LTRIM(RTRIM(invoiceId))) > 0);
IF OBJECT_ID(N'dbo.CK_Invoices_TotalAmount', N'C') IS NULL
    ALTER TABLE dbo.Invoices ADD CONSTRAINT CK_Invoices_TotalAmount CHECK (totalAmount >= 0);
IF OBJECT_ID(N'dbo.CK_Invoices_Date', N'C') IS NULL
    ALTER TABLE dbo.Invoices ADD CONSTRAINT CK_Invoices_Date CHECK (date > 0);
GO
