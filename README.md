# EVC Bách Khoa — Hệ Thống Quản Lý Trạm Sạc Xe Điện (PBL2 OOP)

Ứng dụng Desktop viết bằng **C++ (OOP)** kết hợp thư viện đồ họa **Raylib**, mô phỏng quản lý hệ thống trạm sạc ô tô/xe máy điện, tủ đổi pin nhanh, ví điện tử khách hàng và hóa đơn thanh toán.

---

## 1. Cách biên dịch & chạy nhanh

### Yêu cầu môi trường
- **Hệ điều hành**: Windows.
- **Trình biên dịch**: `g++` hỗ trợ chuẩn **C++11** (khuyến nghị MSYS2 MinGW-w64 / UCRT64).
- **Thư viện**: **Raylib** (`raylib`, `opengl32`, `gdi32`, `winmm`).

### Cách 1: Chạy bằng `build.bat` (Nhanh nhất)
Mở Terminal / PowerShell tại thư mục gốc của dự án và chạy:

```powershell
.\build.bat
```
> File `build.bat` sẽ tự động đóng ứng dụng cũ (nếu đang mở), biên dịch toàn bộ mã nguồn ra `EVC_System.exe` và khởi chạy chương trình.

Nếu đã biên dịch sẵn, có thể mở trực tiếp:
```powershell
.\EVC_System.exe
```

### Cách 2: Chạy trong VS Code
1. Mở thư mục gốc dự án bằng **VS Code**.
2. Nhấn **`F5`** (cấu hình **`Chạy Dự Án (F5)`**) hoặc chạy Task **`Build EV Charging System`** (`Ctrl + Shift + B`).
   *(Lưu ý: Không dùng task mặc định `build active file` vì dự án gồm nhiều file `.cpp`)*.

---

## 2. Tài khoản đăng nhập mẫu

Dữ liệu tài khoản nằm trong thư mục `Data/`. Bạn có thể dùng ngay các tài khoản sau để trải nghiệm:

| Vai trò | Tên đăng nhập | Mật khẩu | Ghi chú |
| :--- | :--- | :--- | :--- |
| **Quản trị viên (Admin)** | `admin` | `admin123` | Quản lý toàn bộ hệ thống |
| **Khách hàng (Ô tô điện)** | `khach1` | `123` | VinFast VF8 (Sạc tại cổng sạc) |
| **Khách hàng (Ô tô điện)** | `khach2` | `123` | VinFast VF5 Plus (Sạc tại cổng sạc) |
| **Khách hàng (Xe máy điện)** | `xemay1` | `123` | VinFast Evo200 (Sạc điện **hoặc** Đổi pin) |
| **Khách hàng (Xe máy điện)** | `xemay2` | `123` | Honda EM1 e (Sạc điện **hoặc** Đổi pin) |

---

## 3. Tính năng chính

### Phân hệ Quản trị viên (Admin)
- **Tổng quan (Dashboard)**: Thống kê trực quan số cổng trống, cổng đang sạc, tổng khách hàng, doanh thu và lưới trạng thái thời gian thực của từng cổng sạc / tủ đổi pin.
- **Trạm sạc & Tủ đổi pin**:
  - Thêm, sửa, xóa trạm sạc và tủ đổi pin.
  - Thêm/xóa cổng sạc (`AC Standard`, `DC Fast`, `Supercharge`), cập nhật đơn giá, chuyển trạng thái **Trống / Bảo trì**.
  - Nạp đầy lại toàn bộ pin cho tủ đổi pin xe máy.
- **Khách hàng**: Thêm, sửa, xóa khách hàng; tìm kiếm theo tên/SĐT/biển số; sắp xếp theo số dư ví; **nạp tiền vào ví điện tử**.
- **Hóa đơn & Thanh toán**: Tra cứu lịch sử hóa đơn toàn hệ thống, lọc theo từ khóa và sắp xếp theo số tiền hoặc thời gian.

### Phân hệ Khách hàng (Customer)
- **Sạc điện trực tiếp** *(Ô tô điện & Xe máy điện)*:
  - Chọn cổng sạc đang trống -> Nhấn **Bắt đầu sạc** *(yêu cầu pin < 100% và ví >= 10.000 VND)*.
  - Theo dõi % pin, điện năng nạp (kWh) và chi phí theo thời gian thực *(tốc độ mô phỏng nhanh gấp 60 lần: 1 giây thực = 1 phút sạc)*.
  - Tự động ngắt sạc an toàn khi **đầy 100% pin** hoặc **chạm giới hạn số dư ví**, xuất biên lai điện tử ngay lập tức.
- **Đổi pin nhanh** *(Chỉ dành cho Xe máy điện)*:
  - Chọn tủ đổi pin còn pin đầy -> Nhấn **Đổi pin ngay** -> Pin xe lên ngay **100%**, trừ phí cố định và nhận biên lai.
- **Lịch sử hóa đơn & Tài khoản**: Xem lại các hóa đơn đã giao dịch, cập nhật thông tin xe/dung lượng pin và đổi mật khẩu.

---

## 4. Cấu trúc dữ liệu & Thuật toán sử dụng (CTDL & GT)

Toàn bộ cấu trúc dữ liệu và thuật toán đều được **tự cài đặt từ đầu (from scratch)** bằng C++ Template trong `EVC_System/Header Files/Models.h` và áp dụng trực tiếp trong `Managers.h` / `Managers.cpp` (không phụ thuộc `std::vector`, `std::unordered_map` hay `std::sort`).

### 4.1. Cấu trúc dữ liệu (Data Structures)

| Cấu trúc dữ liệu | Vị trí cài đặt | Cơ chế hoạt động & Ứng dụng trong dự án | Độ phức tạp |
| :--- | :--- | :--- | :--- |
| **1. Mảng động `MyVector<T>`**<br>*(Dynamic Array)* | `Models.h` | - Quản lý bộ nhớ động (`T* data`), tự động **nhân đôi dung lượng (`cap * 2`)** khi đầy.<br>- Hỗ trợ sao chép sâu (*Deep Copy*), truy cập chỉ số `operator[]`, xóa phần tử và duyệt `begin()/end()`.<br>- Lưu trữ danh sách: `Admin`, `Customer`, `ChargingStation`, `ChargingPort`, `SwapStation`, `ChargingSession`, `Invoice`. | - Truy cập `[]`: `O(1)`<br>- Thêm cuối (`push_back`): `O(1)` *amortized*<br>- Xóa (`erase`): `O(n)` |
| **2. Bảng băm nối kết `MyHashMap<V>`**<br>*(Hash Table + Singly Linked List)* | `Models.h`,<br>`Managers.h` | - Kết hợp mảng động các *bucket* với **Danh sách liên kết đơn (`HashNode`)** để xử lý đụng độ theo phương pháp **Separate Chaining**.<br>- Tự động băm lại (**Rehash** nhân đôi số bucket) khi hệ số tải (*load factor*) `> 0.75`.<br>- Dùng trong `UserManager`, `StationManager`, `SessionManager` để lập chỉ mục ánh xạ `ID -> vị trí trong MyVector`, giúp tra cứu tức thời khách hàng (`getCustomerById`), trạm sạc (`getStationById`), tủ đổi pin (`getSwapStationById`) và phiên sạc (`getSessionById`). | - Tra cứu (`get`): `O(1)` trung bình<br>- Thêm/Cập nhật (`put`): `O(1)` trung bình<br>- Xóa (`remove`): `O(1)` trung bình |

### 4.2. Thuật toán (Algorithms)

| Thuật toán | Vị trí cài đặt | Cơ chế hoạt động & Ứng dụng trong dự án | Độ phức tạp |
| :--- | :--- | :--- | :--- |
| **1. Sắp xếp nhanh `QuickSort`**<br>(`quickSortAsc` / `quickSortDesc`) | `MyVector<T>` trong `Models.h` | - Phân hoạch **Hoare** với phần tử chốt (*pivot*) ở giữa mảng, dựa trên toán tử `<` và `>` đã nạp chồng của đối tượng.<br>- **Ứng dụng**: Sắp xếp danh sách khách hàng theo số dư ví tăng/giảm (`sortCustomersByBalance`) và sắp xếp hóa đơn theo tổng tiền (`sortInvoicesByAmount`). | - Trung bình: `O(n log n)`<br>- Bộ nhớ ngăn xếp: `O(log n)` |
| **2. Sắp xếp trộn ổn định `MergeSort`**<br>(`mergeSort` - *Stable Sort*) | `MyVector<T>::sort(comp)` trong `Models.h` | - Chia để trị (*Divide and Conquer*) kết hợp trộn 2 nửa đã sắp xếp, **bảo toàn thứ tự tương đối** của các bản ghi có cùng giá trị khóa.<br>- **Ứng dụng**: Sắp xếp hóa đơn theo thời gian lập (`sortInvoicesByDate`, `getInvoicesByCustomer`) mà không làm xáo trộn thứ tự các hóa đơn cùng giây. | - Mọi trường hợp: `O(n log n)`<br>- Không gian phụ: `O(n)` |
| **3. Hàm băm chuỗi `FNV-1a Hash`** | `MyHashMap<V>::hashFunc` trong `Models.h` | - Băm chuỗi ký tự (`id`, `stationId`, `sessionId`) bằng hằng số nguyên tố FNV-32 (`2166136261u` và `16777619u`) giúp phân bố khóa đồng đều vào các bucket. | - Thời gian: `O(L)` với `L` là độ dài mã ID |
| **4. Tìm kiếm nhị phân `Binary Search`** | `MyVector<T>::binarySearch` trong `Models.h` | - Chia đôi khoảng tìm kiếm `[left, right]` trên mảng đã sắp xếp tăng dần theo khóa.<br>- Hỗ trợ tra cứu nhanh bản ghi theo khóa thứ tự (như timestamp hoặc mã tăng dần). | - Thời gian: `O(log n)`<br>- Không gian: `O(1)` |
| **5. Tìm kiếm tuyến tính & Đối sánh chuỗi con**<br>*(Linear Search + Substring Match)* | `UI.cpp` (`DrawAdminCustomers`, `DrawAdminInvoices`) | - Chuyển chuỗi về chữ thường (`toLower`) và kiểm tra chuỗi con (`string::find`) trên nhiều trường.<br>- **Ứng dụng**: Ô tìm kiếm tức thời theo tên, SĐT, biển số xe hoặc mã hóa đơn. | - Thời gian: `O(n * m)` |
| **6. Mô phỏng sạc thời gian thực & Kẹp biên kép**<br>*(Dual-Constraint Clamping)* | `Managers.cpp` (`endSession`), `UI.cpp` (`DrawCustomerCharging`) | - Tính điện năng nạp theo thời gian thực (`giờ mô phỏng = giây thực * 60 / 3600`).<br>- Kiểm soát và tự ngắt theo **2 ngưỡng ràng buộc đồng thời**: dung lượng pin còn thiếu (`maxNeededKWh`) và số dư ví khả dụng (`balance / pricePerKWh`). | - Thời gian mỗi frame: `O(1)` |

---

## 5. Kiến trúc Hướng đối tượng (OOP)

```mermaid
classDiagram
    User <|-- Admin
    User <|-- Customer
    Vehicle <|-- ElectricCar
    Vehicle <|-- ElectricMotorbike
    Customer *-- Vehicle : sở hữu
    StationBase <|-- ChargingStation
    StationBase <|-- SwapStation
    StationBase *-- ElectricMeter : đồng hồ điện
    ChargingStation *-- ChargingPort : danh sách cổng
```

- **Đóng gói & Trừu tượng (`Encapsulation` & `Abstraction`)**: Các lớp cơ sở trừu tượng `User`, `Vehicle`, `StationBase` định nghĩa giao diện chung qua phương thức thuần ảo (`pure virtual`).
- **Kế thừa & Đa hình (`Inheritance` & `Polymorphism`)**:
  - `Admin` và `Customer` kế thừa từ `User`.
  - `ElectricCar` và `ElectricMotorbike` kế thừa từ `Vehicle` (`Customer` quản lý đa hình qua con trỏ `Vehicle*` kèm `clone()`).
  - `ChargingStation` và `SwapStation` kế thừa từ `StationBase`.
- **Nạp chồng toán tử (`Operator Overloading`)**: Nạp chồng `==`, `<`, `>`, `<<` trên `Customer`, `StationBase`, `Invoice` để phục vụ trực tiếp cho các thuật toán tìm kiếm và sắp xếp `QuickSort`.

---

## 6. Cấu trúc thư mục dự án

```text
PBL2/
├── main.cpp                        # Điểm vào chương trình, khởi tạo cửa sổ & vòng lặp chính
├── build.bat                       # Script biên dịch và chạy nhanh trên Windows
├── EVC_System/
│   ├── Header Files/
│   │   ├── Models.h                # CTDL MyVector<T>, MyHashMap<V>, thuật toán Sort/Search & các lớp OOP
│   │   ├── Managers.h              # Các lớp quản lý nghiệp vụ (kèm Hash Index O(1)) & đọc/ghi CSV
│   │   ├── Theme.h                 # Hệ thống màu sắc, cỡ chữ, co giãn tỷ lệ màn hình
│   │   ├── UIComponents.h          # Các thành phần UI tái sử dụng (Button, TextBox, Table, Toast...)
│   │   └── UI.h                    # Lớp AppUI điều phối toàn bộ các màn hình
│   └── Source Files/
│       ├── Models.cpp              # Cài đặt phương thức cho các lớp dữ liệu
│       ├── Managers.cpp            # Cài đặt xử lý nghiệp vụ, sạc/đổi pin và lưu trữ CSV
│       ├── Theme.cpp               # Nạp font tiếng Việt (Segoe UI) và vẽ thẻ/bo góc
│       ├── UIComponents.cpp        # Cài đặt các widget giao diện
│       └── UI.cpp                  # Cài đặt chi tiết từng màn hình Đăng nhập, Admin, Khách hàng
├── Data/                           # Cơ sở dữ liệu văn bản (ngăn cách bằng dấu '|')
│   ├── admins.csv
│   ├── customers.csv
│   ├── stations.csv
│   ├── ports.csv
│   ├── swap_stations.csv
│   ├── sessions.csv
│   └── invoices.csv
└── assets/                         # Ảnh nền màn hình đăng nhập (login_bg.png)
```

---

## 7. Định dạng lưu trữ dữ liệu (`Data/*.csv`)

Các file trong thư mục `Data/` sử dụng ký tự **`|`** để phân tách cột (mã hóa UTF-8):

| Tên file | Cấu trúc các cột |
| :--- | :--- |
| `admins.csv` | `id \| username \| password` |
| `customers.csv` | `id \| username \| password \| name \| phone \| licensePlate \| carModel \| batteryCapacity \| balance \| batteryPercent \| vehicleType` |
| `stations.csv` | `stationId \| name \| address \| totalKWh` |
| `ports.csv` | `stationId \| portId \| type \| powerKW \| status \| pricePerKWh \| currentSessionId` |
| `swap_stations.csv` | `stationId \| name \| address \| totalSlots \| availableBatteries \| swapFee \| totalKWh` |
| `sessions.csv` | `sessionId \| customerId \| stationId \| portId \| startTime \| endTime \| energyKWh \| cost \| isActive` |
| `invoices.csv` | `invoiceId \| sessionId \| customerId \| totalAmount \| date` |

**Quy ước mã số trong file CSV:**
- `vehicleType`: `0` = Ô tô điện, `1` = Xe máy điện.
- `type` (Loại cổng sạc): `0` = AC Standard, `1` = DC Fast, `2` = Supercharge.
- `status` (Trạng thái cổng): `0` = Trống, `1` = Đang sạc, `2` = Bảo trì.
- `isActive` (Trạng thái phiên sạc): `1` = Đang sạc, `0` = Đã kết thúc.

---

## 8. Hướng dẫn tra cứu nhanh khi cần chỉnh sửa code

| Khi muốn chỉnh sửa... | File cần mở |
| :--- | :--- |
| Khởi tạo cửa sổ, FPS, tự động lưu khi thoát | `main.cpp` |
| Cấu trúc dữ liệu (`MyVector`, `MyHashMap`), thuật toán (`QuickSort`, `MergeSort`, `BinarySearch`) & các lớp OOP | `Models.h`, `Models.cpp` |
| Logic đăng nhập, thêm/sửa/xóa, sạc điện, đổi pin, đọc/ghi CSV | `Managers.h`, `Managers.cpp` |
| Bảng màu, cỡ chữ, tỷ lệ co giãn màn hình | `Theme.h`, `Theme.cpp` |
| Nút bấm, ô nhập liệu, bảng dữ liệu, hộp thoại, thông báo Toast | `UIComponents.h`, `UIComponents.cpp` |
| Giao diện các màn hình Đăng nhập, Admin, Khách hàng | `UI.h`, `UI.cpp` |
