# EVC Bách Khoa — Hệ Thống Quản Lý Trạm Sạc Xe Điện (PBL2 OOP)

Ứng dụng Desktop viết bằng **C++ (OOP)** kết hợp thư viện đồ họa **Raylib**, mô phỏng quản lý hệ thống trạm sạc ô tô/xe máy điện, tủ đổi pin nhanh, ví điện tử khách hàng và hóa đơn thanh toán.

---

## 1. Cách biên dịch & chạy nhanh

### Yêu cầu môi trường
- **Hệ điều hành**: Windows.
- **Trình biên dịch**: `g++` hỗ trợ chuẩn **C++11** (khuyến nghị MSYS2 MinGW-w64 / UCRT64).
- **Thư viện**: **Raylib** (`raylib`, `opengl32`, `gdi32`, `winmm`), **Windows ODBC** (`odbc32`), **WinHTTP** (`winhttp`).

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
  - **Đồng bộ trạm sạc VinFast / V-Green tại Đà Nẵng từ API bản đồ** (*OpenStreetMap Nominatim API* + bộ tọa độ chuẩn trên đất liền tại TP. Đà Nẵng), tự động loại trạm ngoài khu vực, khởi tạo trụ sạc AC/DC/Supercharge và lưu vào SQL Server.
  - Vẫn hỗ trợ thêm, sửa, xóa thủ công trạm sạc và tủ đổi pin khi cần demo.
  - Thêm/xóa cổng sạc (`AC Standard`, `DC Fast`, `Supercharge`), cập nhật đơn giá, chuyển trạng thái **Trống / Bảo trì**.
  - Nạp đầy lại toàn bộ pin cho tủ đổi pin xe máy.
- **Bản đồ trạm sạc**: Xem toàn bộ mạng lưới trạm sạc & tủ đổi pin trên bản đồ tương tác (điều khiển 100% bằng bàn phím: `WASD` di chuyển, `+/-` phóng to/thu nhỏ, `[/]` chuyển trạm, `L` định vị, `P` đặt vị trí bằng tâm ngắm, `N` tìm trạm gần nhất, chỉ đường OSRM, đồng bộ API).
- **Khách hàng**: Thêm, sửa, xóa khách hàng; tìm kiếm theo tên/SĐT/biển số; sắp xếp theo số dư ví; **nạp tiền vào ví điện tử**.
- **Hóa đơn & Thanh toán**: Tra cứu lịch sử hóa đơn toàn hệ thống, lọc theo từ khóa và sắp xếp theo số tiền hoặc thời gian.

### Phân hệ Khách hàng (Customer)
- **Bản đồ & Chỉ đường thời gian thực**:
  - Hiển thị bản đồ tương tác ngay trong ứng dụng (*Esri World Street Map / OpenStreetMap Tiles*, có bộ nhớ đệm ổ cứng `cache/tiles_v3/` và cơ chế tự động tải lại + hiển thị ô cha mượt mà).
  - Tự động định vị vị trí hiện tại qua **IP Geolocation API** hoặc cho phép **đặt vị trí xuất phát bất kỳ trên bản đồ bằng tâm ngắm bàn phím (`P` -> `↑↓←→/WASD` -> `Enter`)**.
  - Sắp xếp danh sách trạm gần nhất theo công thức **Haversine**, vẽ **tuyến đường bộ thực tế (OSRM Routing API)** kèm quãng đường (`km`) & thời gian dự kiến (`phút`), hỗ trợ nhấn **Bắt đầu sạc / Đổi pin ngay** trực tiếp từ bản đồ.
- **Sạc điện trực tiếp** *(Ô tô điện & Xe máy điện)*:
  - Chọn cổng sạc đang trống -> Nhấn **Bắt đầu sạc** *(yêu cầu pin < 100% và ví >= 10.000 VND)*.
  - Theo dõi % pin, điện năng nạp (kWh) và chi phí theo thời gian thực *(tốc độ mô phỏng nhanh gấp 60 lần: 1 giây thực = 1 phút sạc)*.
  - Tự động ngắt sạc an toàn khi **đầy 100% pin** hoặc **chạm giới hạn số dư ví**, xuất biên lai điện tử ngay lập tức.
- **Đổi pin nhanh** *(Chỉ dành cho Xe máy điện)*:
  - Chọn tủ đổi pin còn pin đầy -> Nhấn **Đổi pin ngay** -> Pin xe lên ngay **100%**, trừ phí cố định và nhận biên lai.
- **Lịch sử hóa đơn & Tài khoản**: Xem lại các hóa đơn đã giao dịch, cập nhật thông tin xe/dung lượng pin và đổi mật khẩu.

---

## 3.5. Điều khiển thuần bàn phím (100% Keyboard Control — Không sử dụng chuột)

Toàn bộ giao diện hoạt động **100% bằng bàn phím** (vô hiệu hóa hoàn toàn chuột), đi kèm khung viền sáng nhận diện phần tử đang chọn (*Keyboard Focus Ring*), tự động cuộn danh sách theo con trỏ và thanh gợi ý phím tắt động ở đáy cửa sổ:

| Phím | Chức năng |
| :--- | :--- |
| **`↑` `↓` `←` `→`** | Di chuyển con trỏ chọn (*Focus*) theo không gian 2D giữa các nút, ô nhập, menu, danh sách, bảng |
| **`Tab` / `Shift + Tab`** | Chuyển tuần tự tới phần tử kế tiếp / trước đó |
| **`Enter` / `Space`** | Kích hoạt nút đang chọn, bật/tắt checkbox, mở trạm trên bản đồ, xác nhận hộp thoại *(trong ô nhập: `Enter` để gửi/đăng nhập)* |
| **`Ctrl + Backspace`** | Xóa nhanh toàn bộ nội dung trong ô nhập đang chọn |
| **`Ctrl + C` / `Ctrl + V`** | Sao chép / dán văn bản trong ô nhập (hỗ trợ gõ tiếng Việt UniKey/EVKey) |
| **`PgUp` / `PgDn`** *(hoặc **`Ctrl + ↑/↓`**)* | Cuộn danh sách / bảng dữ liệu lên xuống; **`Home` / `End`** về đầu / cuối danh sách |
| **`F1` – `F5`** *(Admin)* / **`F1` – `F4`** *(Khách)* | Chuyển nhanh giữa các mục trên thanh bên *(Tổng quan, Trạm sạc, Bản đồ, Khách hàng, Hóa đơn / Tài khoản)* |
| **`F10`** | Mở hộp thoại xác nhận **Đăng xuất** |
| **`Esc`** | Đóng hộp thoại xác nhận, đóng form thêm/sửa, hủy chế độ đặt vị trí trên bản đồ |

**Phím điều khiển riêng trên màn hình Bản đồ (khi không gõ trong ô tìm kiếm):**
- **`W` / `A` / `S` / `D`**: Di chuyển (pan) bản đồ lên / trái / xuống / phải.
- **`+` / `-`** *(hoặc `=` / `-`)*: Phóng to / thu nhỏ bản đồ (`Z11`–`Z17`).
- **`[` / `]`**: Chuyển nhanh sang trạm sạc trước / sau trong danh sách gần nhất.
- **`L`**: Định vị vị trí hiện tại (IP Geolocation).
- **`N`**: Tìm & chỉ đường tới trạm sạc trống gần nhất.
- **`P`**: Bật chế độ **Đặt vị trí xuất phát** — dùng **`↑↓←→` / `WASD`** di chuyển tâm ngắm đỏ ở giữa bản đồ, nhấn **`Enter` / `Space`** để xác nhận hoặc **`Esc`** để hủy.

---

## 4. Cấu trúc dữ liệu & Thuật toán sử dụng (CTDL & GT)

Toàn bộ cấu trúc dữ liệu và thuật toán cốt lõi đều được **tự cài đặt từ đầu (from scratch)** bằng C++ Template trong `EVC_System/Header Files/Models.h` và tích hợp trực tiếp vào `Managers.cpp`, `UIComponents.cpp`, `UI.cpp` để tối ưu hiệu năng khi ứng dụng chạy ở tốc độ **60 FPS**.

### 4.1. Cấu trúc dữ liệu (Data Structures)

| Cấu trúc dữ liệu | Vị trí cài đặt | Cơ chế hoạt động & Ứng dụng thực tế trong dự án | Độ phức tạp |
| :--- | :--- | :--- | :--- |
| **1. Mảng động `MyVector<T>`**<br>*(Dynamic Array)* | `Models.h` | - Quản lý vùng nhớ động liên tiếp (`T* data`), tự động **nhân đôi dung lượng (`cap * 2`)** khi đầy.<br>- Hỗ trợ sao chép sâu (*Deep Copy*), truy cập chỉ số `operator[]`, xóa phần tử và duyệt `begin()/end()`.<br>- Lưu trữ toàn bộ danh sách thực thể: `Admin`, `Customer`, `ChargingStation`, `ChargingPort`, `SwapStation`, `ChargingSession`, `Invoice`. | - Truy cập `[]`: `O(1)`<br>- Thêm cuối (`push_back`): `O(1)` *amortized*<br>- Xóa (`erase`): `O(n)` |
| **2. Bảng băm nối kết `MyHashMap<V>`**<br>*(Hash Table + Singly Linked List)* | `Models.h`,<br>`Managers.h` | - Kết hợp mảng động các *bucket* với **Danh sách liên kết đơn (`HashNode`)** để xử lý đụng độ theo phương pháp **Separate Chaining**.<br>- Tự động băm lại (**Rehash** nhân đôi số bucket) khi hệ số tải (*load factor*) `> 0.75`.<br>- **Hệ thống Đa chỉ mục (Multi-Index)**:<br>  + `customerIdIndex`, `stationIdIndex`, `swapIdIndex`, `sessionIdIndex`: Tra cứu theo mã ID.<br>  + `customerUserIndex`, `adminUserIndex`: Xác thực đăng nhập `login()` và kiểm tra trùng tài khoản `usernameExists()` trong `O(1)`.<br>  + `activeCustIndex`: Tìm phiên sạc đang diễn ra của khách (`getActiveSession`) trong `O(1)`.<br>  + `stationKWhMap`: Cộng dồn sẵn điện năng từng trạm (`getStationTotalKWh`) trong `O(1)`. | - Tra cứu (`get`): `O(1)` trung bình<br>- Thêm/Cập nhật (`put`): `O(1)` trung bình<br>- Xóa (`remove`): `O(1)` trung bình |
| **3. Hàng đợi vòng `MyQueue<T>`**<br>*(Circular Queue / Ring Buffer)* | `Models.h`,<br>`UIComponents.h` | - Cài đặt hàng đợi **FIFO (First-In, First-Out)** bằng mảng vòng với 2 con trỏ chỉ số `headIdx` và `tailIdx` dịch chuyển theo phép chia lấy dư `(idx + 1) % cap`, tự động mở rộng khi đầy.<br>- **Ứng dụng**: Quản lý hàng đợi thông báo `ToastManager` (`MyQueue<ToastItem>`) giúp hiển thị tuần tự nhiều thông báo hệ thống mà không làm mất thông báo trước đó. | - Thêm vào cuối (`enqueue`): `O(1)`<br>- Lấy ra đầu (`dequeue`): `O(1)`<br>- Xem phần tử đầu (`front`): `O(1)` |
| **4. Bộ nhớ đệm trạng thái**<br>*(Dirty-Flag Memoization Cache)* | `Managers.h`,<br>`Managers.cpp` | - Lưu trữ sẵn danh sách hóa đơn đã sắp xếp (`cachedDisplayInvoices`) kèm cờ trạng thái `displayCacheDirty` và biến cộng dồn `cachedTotalRevenue`, `cachedTotalEnergy`.<br>- Chỉ thực hiện sắp xếp lại khi có hóa đơn mới hoặc khi Admin đổi chế độ sắp xếp; các frame vẽ giao diện tiếp theo (60 FPS) đọc trực tiếp từ cache. | - Truy xuất mỗi frame: `O(1)` |

### 4.2. Thuật toán & Kỹ thuật tối ưu (Algorithms & Optimizations)

| Thuật toán | Vị trí cài đặt | Cơ chế hoạt động & Ứng dụng thực tế trong dự án | Độ phức tạp |
| :--- | :--- | :--- | :--- |
| **1. Sắp xếp nhanh `QuickSort`**<br>(`quickSortAsc` / `quickSortDesc`) | `MyVector<T>` trong `Models.h` | - Phân hoạch **Hoare** với phần tử chốt (*pivot*) ở giữa mảng, dựa trên toán tử `<` và `>` đã nạp chồng của đối tượng.<br>- **Ứng dụng**: Sắp xếp danh sách khách hàng theo số dư ví tăng/giảm (`sortCustomersByBalance`) và sắp xếp hóa đơn theo tổng tiền (`sortInvoicesByAmount`). | - Trung bình: `O(n log n)`<br>- Bộ nhớ ngăn xếp: `O(log n)` |
| **2. Sắp xếp trộn ổn định `MergeSort`**<br>(`mergeSort` - *Stable Sort*) | `MyVector<T>::sort(comp)` trong `Models.h` | - Chia để trị (*Divide and Conquer*) kết hợp trộn 2 nửa đã sắp xếp, **bảo toàn thứ tự tương đối** của các bản ghi có cùng giá trị khóa.<br>- **Ứng dụng**: Sắp xếp hóa đơn theo thời gian lập (`sortInvoicesByDate`, `getInvoicesByCustomer`) mà không làm xáo trộn thứ tự các hóa đơn cùng giây. | - Mọi trường hợp: `O(n log n)`<br>- Không gian phụ: `O(n)` |
| **3. Đối sánh chuỗi `Boyer-Moore-Horspool`**<br>(`Algorithm::containsBMH`) | `Models.h`,<br>`UI.cpp` | - Tiền xử lý mẫu tìm kiếm thành **Bảng bước nhảy ký tự xấu 256 phần tử (Bad-Character Shift Table)** và so khớp từ phải sang trái (không phân biệt hoa/thường), cho phép nhảy cóc qua nhiều ký tự không khớp thay vì quét từng vị trí như tìm kiếm vét cạn.<br>- **Ứng dụng**: Tìm kiếm tức thời khách hàng (tên, SĐT, biển số, mã KH) và lọc hóa đơn trên thanh tìm kiếm Admin. | - Trung bình: `O(n / m)`<br>- Xấu nhất: `O(n * m)`<br>- Không gian bảng: `O(1)` (256 byte) |
| **4. Hàm băm chuỗi `FNV-1a 32-bit`** | `MyHashMap<V>::hashFunc` trong `Models.h` | - Băm chuỗi ký tự (`id`, `username`, `stationId`, `sessionId`) bằng phép XOR và nhân với hằng số nguyên tố FNV-32 (`2166136261u` và `16777619u`), giúp phân bố khóa đồng đều vào các bucket. | - Thời gian: `O(L)` với `L` là độ dài chuỗi khóa |
| **5. Tìm kiếm nhị phân `Binary Search`** | `MyVector<T>::binarySearch` trong `Models.h` | - Chia đôi khoảng tìm kiếm `[left, right]` trên mảng đã được sắp xếp tăng dần theo khóa.<br>- Hỗ trợ tra cứu nhanh bản ghi theo khóa thứ tự (như timestamp hoặc mã tăng dần). | - Thời gian: `O(log n)`<br>- Không gian: `O(1)` |
| **6. Cắt tỉa vùng nhìn `Viewport Culling`** | `UI::Table::Begin` trong `UIComponents.cpp`, `UI.cpp` | - Tính trực tiếp chỉ số dòng đầu và dòng cuối nằm trong khung cuộn: `firstRow = floor((scroll - rowH) / rowH)` và `lastRow = ceil((scroll + viewH) / rowH)`.<br>- Chỉ vẽ đúng `k` dòng đang hiển thị trên màn hình thay vì duyệt toàn bộ `n` dòng của bảng ở mỗi frame. | - Thời gian vẽ mỗi frame: `O(k)` với `k << n` |
| **7. Mô phỏng sạc & Kẹp biên kép**<br>*(Dual-Constraint Clamping)* | `Managers.cpp` (`endSession`), `UI.cpp` (`DrawCustomerCharging`) | - Tính điện năng nạp theo thời gian thực (`giờ mô phỏng = giây thực * 60 / 3600`).<br>- Kiểm soát và tự ngắt theo **2 ngưỡng ràng buộc đồng thời**: dung lượng pin còn thiếu (`maxNeededKWh`) và số dư ví khả dụng (`balance / pricePerKWh`). | - Thời gian mỗi frame: `O(1)` |
| **8. Định vị địa lý `Haversine` & Chiếu bản đồ `Web Mercator (EPSG:3857)`** | `MapService.cpp`, `UI.cpp` | - Tính khoảng cách cầu chính xác (`haversineKm`) giữa vị trí hiện tại và từng trạm để sắp xếp trạm gần nhất (`MergeSort`) và khử trùng lặp khi đồng bộ API.<br>- Chuyển đổi 2 chiều tọa độ GPS `(lat, lon)` <-> tọa độ pixel bản đồ (Slippy Map Tiles) và gọi **OSRM API** vẽ đường bộ thực tế không chặn luồng 60 FPS (đa luồng `Worker Threads` + `MyQueue` + LRU `TileCache`). | - Chiếu tọa độ / Haversine: `O(1)`<br>- Tra cứu Tile Cache: `O(1)` |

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
| Cấu trúc dữ liệu (`MyVector`, `MyHashMap`, `MyQueue`), thuật toán (`QuickSort`, `MergeSort`, `Boyer-Moore-Horspool`, `BinarySearch`) & các lớp OOP | `Models.h`, `Models.cpp` |
| Logic đăng nhập, thêm/sửa/xóa, sạc điện, đổi pin, đồng bộ trạm API & lưu SQL Server | `Managers.h`, `Managers.cpp`, `Database.h`, `Database.cpp` |
| API bản đồ, tải Tile, định vị IP, đồng bộ trạm VinFast (OSM) & chỉ đường OSRM | `MapService.h`, `MapService.cpp` |
| Bảng màu, cỡ chữ, tỷ lệ co giãn màn hình | `Theme.h`, `Theme.cpp` |
| Nút bấm, ô nhập liệu, bảng dữ liệu, hộp thoại, thông báo Toast | `UIComponents.h`, `UIComponents.cpp` |
| Giao diện các màn hình Đăng nhập, Admin, Khách hàng | `UI.h`, `UI.cpp` |
