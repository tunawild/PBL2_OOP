# EVC Bách Khoa — Hệ Thống Quản Lý Trạm Sạc Xe Điện (PBL2 OOP)

Ứng dụng Desktop viết bằng **C++ (OOP)** theo **kiến trúc 3 tầng (Giao diện – Nghiệp vụ – Dữ liệu)** kết hợp thư viện đồ họa **Raylib**, lưu trữ hoàn toàn bằng tệp **CSV** (`Data/*.csv`), mô phỏng quản lý trạm sạc ô tô/xe máy điện, tủ đổi pin nhanh, bản đồ offline TP. Đà Nẵng (Dijkstra), ví điện tử khách hàng và hóa đơn thanh toán.

---

## 1. Cách biên dịch & chạy nhanh

### Yêu cầu môi trường
- **Hệ điều hành**: Windows.
- **Trình biên dịch**: `g++` hỗ trợ chuẩn **C++11** (MSYS2 MinGW-w64 / UCRT64).
- **Thư viện**: **Raylib** (`raylib`, `opengl32`, `gdi32`, `winmm`). Không cần cài SQL Server hay ODBC.

### Cách 1: Chạy bằng `build.bat` (Nhanh nhất)
Mở Terminal / PowerShell tại thư mục gốc của dự án và chạy:

```powershell
.\build.bat
```

### Cách 2: Chạy trong VS Code
1. Mở thư mục gốc dự án bằng **VS Code**.
2. Nhấn **`F5`** (cấu hình **`Chạy Dự Án (F5)`**) hoặc **`Ctrl + Shift + B`** (Task mặc định **`Build EV Charging System`**).

---

## 2. Tài khoản đăng nhập mẫu (`Data/admins.csv`, `Data/customers.csv`)

| Vai trò | Tên đăng nhập | Mật khẩu | Ghi chú |
| :--- | :--- | :--- | :--- |
| **Quản trị viên (Admin)** | `admin` | `admin123` | Quản lý toàn bộ hệ thống |
| **Quản trị viên (Admin)** | `a` | `a` | Tài khoản đăng nhập nhanh |
| **Khách hàng (Ô tô điện)** | `khach1` | `123` | VinFast VF8 (Sạc tại cổng sạc) |
| **Khách hàng (Ô tô điện)** | `khach2` | `123` | VinFast VF5 Plus (Sạc tại cổng sạc) |
| **Khách hàng (Xe máy điện)** | `xemay1` | `123` | VinFast Evo200 (Sạc điện **hoặc** Đổi pin) |
| **Khách hàng (Xe máy điện)** | `xemay2` | `123` | Honda EM1 e (Sạc điện **hoặc** Đổi pin) |
| **Khách hàng (Xe máy điện)** | `k` | `k` | Tài khoản đăng nhập nhanh |

---

## 3. Kiến trúc 3 tầng (3-Tier Architecture)

```text
PBL2/
├── main.cpp                               # Điểm khởi chạy chương trình, vòng lặp chính 60 FPS
├── build.bat                              # Script biên dịch nhanh trên Windows (không dùng ODBC)
├── Data/                                  # Dữ liệu lưu trữ thực tế dạng tệp CSV (UTF-8, phân tách '|')
│   ├── admins.csv
│   ├── customers.csv
│   ├── stations.csv
│   ├── ports.csv
│   ├── swap_stations.csv
│   ├── sessions.csv
│   └── invoices.csv
├── EVC_System/
│   ├── data/                              # TẦNG DỮ LIỆU (Data Layer: CTDL, Models & CSV Storage)
│   │   ├── DataStructures.h               # MyVector, MyHashMap, MyQueue, IndexedStore, MergeSort/InsertionSort
│   │   ├── Models.h / Models.cpp          # Thực thể OOP: Vehicle, User, StationBase, ChargingPort, Session, Invoice
│   │   └── CsvStorage.h / CsvStorage.cpp  # Đọc/ghi an toàn 7 tệp CSV (RAII, Template, CsvException)
│   ├── business/                          # TẦNG NGHIỆP VỤ (Business Logic Layer)
│   │   ├── MapService.h / MapService.cpp  # Bản đồ offline Đà Nẵng, đồ thị 27 nút - 43 cạnh, Haversine & Dijkstra
│   │   ├── UserManager.h / .cpp           # Đăng nhập/đăng xuất O(1), CRUD khách hàng, nạp ví, sắp xếp số dư
│   │   ├── StationManager.h / .cpp        # Quản lý trạm sạc, cổng sạc, tủ đổi pin, tọa độ Đà Nẵng & thống kê
│   │   ├── SessionManager.h / .cpp        # Phiên sạc trực tiếp, đổi pin nhanh, hóa đơn & Dirty-Flag Cache
│   │   └── DataManager.h / .cpp           # Điều phối nạp/lưu đồng bộ giữa Nghiệp vụ và CsvStorage
│   └── ui/                                # TẦNG GIAO DIỆN (Presentation / UI Layer - Raylib)
│       ├── Theme.h / Theme.cpp            # Bảng màu, tỷ lệ co giãn, phông chữ tiếng Việt, hàm vẽ hình/chữ
│       ├── UIComponents.h / .cpp          # Widget thuần bàn phím (Button, TextBox, Table, Toast, Dialog, Focus 2D)
│       ├── UI.h / UI.cpp                  # UIHelpers, AppState, IScreen, LoginScreen & điều phối chính AppUI
│       ├── UIAdmin.h / UIAdmin.cpp        # Các màn hình & bộ vẽ Quản trị viên (Dashboard, Trạm, Khách, Hóa đơn)
│       ├── UICustomer.h / UICustomer.cpp  # Các màn hình & bộ vẽ Khách hàng (Menu 4 tab, Sạc trực tiếp, Biên lai)
│       └── UIMap.h / UIMap.cpp            # Màn hình & bộ vẽ Bản đồ offline Đà Nẵng (Dijkstra + Greedy)
└── assets/                                # Ảnh nền màn hình đăng nhập (login_bg.png)
```

---

## 4. Định dạng lưu trữ dữ liệu (`Data/*.csv`)

Tất cả 7 tệp trong `Data/` sử dụng mã hóa **UTF-8**, phân tách cột bằng ký tự **`|`** và định dạng số thập phân cố định (không dùng ký hiệu số mũ):

| Tên tệp | Cấu trúc các cột |
| :--- | :--- |
| `admins.csv` | `id \| username \| password` |
| `customers.csv` | `id \| username \| password \| name \| phone \| licensePlate \| carModel \| batteryCapacity \| balance \| batteryPercent \| vehicleType` |
| `stations.csv` | `stationId \| name \| address \| totalKWh \| latitude \| longitude` |
| `ports.csv` | `stationId \| portId \| type \| powerKW \| status \| pricePerKWh \| currentSessionId` |
| `swap_stations.csv` | `stationId \| name \| address \| totalSlots \| availableBatteries \| swapFee \| totalKWh \| latitude \| longitude` |
| `sessions.csv` | `sessionId \| customerId \| stationId \| portId \| startTime \| endTime \| energyKWh \| cost \| isActive` |
| `invoices.csv` | `invoiceId \| sessionId \| customerId \| totalAmount \| date` |

**Quy ước mã số trong tệp CSV:**
- `vehicleType`: `0` = Ô tô điện, `1` = Xe máy điện.
- `type` (Loại cổng sạc): `0` = AC Standard, `1` = DC Fast, `2` = Supercharge.
- `status` (Trạng thái cổng): `0` = Trống, `1` = Đang sạc, `2` = Bảo trì.
- `isActive` (Trạng thái phiên sạc): `1` = Đang sạc, `0` = Đã kết thúc.

---

## 5. Điều khiển thuần bàn phím (100% Keyboard Control)

- **`↑` `↓` `←` `→` / `Tab` / `Shift + Tab`**: Di chuyển con trỏ Focus 2D giữa các thành phần.
- **`Enter` / `Space`**: Kích hoạt nút, hộp kiểm, mục danh sách hoặc xác nhận hộp thoại.
- **`PgUp` / `PgDn` / `Ctrl + ↑↓` / `Home` / `End`**: Cuộn danh sách và bảng dữ liệu.
- **`F1` – `F5`** *(Admin)* / **`F1` – `F4`** *(Khách)*: Chuyển nhanh mục trên thanh bên; **`F10`**: Đăng xuất; **`Esc`**: Đóng form / hủy hộp thoại.
- **Trên màn hình Bản đồ**: `WASD` di chuyển, `+/-` phóng to/thu nhỏ, `[/]` chuyển trạm, `P` đặt vị trí xuất phát, `N` tìm trạm trống gần nhất, `T` *(Admin)* thêm trạm tại vị trí tâm ngắm.
