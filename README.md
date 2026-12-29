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

## 2. Tài khoản đăng nhập chuẩn bảo vệ (`Data/admins.csv`, `Data/customers.csv`)

| Vai trò | Tên đăng nhập | Mật khẩu | Phương tiện / Kịch bản demo bảo vệ |
| :--- | :--- | :--- | :--- |
| **Quản trị viên (Admin)** | `admin` | `admin123` | Quản trị chính toàn hệ thống |
| **Quản trị viên (Admin)** | `quanly` | `123456` | Tài khoản quản lý vận hành thứ 2 |
| **Khách hàng (Ô tô điện)** | `khach1` | `123` | VinFast VF 8 Plus (`87.7 kWh`, ví `4.500.000 đ`) — demo sạc AC/DC/Supercharge & chặn đổi pin |
| **Khách hàng (Ô tô điện)** | `khach2` | `123` | VinFast VF 5 Plus (`37.23 kWh`, ví `1.850.000 đ`) — lịch sử hóa đơn đa dạng |
| **Khách hàng (Ô tô điện)** | `khach3` | `123` | VinFast VF e34 (`41.9 kWh`, ví `45.000 đ`) — demo **tự động ngắt sạc khi chạm giới hạn ví** |
| **Khách hàng (Ô tô điện)** | `khach4` | `123` | Hyundai Ioniq 5 (`72.6 kWh`, ví `5.000 đ`) — demo **chặn sạc khi ví < 10.000 đ** |
| **Khách hàng (Ô tô điện)** | `khach5` | `123` | BYD Dolphin (`44.9 kWh`, chưa có hóa đơn) — demo **Admin xóa khách hàng thành công** |
| **Khách hàng (Xe máy điện)** | `xemay1` | `123` | VinFast Evo200 (`3.5 kWh`, ví `650.000 đ`) — demo **Sạc điện & Đổi pin nhanh** |
| **Khách hàng (Xe máy điện)** | `xemay2` | `123` | VinFast Feliz S (`3.5 kWh`, ví `420.000 đ`) — demo tìm kiếm tiếng Việt không dấu (`my duyen`) |
| **Khách hàng (Xe máy điện)** | `xemay3` | `123` | Dat Bike Quantum (`7.0 kWh`, ví `1.250.000 đ`) — xe máy pin lớn |
| **Khách hàng (Xe máy điện)** | `xemay4` | `123` | Honda EM1 e: (`1.5 kWh`, ví `15.000 đ`) — demo **đủ tiền sạc nhưng không đủ phí đổi pin 25.000 đ** |
| **Khách hàng (Xe máy điện)** | `xemay5` | `123` | VinFast Klara S (`3.5 kWh`, chưa có hóa đơn) — demo đổi pin lần đầu hoặc xóa tài khoản |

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
│   │   ├── h/                             # Thư mục file tiêu đề (.h)
│   │   │   ├── DataStructures.h           # MyVector, MyHashMap, MyQueue, IndexedStore, MergeSort/InsertionSort
│   │   │   ├── Models.h                   # Khai báo thực thể OOP: Vehicle, User, StationBase, Port, Session, Invoice
│   │   │   └── CsvStorage.h               # Khai báo CsvException & CsvStorage
│   │   └── cpp/                           # Thư mục file cài đặt (.cpp)
│   │       ├── Models.cpp
│   │       └── CsvStorage.cpp
│   ├── business/                          # TẦNG NGHIỆP VỤ (Business Logic Layer)
│   │   ├── h/                             # Thư mục file tiêu đề (.h)
│   │   │   ├── MapService.h               # Bản đồ offline Đà Nẵng, đồ thị 27 nút - 43 cạnh, Haversine & Dijkstra
│   │   │   ├── UserManager.h              # Đăng nhập/đăng xuất O(1), CRUD khách hàng, nạp ví, sắp xếp số dư
│   │   │   ├── StationManager.h           # Quản lý trạm sạc, cổng sạc, tủ đổi pin, tọa độ Đà Nẵng & thống kê
│   │   │   ├── SessionManager.h           # Phiên sạc trực tiếp, đổi pin nhanh, hóa đơn & Dirty-Flag Cache
│   │   │   └── DataManager.h              # Điều phối nạp/lưu đồng bộ giữa Nghiệp vụ và CsvStorage
│   │   └── cpp/                           # Thư mục file cài đặt (.cpp)
│   │       ├── MapService.cpp
│   │       ├── UserManager.cpp
│   │       ├── StationManager.cpp
│   │       ├── SessionManager.cpp
│   │       └── DataManager.cpp
│   └── ui/                                # TẦNG GIAO DIỆN (Presentation / UI Layer - Raylib)
│       ├── h/                             # Thư mục file tiêu đề (.h)
│       │   ├── Theme.h                    # Bảng màu, tỷ lệ co giãn, phông chữ tiếng Việt, hàm vẽ hình/chữ
│       │   ├── UIComponents.h             # Widget thuần bàn phím (Button, TextBox, Table, Toast, Dialog, Focus 2D)
│       │   ├── UI.h                       # UIHelpers, AppState, IScreen, LoginScreen & điều phối chính AppUI
│       │   ├── UIAdmin.h                  # Các màn hình & bộ vẽ Quản trị viên (Dashboard, Trạm, Khách, Hóa đơn)
│       │   ├── UICustomer.h               # Các màn hình & bộ vẽ Khách hàng (Menu, Chọn cổng & % pin, Sạc, Biên lai)
│       │   └── UIMap.h                    # Màn hình & bộ vẽ Bản đồ offline Đà Nẵng (Dijkstra + Greedy)
│       └── cpp/                           # Thư mục file cài đặt (.cpp)
│           ├── Theme.cpp
│           ├── UIComponents.cpp
│           ├── UI.cpp
│           ├── UIAdmin.cpp
│           ├── UICustomer.cpp
│           └── UIMap.cpp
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
