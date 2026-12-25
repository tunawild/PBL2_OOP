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

Toàn bộ cấu trúc dữ liệu và thuật toán cốt lõi đều được **tự cài đặt từ đầu (from scratch)** bằng C++ Template trong `EVC_System/core/Models.h` và tích hợp trực tiếp vào `core/Managers.cpp`, `services/Database.cpp`, `ui/UIComponents.cpp`, `ui/UIMap.cpp` để tối giản mã nguồn và giữ tốc độ mượt **60 FPS**.

### 4.1. Cấu trúc dữ liệu (Data Structures)

| Cấu trúc dữ liệu | Vị trí cài đặt | Cơ chế hoạt động & Ứng dụng thực tế trong dự án | Độ phức tạp |
| :--- | :--- | :--- | :--- |
| **1. Mảng động `MyVector<T>`**<br>*(Dynamic Array)* | `Models.h` | - Quản lý vùng nhớ động liên tiếp (`T* data`), tự động **nhân đôi dung lượng (`cap * 2`)** khi đầy.<br>- Hỗ trợ sao chép sâu (*Deep Copy*), truy cập `operator[]`, truy cập kiểm tra biên `at()` (ném `std::out_of_range`), xóa phần tử và duyệt `begin()/end()`. | - Truy cập `[]` / `at()`: `O(1)`<br>- Thêm cuối (`push_back`): `O(1)` *amortized*<br>- Xóa (`erase`/`removeAt`): `O(n)` |
| **2. Bảng băm nối kết `MyHashMap<V>`**<br>*(Hash Table + Singly Linked List)* | `Models.h` | - Kết hợp mảng *bucket* với **Danh sách liên kết đơn (`HashNode`)** xử lý đụng độ (*Separate Chaining*), hàm băm dùng chung `FNV-1a 32-bit`, nạp chồng `operator[]` và tự động **Rehash** khi `load factor > 0.75`.<br>- Ứng dụng trực tiếp cho chỉ mục đăng nhập (`adminUserIndex`, `customerUserIndex`), phiên đang sạc (`activeCustIndex`), lịch sử khách hàng (`customerHistorySet`), tổng kWh trạm (`stationKWhMap`) và bộ đệm ô bản đồ (`tileCacheIndex`). | - Tra cứu / Thêm / Xóa (`get`, `put`, `[]`, `remove`): `O(1)` trung bình |
| **3. Kho dữ liệu lập chỉ mục `IndexedStore<T, KeyExtractor>`**<br>*(Class Template = `MyVector` + `MyHashMap`)* | `Models.h`,<br>`Managers.h` | - **Kết hợp OOP7 Class Template + CTDL**: đóng gói đồng thời `MyVector<T>` (duyệt tuần tự) và `MyHashMap<size_t>` (tra cứu `O(1)` theo khóa chính), luôn bảo toàn bất biến chỉ mục khi thêm/xóa/sắp xếp.<br>- Tái sử dụng chung cho `adminStore`, `customerStore`, `stationStore`, `swapStore`, `sessionStore` — loại bỏ hoàn toàn vòng lặp fallback `O(n)` và mã sinh mã tự tăng lặp lại. | - `findById` / `contains`: `O(1)`<br>- `add`: `O(1)` *amortized*<br>- `removeById`: `O(n)` (tự đồng bộ index) |
| **4. Hàng đợi vòng `MyQueue<T>`**<br>*(Circular Queue / Ring Buffer)* | `Models.h`,<br>`UIComponents.h`,<br>`MapService.cpp` | - Hàng đợi **FIFO** dùng mảng vòng với 2 chỉ số `head`/`tail` xoay theo modulo, tự mở rộng khi đầy và kiểm tra rỗng bằng `std::out_of_range`.<br>- **Ứng dụng**: Hàng đợi thông báo `ToastManager` và hàng đợi tải ô bản đồ / tác vụ bất đồng bộ trong `MapService`. | - `enqueue` / `dequeue` / `front`: `O(1)` |
| **5. Bộ nhớ đệm Dirty-Flag**<br>*(Memoization Cache)* | `Managers.h/.cpp`,<br>`UI.h`, `UIMap.cpp` | - **Hóa đơn (`SessionManager`)**: cache `cachedDisplayInvoices`, `cachedTotalRevenue`, `cachedTotalEnergy`.<br>- **Bản đồ (`AppUI` + `StationManager::getVersion()`)**: cache danh sách trạm đã sắp xếp theo khoảng cách Haversine (`cachedMapEntries`) và danh sách đã lọc (`cachedMapFilteredIdx`), chỉ chạy lại `MergeSort` / lọc khi dữ liệu trạm, vị trí hoặc từ khóa thay đổi. | - Truy xuất mỗi frame (60 FPS): `O(1)` |

### 4.2. Thuật toán & Kỹ thuật tối ưu (bám sát giáo trình `kienthuc`)

| Thuật toán | Giáo trình tương ứng | Cơ chế hoạt động & Ứng dụng thực tế trong dự án | Độ phức tạp |
| :--- | :--- | :--- | :--- |
| **1. `MergeSort` kết hợp `InsertionSort`**<br>(`MyVector::sort`, `sortAscending`, `sortDescending` trong `Models.h`) | `Lectures 1-2`<br>*(Insertion Sort & Merge Sort)* | - Thống nhất **1 bộ sắp xếp ổn định (Stable Sort) duy nhất**: dùng **MergeSort** chia để trị cho mảng lớn và tự chuyển sang **InsertionSort** (không cấp phát mảng phụ) cho đoạn nhỏ `≤ 16` phần tử.<br>- **Ứng dụng**: Sắp xếp khách hàng theo số dư ví, sắp xếp hóa đơn theo tiền/thời gian và sắp xếp trạm bản đồ theo khoảng cách Haversine. | - Mọi trường hợp: `O(n log n)`<br>- Mảng nhỏ (`≤ 16`): không tốn bộ nhớ phụ |
| **2. Bảng băm `FNV-1a` & `Separate Chaining`**<br>(`MyHashMap<V>`, `IndexedStore<T>` trong `Models.h`) | `Lecture 13`<br>*(Hash Tables)* | - Hàm băm `fnv1aHash` + nối kết danh sách đơn + tự động Rehash khi `load factor > 0.75`.<br>- **Ứng dụng**: Đăng nhập, tra cứu ID trạm/khách/phiên, kiểm tra trùng username & lịch sử khách hàng trong `O(1)`. | - Tra cứu / Thêm / Xóa: `O(1)` trung bình |
| **3. Bộ đệm trực tuyến `LRU Cache`**<br>(`tileCache` trong `UIMap.cpp`) | `Lecture 6`<br>*(Online Algorithms)* | - Quản lý tối đa 256 ô bản đồ trên GPU: khi đầy tự động loại bỏ ô ít được truy cập gần đây nhất (*Least Recently Used*) và giải phóng texture an toàn. | - Tra cứu ô bản đồ: `O(1)` qua `tileCacheIndex` |
| **4. Tham lam chọn trạm gần nhất `Greedy`**<br>(`FocusNearestStation` trong `UIMap.cpp`) | `Lectures 20-21`<br>*(Greedy Algorithms)* | - Chọn ngay trạm sạc trống đầu tiên trên danh sách đã sắp xếp tăng dần theo khoảng cách Haversine (`O(k)`), sau đó vẽ lộ trình đường bộ thực tế bằng **OSRM Routing API**. | - Chọn trạm: `O(k)` (`k ≤ n`) |
| **5. Tìm kiếm chuỗi tiếng Việt chuẩn hóa**<br>(`Algorithm::containsText` trong `Models.h`) | *(Xử lý chuỗi chuẩn)* | - Chuẩn hóa tiếng Việt có dấu về chữ thường không dấu (`normalizeVietnamese`) rồi tìm chuỗi con chuẩn — gọn nhẹ cho tìm kiếm khách hàng, hóa đơn, trạm sạc và đối khớp địa danh Đà Nẵng. | - `O(n + m)` thực tế trên chuỗi ngắn |
| **6. Cắt tỉa vùng nhìn `Viewport Culling` & Kẹp biên kép** | `UIComponents.cpp`, `Managers.cpp`, `UICustomer.cpp` | - Chỉ vẽ đúng `k` dòng/thẻ đang nằm trong khung cuộn (`O(k)` với `k << n`).<br>- Mô phỏng sạc kẹp đồng thời theo 2 ngưỡng: dung lượng pin còn thiếu và số dư ví (`O(1)`/frame). | - `O(k)` vẽ bảng / `O(1)` sạc |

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
    IScreen <|-- LoginScreen
    IScreen <|-- AdminScreenBase
    AdminScreenBase <|-- AdminScreens
    IScreen <|-- CustomerScreens
```

- **Đóng gói & RAII (`OOP3`)**:
  - Các lớp dữ liệu đóng gói thuộc tính `private`/`protected`, cung cấp giao diện truy cập rõ ràng.
  - Quản lý tài nguyên tự động bằng **RAII & Destructor**: `OdbcStmt` (tự giải phóng `SQLHSTMT`), `OdbcTransaction` (tự động `ROLLBACK` khi có ngoại lệ nếu chưa `commit()`), `AppUI::~AppUI()` (tự hủy mảng màn hình `IScreen*`, texture và font).
- **Nạp chồng toán tử (`OOP4`)**: Nạp chồng `==`, `<`, `>`, `<<` trên `Customer`, `StationBase`, `ChargingPort`, `Invoice` và `operator[]` trên `MyVector<T>`, `MyHashMap<V>`.
- **Kế thừa & Đa hình (`OOP5` & `OOP6`)**:
  - `Admin` / `Customer` kế thừa `User`; `ElectricCar` / `ElectricMotorbike` kế thừa `Vehicle` (quản lý đa hình qua `Vehicle*` kèm `clone()`).
  - `ChargingStation` / `SwapStation` kế thừa `StationBase` với các phương thức ảo dùng chung cho cả nghiệp vụ và Bản đồ (`getAvailableUnits()`, `getTotalUnits()`, `getMapStatusCode()`, `getMapStatusSummary()`).
  - Phân cấp màn hình đa hình **`IScreen`** (`IScreen` → `AdminScreenBase` → 5 màn hình Admin; `LoginScreen`; 3 màn hình Customer) thay thế hoàn toàn `switch(currentState)` và điều phối phím tắt + thanh hướng dẫn động theo đa hình.
- **Lập trình tổng quát (`OOP7 Templates`)**:
  - **Class Template**: `MyVector<T>`, `MyHashMap<V>`, `MyQueue<T>`, `IndexedStore<T, KeyExtractor>`.
  - **Function Template**: `MyVector::sort<Compare>`, `MyVector::mergeSort`, `MyVector::insertionSort`, `Algorithm::generateNextId`, cùng `queryRows`, `execBatch`, `runDbAction` trong `Database.cpp`.
- **Xử lý ngoại lệ (`OOP8 Exception Handling`)**:
  - `MyVector::at()` và `MyQueue::front()` ném `std::out_of_range` khi vượt biên/rỗng.
  - `Database.cpp` định nghĩa `DbException : public std::runtime_error`, tách biệt hoàn toàn logic truy vấn SQL với nhánh xử lý lỗi tập trung tại `runDbAction` kết hợp stack unwinding của RAII.

---

## 6. Cấu trúc thư mục dự án

```text
PBL2/
├── main.cpp                        # Điểm vào chương trình, khởi tạo cửa sổ & vòng lặp chính
├── build.bat                       # Script biên dịch và chạy nhanh trên Windows
├── EVC_System/
│   ├── core/                       # Tầng Lõi: CTDL, Thuật toán, OOP Models & Quản lý nghiệp vụ
│   │   ├── Models.h / Models.cpp   # MyVector, MyHashMap, MyQueue, IndexedStore, MergeSort/InsertionSort & OOP Models
│   │   └── Managers.h / Managers.cpp # UserManager, StationManager, SessionManager (chỉ mục O(1), bảng địa danh Đà Nẵng)
│   ├── services/                   # Tầng Dịch vụ: Lưu trữ SQL Server & Bản đồ API ngoài
│   │   ├── Database.h / Database.cpp # Kết nối SQL Server ODBC với RAII (OdbcStmt/OdbcTransaction), Template & DbException
│   │   └── MapService.h / MapService.cpp # Tải Tile đa luồng, định vị IP, API VinFast (OSM) & chỉ đường OSRM
│   └── ui/                         # Tầng Giao diện (Raylib): Theme, Widget & Các màn hình đa hình IScreen
│       ├── Theme.h / Theme.cpp     # Bảng màu, font tiếng Việt (Segoe UI), bo góc & tỷ lệ màn hình
│       ├── UIComponents.h / .cpp   # Widget thuần bàn phím (Button, TextBox, Table, Dialog, Toast) & Focus 2D
│       ├── UI.h / UI.cpp           # Phân cấp đa hình IScreen, vòng lặp chính, LoginScreen & ConfirmModal
│       ├── UIAdmin.cpp             # Các màn hình Quản trị viên (Dashboard, Trạm, Khách hàng, Hóa đơn)
│       ├── UICustomer.cpp          # Các màn hình Khách hàng (Menu, Sạc thời gian thực, Biên lai)
│       └── UIMap.cpp               # Màn hình Bản đồ tương tác (Dirty-Flag Cache O(1) & StationBase đa hình)
├── Data/                           # Cấu hình kết nối DB & dữ liệu mẫu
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
| Cấu trúc dữ liệu (`MyVector`, `MyHashMap`, `MyQueue`, `IndexedStore`), thuật toán (`MergeSort` + `InsertionSort`, chuẩn hóa tìm kiếm tiếng Việt) & các lớp OOP | `EVC_System/core/Models.h`, `Models.cpp` |
| Logic đăng nhập, thêm/sửa/xóa, sạc điện, đổi pin, đồng bộ trạm API | `EVC_System/core/Managers.h`, `Managers.cpp` |
| Kết nối SQL Server ODBC (RAII, Template, Exception) | `EVC_System/services/Database.h`, `Database.cpp` |
| API bản đồ, tải Tile, định vị IP, đồng bộ trạm VinFast (OSM) & chỉ đường OSRM | `EVC_System/services/MapService.h`, `MapService.cpp` |
| Bảng màu, cỡ chữ, nút bấm, ô nhập, bảng, hộp thoại, thông báo Toast | `EVC_System/ui/Theme.*`, `UIComponents.*` |
| Giao diện các màn hình Đăng nhập, Admin, Khách hàng & Bản đồ (`IScreen`) | `EVC_System/ui/UI.h`, `UI.cpp`, `UIAdmin.cpp`, `UICustomer.cpp`, `UIMap.cpp` |
