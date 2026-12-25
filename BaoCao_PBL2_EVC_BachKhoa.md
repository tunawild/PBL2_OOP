<div align="center">

**ĐẠI HỌC ĐÀ NẴNG**
**TRƯỜNG ĐẠI HỌC BÁCH KHOA**
**KHOA CÔNG NGHỆ THÔNG TIN**

---

<br/>

## **PBL2: DỰ ÁN CƠ SỞ LẬP TRÌNH**

<br/>

# **Đề tài [Số]: HỆ THỐNG QUẢN LÝ TRẠM SẠC VÀ TỦ ĐỔI PIN XE ĐIỆN (EVC BÁCH KHOA)**

<br/>

| **SINH VIÊN THỰC HIỆN** | **LỚP** | **NHÓM** |
| :--- | :---: | :---: |
| Trần Tuấn Phong | 25T_DT4 | 7 |
| Lê Văn Thiện | 25T_DT4 | 7 |

<br/>

**GIẢNG VIÊN HƯỚNG DẪN:** Trương Ngọc Châu

<br/>

---

*Đà Nẵng, tháng 12 năm 2026*

</div>

---

# LỜI MỞ ĐẦU

Trong những năm gần đây, quá trình chuyển đổi xanh trong lĩnh vực giao thông vận tải đang diễn ra mạnh mẽ trên toàn cầu cũng như tại Việt Nam. Với mục tiêu phát triển đô thị thông minh, thân thiện với môi trường và giảm phát thải khí nhà kính, số lượng phương tiện sử dụng năng lượng điện — bao gồm cả **ô tô điện** và **xe máy điện** — đang gia tăng nhanh chóng tại các đô thị lớn, đặc biệt là thành phố Đà Nẵng. Sự phổ biến của các dòng xe điện hiện đại kéo theo nhu cầu cấp thiết về một hạ tầng năng lượng đồng bộ gồm **mạng lưới trạm sạc điện công cộng** (sạc tiêu chuẩn AC, sạc nhanh DC Fast, sạc siêu nhanh DC Supercharge) và **hệ thống tủ đổi pin nhanh cho xe máy điện**. Để vận hành hiệu quả hạ tầng này, bài toán xây dựng một hệ thống phần mềm quản lý tập trung có khả năng theo dõi trạng thái cổng sạc theo thời gian thực, phân loại dịch vụ theo phương tiện, quản lý ví điện tử, hạch toán hóa đơn minh bạch và hỗ trợ người dùng định vị – dẫn đường tới trạm sạc gần nhất mang ý nghĩa thực tiễn rất lớn.

Xuất phát từ thực tế đó và dựa trên nền tảng kiến thức của hai học phần cốt lõi **Lập trình Hướng đối tượng (OOP)** và **Cấu trúc Dữ liệu & Giải thuật (CTDL & GT)** trong khuôn khổ học phần **PBL2: Dự án Cơ sở Lập trình**, nhóm chúng em lựa chọn thực hiện đề tài: **"Hệ thống Quản lý Trạm sạc và Tủ đổi pin Xe điện (EVC Bách Khoa)"**.

Mục tiêu chính của đồ án bao gồm:
1. Thiết kế và hiện thực hóa đầy đủ kiến trúc phần mềm 3 tầng (`core` – `services` – `ui`) bằng ngôn ngữ **C++11** chuẩn hóa, biên dịch sạch với cờ nghiêm ngặt (`-Wall -Wextra -O2`, 0 cảnh báo).
2. Tự cài đặt từ đầu (*from scratch*) các cấu trúc dữ liệu nền tảng bằng **C++ Template** (`MyVector<T>`, `MyHashMap<V>`, `MyQueue<T>`, `IndexedStore<T, KeyExtractor>`, cùng cơ chế bộ đệm `Dirty-Flag Cache`) và áp dụng có phân tích độ phức tạp các thuật toán trọng tâm (`MergeSort` kết hợp `InsertionSort` cutoff, hàm băm `FNV-1a 32-bit`, `LRU Cache`, `Greedy Nearest`, chuẩn hóa tìm kiếm chuỗi tiếng Việt UTF-8, cắt tỉa vùng nhìn `Viewport Culling`, kẹp biên kép mô phỏng sạc điện, `Haversine` và phép chiếu `Web Mercator`).
3. Vận dụng trọn vẹn các nguyên lý Hướng đối tượng (`OOP1`–`OOP8`): đóng gói, RAII, nạp chồng toán tử, kế thừa nhiều mức, đa hình động trên cả nghiệp vụ lẫn giao diện (`User`, `Vehicle`, `StationBase`, `IScreen`), lập trình tổng quát và xử lý ngoại lệ an toàn giao dịch.
4. Xây dựng ứng dụng Desktop có giao diện đồ họa hiện đại bằng thư viện **Raylib** ở tốc độ mượt **60 FPS**, hỗ trợ tiếng Việt đầy đủ, vận hành **100% thuần bàn phím** (*Keyboard-Only*), kết nối cơ sở dữ liệu quan hệ **Microsoft SQL Server** qua Windows ODBC (`odbc32`) với 7 bảng chuẩn hóa và tích hợp dịch vụ bản đồ, định vị, đồng bộ trạm sạc VinFast/V-Green tại Đà Nẵng cùng chỉ đường thực tế qua **OSRM Routing API**.

Để hoàn thành đồ án này, nhóm chúng em xin gửi lời cảm ơn chân thành và sâu sắc đến thầy **Trương Ngọc Châu** — Giảng viên hướng dẫn học phần PBL2 — đã tận tình định hướng, góp ý chuyên môn và theo sát tiến độ của nhóm trong suốt quá trình thực hiện. Chúng em cũng xin trân trọng cảm ơn quý thầy cô Khoa Công nghệ Thông tin, Trường Đại học Bách Khoa – Đại học Đà Nẵng đã truyền đạt nền tảng kiến thức vững chắc về OOP và CTDL & GT. Dù đã nỗ lực tối đa trong thiết kế, cài đặt và kiểm thử, đồ án khó tránh khỏi những thiếu sót nhất định; nhóm rất mong nhận được ý kiến đóng góp quý báu từ quý thầy cô để hệ thống ngày càng hoàn thiện hơn.

*Đà Nẵng, tháng 12 năm 2026*
**Nhóm sinh viên thực hiện — Nhóm 7**

---

# MỤC LỤC

- **LỜI MỞ ĐẦU**
- **MỤC LỤC**
- **DANH MỤC HÌNH VẼ VÀ BẢNG BIỂU**
- **1. GIỚI THIỆU ĐỀ TÀI**
  - 1.1. Bối cảnh thực tế và bài toán đặt ra
  - 1.2. Mục tiêu và phạm vi đề tài
  - 1.3. Đối tượng sử dụng
  - 1.4. Công nghệ áp dụng và quy mô mã nguồn
- **2. PHÂN TÍCH CHỨC NĂNG HỆ THỐNG**
  - 2.1. Kiến trúc tổng thể 3 tầng (`core` – `services` – `ui`) và cơ chế điều khiển thuần bàn phím
  - 2.2. Phân hệ Quản trị viên (`Admin`)
  - 2.3. Phân hệ Khách hàng (`Customer`)
- **3. THIẾT KẾ CẤU TRÚC DỮ LIỆU**
  - 3.1. Phát biểu bài toán (Đầu vào, Đầu ra và các ràng buộc)
  - 3.2. Phân tích và ứng dụng cấu trúc dữ liệu và thuật toán trong hệ thống
- **4. PHÂN TÍCH HƯỚNG ĐỐI TƯỢNG VÀ TRIỂN KHAI HỆ THỐNG**
  - 4.1. Cấu trúc hệ thống hướng đối tượng (`class`, `object`, `relation`)
  - 4.2. Kết quả
    - 4.2.1. Giao diện chính của chương trình
    - 4.2.2. Kết quả thực thi của chương trình
    - 4.2.3. Nhận xét
- **KẾT LUẬN VÀ HƯỚNG PHÁT TRIỂN**
  - a. Kết luận
  - b. Hướng phát triển
- **TÀI LIỆU THAM KHẢO**

---

# DANH MỤC HÌNH VẼ VÀ BẢNG BIỂU

## Danh mục Hình vẽ

| Ký hiệu | Tên hình vẽ | Chương |
| :---: | :--- | :---: |
| **Hình 2.1** | Sơ đồ kiến trúc 3 tầng (`core` – `services` – `ui`) và kết nối SQL Server / API ngoài | Chương 2 |
| **Hình 2.2** | Biểu đồ Use Case tổng quát của hệ thống EVC Bách Khoa (Admin và Customer) | Chương 2 |
| **Hình 3.1** | Minh họa cơ chế mở rộng mảng động `MyVector<T>` theo chiến lược nhân đôi dung lượng (`cap * 2`) | Chương 3 |
| **Hình 3.2** | Minh họa cấu trúc bảng băm `MyHashMap<V>` (FNV-1a + Separate Chaining) và lớp tổng hợp `IndexedStore<T, KeyExtractor>` | Chương 3 |
| **Hình 3.3** | Minh họa cấu trúc hàng đợi vòng `MyQueue<T>` (Circular Ring Buffer `head`/`tail`) | Chương 3 |
| **Hình 3.4** | Sơ đồ chia để trị `MergeSort` kết hợp `InsertionSort` (`n ≤ 16`) và biểu đồ so sánh độ phức tạp Big-O | Chương 3 |
| **Hình 3.5** | Lưu đồ thuật toán phiên sạc điện (kẹp biên kép pin & số dư) và quy trình đổi pin xe máy điện | Chương 3 |
| **Hình 4.1** | Biểu đồ lớp UML tổng thể hệ thống (`User`, `Vehicle`, `StationBase`, `IScreen`, `Managers`, `Database RAII`) | Chương 4 |
| **Hình 4.2** | Biểu đồ quan hệ thực thể (ERD) cơ sở dữ liệu SQL Server `EVC_System` (7 bảng chuẩn hóa) | Chương 4 |
| **Hình 4.3** | Giao diện Màn hình Đăng nhập (`LoginScreen`) | Chương 4 |
| **Hình 4.4** | Giao diện Tổng quan Quản trị viên (`AdminDashboardScreen`) | Chương 4 |
| **Hình 4.5** | Giao diện Quản lý Trạm sạc, Cổng sạc & Tủ đổi pin (`AdminStationsScreen`) | Chương 4 |
| **Hình 4.6** | Giao diện Bản đồ trạm sạc VinFast Đà Nẵng & chỉ đường OSRM (`AdminMapScreen` / Tab Bản đồ) | Chương 4 |
| **Hình 4.7** | Giao diện Quản lý Khách hàng & Hộp thoại Nạp tiền ví (`AdminCustomersScreen` & `DrawAdminTopupModal`) | Chương 4 |
| **Hình 4.8** | Giao diện Tra cứu & Sắp xếp Hóa đơn toàn hệ thống (`AdminInvoicesScreen`) | Chương 4 |
| **Hình 4.9** | Giao diện Sạc điện thời gian thực của Khách hàng (`CustomerChargingScreen`) | Chương 4 |
| **Hình 4.10** | Giao diện Biên lai Hóa đơn điện tử sau khi dừng sạc / đổi pin (`CustomerReceiptScreen`) | Chương 4 |

## Danh mục Bảng biểu

| Ký hiệu | Tên bảng biểu | Chương |
| :---: | :--- | :---: |
| **Bảng 1.1** | Danh sách tài khoản mẫu khởi tạo sẵn trong cơ sở dữ liệu `EVC_System` | Chương 1 |
| **Bảng 1.2** | Tổng hợp công nghệ sử dụng và cấu trúc phân bổ 18 tệp mã nguồn (10.080 dòng) | Chương 1 |
| **Bảng 2.1** | Bảng hệ thống phím tắt điều khiển 100% thuần bàn phím trên toàn ứng dụng và Bản đồ | Chương 2 |
| **Bảng 3.1** | Tổng hợp các ràng buộc toàn vẹn dữ liệu cấp CSDL SQL Server (`PK`, `FK`, `UNIQUE`, `CHECK`) | Chương 3 |
| **Bảng 3.2** | Danh sách các bảng băm chỉ mục `MyHashMap<V>` được triển khai thực tế trong hệ thống | Chương 3 |
| **Bảng 3.3** | Phân tích tổng hợp độ phức tạp thời gian và không gian của các CTDL và thuật toán cốt lõi | Chương 3 |
| **Bảng 3.4** | So sánh hiệu năng vận hành hệ thống trước và sau khi tối ưu CTDL & Thuật toán | Chương 3 |
| **Bảng 4.1** | Bảng tổng hợp các toán tử nạp chồng (`OOP4 Operator Overloading`) trong dự án | Chương 4 |
| **Bảng 4.2** | Bảng tổng hợp ứng dụng Class Template và Function Template (`OOP7`) trong dự án | Chương 4 |
| **Bảng 4.3** | Đặc tả thuộc tính, phương thức và quan hệ của các lớp nghiệp vụ và hạ tầng chính | Chương 4 |
| **Bảng 4.4** | Bảng hướng dẫn trạng thái màn hình và phím tắt chụp ảnh minh họa giao diện (Hình 4.3 – 4.10) | Chương 4 |
| **Bảng 4.5** | Bảng kịch bản kiểm thử hệ thống và kết quả thực thi thực tế (TC01 – TC12) | Chương 4 |

---

# CHƯƠNG 1. GIỚI THIỆU ĐỀ TÀI

## 1.1. Bối cảnh thực tế và bài toán đặt ra

Cùng với xu hướng chuyển dịch sang giao thông điện hóa tại Việt Nam, thành phố Đà Nẵng là một trong những địa phương tiên phong triển khai mạng lưới trạm sạc xe điện (tiêu biểu là hệ thống VinFast / V-Green phủ rộng tại các khu vực trọng điểm như Đại học Bách Khoa, Công viên APEC – Cầu Rồng, Vincom Plaza, Lotte Mart, Sân bay Quốc tế Đà Nẵng, Biển Mỹ Khê, FPT Complex, KCN Hòa Khánh...) kết hợp cùng mô hình tủ đổi pin nhanh cho xe máy điện.

Tuy nhiên, việc quản lý vận hành đồng thời hai loại hình hạ tầng — **trạm sạc điện có dây** (phục vụ cả ô tô điện và xe máy điện với nhiều chuẩn công suất `AC Standard`, `DC Fast`, `DC Supercharge`) và **tủ đổi pin tự động** (chỉ phục vụ xe máy điện có cơ chế thay pin rời) — đặt ra nhiều yêu cầu nghiệp vụ phức tạp:
- **Theo dõi trạng thái theo thời gian thực:** Phải quản lý chính xác trạng thái từng cổng sạc (`AVAILABLE`, `OCCUPIED`, `MAINTENANCE`), số lượng pin đầy trong mỗi tủ đổi pin và tổng sản lượng điện tiêu thụ trên đồng hồ điện của từng trạm (`ElectricMeter`).
- **Ràng buộc tương thích phương tiện và an toàn tài chính:** Hệ thống phải phân biệt rõ ô tô điện (chỉ được sạc tại trạm sạc, bị từ chối tại tủ đổi pin) với xe máy điện (hỗ trợ cả hai dịch vụ); đồng thời trong quá trình sạc phải kiểm soát đồng thời hai ngưỡng an toàn là dung lượng pin tối đa (100%) và số dư ví điện tử của khách hàng để tự động ngắt sạc, tránh âm ví hoặc sạc quá ngưỡng pin.
- **Định vị, tìm trạm gần nhất và dẫn đường thực tế:** Người lái xe điện cần trực quan hóa vị trí trạm trên bản đồ khu vực TP. Đà Nẵng, biết ngay trạm nào còn cổng trống gần vị trí xuất phát nhất và xem tuyến đường bộ thực tế kèm quãng đường, thời gian di chuyển.
- **Lưu trữ bền vững, toàn vẹn quan hệ và hiệu năng cao:** Mọi thay đổi về khách hàng, số dư ví, trạm sạc, phiên sạc và hóa đơn phải được lưu trữ bền vững trong hệ quản trị cơ sở dữ liệu quan hệ SQL Server có đầy đủ khóa chính/khóa ngoại, đồng thời giữ tốc độ phản hồi giao diện ổn định 60 khung hình/giây (60 FPS).

## 1.2. Mục tiêu và phạm vi đề tài

Đồ án **"Hệ thống Quản lý Trạm sạc và Tủ đổi pin Xe điện (EVC Bách Khoa)"** được xây dựng với phạm vi và mục tiêu cụ thể như sau:
- **Phạm vi nghiệp vụ:** Quản lý đầy đủ vòng đời dữ liệu của 7 thực thể chính gồm Quản trị viên (`Admin`), Khách hàng (`Customer` sở hữu `ElectricCar` hoặc `ElectricMotorbike`), Trạm sạc điện (`ChargingStation`), Cổng sạc (`ChargingPort`), Tủ đổi pin (`SwapStation`), Phiên sạc/đổi pin (`ChargingSession`) và Hóa đơn thanh toán (`Invoice`).
- **Phạm vi địa lý bản đồ:** Chuẩn hóa nghiêm ngặt trong địa bàn TP. Đà Nẵng với hộp bao tọa độ WGS84 $\text{lat} \in [15.965^\circ, 16.165^\circ]$ và $\text{lon} \in [108.100^\circ, 108.295^\circ]$ (`MapService::isInDaNang`), tích hợp sẵn bộ tọa độ đất liền đã xác thực của 13 điểm trạm VinFast/V-Green trọng điểm cùng khả năng đồng bộ bổ sung trực tuyến qua OpenStreetMap Nominatim API.
- **Phạm vi mô phỏng:** Quá trình sạc điện được mô phỏng trực tiếp theo thời gian thực với hệ số tăng tốc **60x** (1 giây thực tương đương 1 phút sạc), giúp kiểm chứng trực quan cơ chế tăng phần trăm pin, sản lượng điện nạp (kWh), chi phí phát sinh và tự động ngắt sạc an toàn.
- **Phạm vi tương tác:** Thiết kế trải nghiệm điều khiển **100% thuần bàn phím** (*Keyboard-Only*), vô hiệu hóa hoàn toàn chuột, trang bị cơ chế định hướng 2D bằng phím mũi tên/`Tab`, khung viền nhận diện phần tử đang chọn (*Keyboard Focus Ring*) và thanh hướng dẫn phím tắt động ở đáy cửa sổ.

## 1.3. Đối tượng sử dụng

Hệ thống phân quyền chặt chẽ thành hai nhóm đối tượng người dùng dựa trên lớp cơ sở trừu tượng `User` và liệt kê `UserRole`:

1. **Quản trị viên (`ROLE_ADMIN` — lớp `Admin`):** Vận hành toàn bộ hệ thống thông qua 5 màn hình chức năng: Tổng quan Dashboard, Quản lý Trạm sạc & Tủ đổi pin (kèm đồng bộ API VinFast Đà Nẵng), Bản đồ trạm sạc, Quản lý Khách hàng & Nạp ví điện tử, Tra cứu & Sắp xếp Hóa đơn toàn hệ thống.
2. **Khách hàng (`ROLE_CUSTOMER` — lớp `Customer`):** Gồm hai nhóm phương tiện là **Ô tô điện** (`ElectricCar`, `vehicleType = 0`) và **Xe máy điện** (`ElectricMotorbike`, `vehicleType = 1`). Khách hàng có thể xem danh sách trạm/tủ pin, mở bản đồ chỉ đường OSRM, thực hiện sạc điện trực tiếp hoặc đổi pin nhanh (đối với xe máy điện), nhận biên lai điện tử, tra cứu lịch sử hóa đơn và tự cập nhật hồ sơ phương tiện/mật khẩu.

**Bảng 1.1:** Danh sách tài khoản mẫu khởi tạo sẵn trong cơ sở dữ liệu `EVC_System` (`Data/init_sqlserver.sql`).

| Vai trò | Mã ID | Tên đăng nhập | Mật khẩu | Phương tiện & Thông số khởi tạo | Số dư ví ban đầu |
| :--- | :---: | :---: | :---: | :--- | :---: |
| Quản trị viên | `A01` | `admin` | `admin123` | Quản trị toàn hệ thống | — |
| Quản trị viên | `A02` | `a` | `a` | Tài khoản kiểm thử nhanh Admin | — |
| Khách hàng (Ô tô) | `C01` | `khach1` | `123` | VinFast VF8 (`43A-12345`, 82.0 kWh, 30% pin) | 6.518.734 VNĐ |
| Khách hàng (Ô tô) | `C02` | `khach2` | `123` | VinFast VF5 Plus (`43A-56789`, 37.2 kWh, 45% pin) | 1.500.000 VNĐ |
| Khách hàng (Xe máy) | `C03` | `xemay1` | `123` | VinFast Evo200 (`43K1-88999`, 3.5 kWh, 20% pin) | 500.000 VNĐ |
| Khách hàng (Xe máy) | `C04` | `xemay2` | `123` | Honda EM1 e (`43D1-66778`, 1.5 kWh, 15% pin) | 350.000 VNĐ |
| Khách hàng (Xe máy) | `C05` | `k` | `k` | Honda EM1 e (`43D1-66778`, 1.5 kWh, 100% pin) | 3.845.538 VNĐ |

## 1.4. Công nghệ áp dụng và quy mô mã nguồn

Hệ thống được xây dựng hoàn toàn bằng C++ thuần chuẩn C++11, không phụ thuộc các framework đồ sộ hay thư viện STL container ở tầng lõi (`std::vector`, `std::unordered_map`, `std::queue` đều được thay thế bằng CTDL tự cài đặt trong `Models.h`).

**Bảng 1.2:** Tổng hợp công nghệ sử dụng và cấu trúc phân bổ 18 tệp mã nguồn thực tế (10.080 dòng mã).

| Thành phần / Tầng | Công nghệ / Tệp mã nguồn | Quy mô (dòng) | Vai trò kỹ thuật trong hệ thống |
| :--- | :--- | :---: | :--- |
| **Điểm vào ứng dụng** | `main.cpp` | 53 | Khởi tạo Managers, nạp SQL Server, cấu hình Raylib (`FLAG_WINDOW_RESIZABLE \| FLAG_MSAA_4X_HINT`, 60 FPS), vòng lặp chính, tự động lưu khi thoát. |
| **Tầng Lõi (`EVC_System/core/`)** | `Models.h`, `Models.cpp` | 1.692 | Cài đặt CTDL Template (`MyVector`, `MyHashMap`, `MyQueue`, `IndexedStore`), thuật toán (`MergeSort`+`InsertionSort`, chuẩn hóa chuỗi tiếng Việt) và các lớp OOP Models. |
| **Tầng Lõi (`EVC_System/core/`)** | `Managers.h`, `Managers.cpp` | 1.031 | Các lớp quản lý nghiệp vụ `UserManager`, `StationManager`, `SessionManager`, `DataManager`, bảng địa danh Đà Nẵng `kDaNangLandmarks[]` và bộ đệm Dirty-Flag. |
| **Tầng Dịch vụ (`EVC_System/services/`)** | `Database.h`, `Database.cpp` | 959 | Kết nối Microsoft SQL Server qua Windows ODBC (`odbc32`), quản lý tài nguyên RAII (`OdbcStmt`, `OdbcTransaction`), Template truy vấn và ngoại lệ `DbException`. |
| **Tầng Dịch vụ (`EVC_System/services/`)** | `MapService.h`, `MapService.cpp` | 1.148 | HTTP/HTTPS Client dùng `winhttp` đa luồng (4 luồng tải Tile + luồng bất đồng bộ cho IP Geolocation, OSM Nominatim, OSRM Routing), cache ổ đĩa `cache/tiles_v3/`, Haversine & Web Mercator. |
| **Tầng Giao diện (`EVC_System/ui/`)** | `Theme.h/.cpp`, `UIComponents.h/.cpp` | 1.484 | Hệ thống thiết kế responsive (chuẩn 1100×630, tỷ lệ co giãn `Scale()`), font Segoe UI tiếng Việt 2 mức atlas (64/128 px), thư viện widget thuần bàn phím (`Button`, `TextBox`, `Table` có Viewport Culling, `Dialog`, `ToastManager`). |
| **Tầng Giao diện (`EVC_System/ui/`)** | `UI.h/.cpp`, `UIAdmin.cpp`, `UICustomer.cpp`, `UIMap.cpp` | 3.713 | Phân cấp đa hình màn hình `IScreen` (9 màn hình), điều phối phím tắt và thanh hướng dẫn động, giao diện Admin, Khách hàng và Bản đồ tương tác. |
| **Tổng cộng** | **18 tệp (`.h` / `.cpp`)** + `Data/*.sql` | **10.080** | Biên dịch bằng `g++ 14.2.0` (MSYS2 MinGW-w64) với `-Wall -Wextra -std=c++11 -O2` đạt **0 lỗi, 0 cảnh báo**. |

---

# CHƯƠNG 2. PHÂN TÍCH CHỨC NĂNG HỆ THỐNG

## 2.1. Kiến trúc tổng thể 3 tầng (`core` – `services` – `ui`) và cơ chế điều khiển thuần bàn phím

### a) Kiến trúc phân tầng (3-Tier Architecture)

Để đảm bảo nguyên lý tách biệt mối quan tâm (*Separation of Concerns*), dễ bảo trì và tránh xung đột ký hiệu giữa thư viện đồ họa Raylib với các header hệ điều hành Windows (`windows.h`, `sql.h`, `winhttp.h`), toàn bộ mã nguồn dự án được tổ chức thành 3 tầng độc lập:

1. **Tầng Lõi (`EVC_System/core/`):** Hoàn toàn không phụ thuộc Raylib hay Windows API. Chứa toàn bộ cấu trúc dữ liệu tổng quát, thuật toán sắp xếp/tìm kiếm, mô hình thực thể OOP (`Models.h/.cpp`) và các bộ điều phối nghiệp vụ (`UserManager`, `StationManager`, `SessionManager`, `DataManager` trong `Managers.h/.cpp`).
2. **Tầng Dịch vụ (`EVC_System/services/`):** Đóng gói toàn bộ tương tác ngoại vi. `Database.cpp` cách ly hoàn toàn Windows ODBC (`odbc32`) để đọc/ghi 7 bảng SQL Server; `MapService.cpp` cách ly hoàn toàn `winhttp` và đa luồng (`std::thread`, `std::mutex`, `std::condition_variable`) để giao tiếp với các dịch vụ bản đồ trực tuyến mà không làm nghẽn luồng vẽ 60 FPS.
3. **Tầng Giao diện (`EVC_System/ui/`):** Sử dụng thư viện **Raylib** để dựng giao diện đồ họa co giãn theo tỷ lệ cửa sổ (`Theme::Scale()`), nhận sự kiện bàn phím thuần túy qua `UIComponents.cpp` và ủy quyền mọi thao tác xử lý nghiệp vụ về tầng Lõi qua tham chiếu `UserManager& um`, `StationManager& sm`, `SessionManager& sem` trong `AppUI`.

**Hình 2.1:** Sơ đồ kiến trúc 3 tầng (`core` – `services` – `ui`) và kết nối SQL Server / API ngoài.

```mermaid
flowchart TB
    MAIN["main.cpp (Khoi tao Managers, Raylib 60 FPS MSAA 4x, AutoSave khi thoat)"]

    subgraph UI_LAYER["Tang Giao dien (EVC_System/ui - Raylib 100% Ban phim)"]
        direction LR
        APPUI["AppUI va Phan cap IScreen (UI.h/.cpp)"]
        UISCR["UIAdmin.cpp / UICustomer.cpp / UIMap.cpp"]
        UICOMP["UIComponents (Focus 2D, Table Culling, Toast) va Theme (Segoe UI)"]
        APPUI --- UISCR
        APPUI --- UICOMP
    end

    subgraph CORE_LAYER["Tang Loi Nghiep vu & CTDL (EVC_System/core - Thuan C++11)"]
        direction LR
        MGRS["Managers (UserManager, StationManager, SessionManager, DataManager)"]
        MODELS["OOP Models (User, Vehicle, StationBase, Session, Invoice)"]
        DSA["CTDL & Thuat toan (MyVector, MyHashMap, MyQueue, IndexedStore, MergeSort)"]
        MGRS --> MODELS
        MGRS --> DSA
    end

    subgraph SVC_LAYER["Tang Dich vu Ngoai vi (EVC_System/services - Cach ly Windows API)"]
        direction LR
        DBSVC["Database.h/.cpp (ODBC odbc32, OdbcStmt RAII, OdbcTransaction, DbException)"]
        MAPSVC["MapService.h/.cpp (WinHTTP da luong, 4 Tile Workers, Haversine, Web Mercator)"]
    end

    subgraph EXT_SYS["He thong Luu tru & API Ngoai"]
        direction LR
        SQLSRV[("Microsoft SQL Server EVC_System (7 bang chuan hoa)")]
        DISKCACHE[("Bo dem o dia cache/tiles_v3/ va cache/tiles_png/")]
        APIS["External APIs (Esri/OSM Tiles, ip-api.com, Nominatim OSM, OSRM Routing)"]
    end

    MAIN --> APPUI
    MAIN --> MGRS
    UI_LAYER -->|"Goi nghiep vu & doc Cache O(1)"| CORE_LAYER
    UISCR -->|"Poll su kien bat dong bo"| MAPSVC
    MGRS -->|"Doc/Ghi Transaction ACID"| DBSVC
    MGRS -->|"Dong bo toa do & API"| MAPSVC
    DBSVC -->|"ODBC Driver 17/18"| SQLSRV
    MAPSVC -->|"Doc/Luu tile offline"| DISKCACHE
    MAPSVC -->|"HTTPS/HTTP Keep-Alive"| APIS
```

### b) Cơ chế điều khiển 100% thuần bàn phím (Keyboard-Only Engine)

Khác với các ứng dụng GUI thông thường phụ thuộc chuột, `UIComponents.cpp` vô hiệu hóa hoàn toàn sự kiện chuột (`MouseIn()` và `Clicked()` chỉ phản hồi trạng thái kích hoạt bằng bàn phím) và xây dựng một bộ máy điều hướng không gian 2D gồm các thành phần:
- **Đăng ký nút điều hướng (`FocusNode`):** Trong mỗi khung hình (`UI::BeginFrame()` đến `UI::EndFrame()`), mọi thành phần tương tác (`Button`, `TextBox`, `Checkbox`, `NavItem`, `SortButton`, thẻ trạm bản đồ) đăng ký vào danh sách `g_nodes` kèm tọa độ hình chữ nhật `rect`, mã băm định danh ổn định theo nội dung cuộn `hashWidgetId()` và ngữ cảnh vùng cuộn `scrollPtr`/`clipView`.
- **Thuật toán chọn mục tiêu 2D (`findSpatialTarget`):** Khi nhấn phím mũi tên `↑`/`↓`/`←`/`→`, hệ thống duyệt các nút nằm đúng bán phẳng theo hướng di chuyển và tối thiểu hóa hàm khoảng cách có trọng số phạt lệch trục phụ:
  - Theo trục ngang ($dirX \neq 0$): $\text{score} = |\Delta x| + w_y \cdot |\Delta y|$, với $w_y = 0.8$ nếu hai widget giao nhau theo chiều dọc (`overlapY`) và $w_y = 3.2$ nếu lệch hàng.
  - Theo trục dọc ($dirY \neq 0$): $\text{score} = |\Delta y| + w_x \cdot |\Delta x|$, với $w_x = 0.7$ nếu giao nhau theo chiều ngang (`overlapX`) và $w_x = 2.6$ nếu lệch cột.
- **Viền sáng nhận diện (`drawFocusRing`) & Tự động cuộn (`autoScrollToNode`):** Phần tử đang được chọn luôn hiển thị viền kép phát sáng nhịp điệu (*pulse*) màu xanh dương (trên nền sáng) hoặc vàng nổi bật (trên nền tối). Nếu phần tử nằm ngoài vùng nhìn của `ScrollArea`, con trỏ cuộn tự động dịch chuyển mượt theo để đảm bảo phần tử luôn hiển thị rõ ràng.
- **Hỗ trợ nhập liệu tiếng Việt & Clipboard:** `TextBox` hỗ trợ đầy đủ `Ctrl + C`, `Ctrl + V`, `Ctrl + Backspace` xóa nhanh, xóa lùi đúng ranh giới ký tự UTF-8 nhiều byte (`utf8PopBack`) để gõ tiếng Việt mượt mà với UniKey/EVKey.

**Bảng 2.1:** Hệ thống phím tắt điều khiển 100% thuần bàn phím trên toàn ứng dụng và Bản đồ.

| Nhóm thao tác | Phím tắt | Chức năng thực tế trong mã nguồn (`UIComponents.cpp`, `UI.cpp`, `UIMap.cpp`) |
| :--- | :---: | :--- |
| **Điều hướng chung** | `↑` `↓` `←` `→` | Di chuyển Focus theo không gian 2D giữa nút bấm, ô nhập, menu, danh sách và bảng. |
| **Điều hướng tuần tự** | `Tab` / `Shift + Tab` | Chuyển Focus tuần tự đến phần tử tiếp theo / trước đó trong `g_nodes`. |
| **Kích hoạt & Nhập liệu** | `Enter` / `Space` | Kích hoạt nút đang chọn, bật/tắt checkbox, mở chi tiết trạm; trong `TextBox`, `Enter` để xác nhận biểu mẫu. |
| **Soạn thảo ô nhập** | `Ctrl + Backspace`, `Ctrl + C/V` | Xóa toàn bộ nội dung ô nhập / Sao chép và dán văn bản UTF-8. |
| **Cuộn danh sách & Bảng** | `PgUp` / `PgDn`, `Ctrl + ↑/↓`, `Home` / `End` | Cuộn nhanh theo trang, cuộn từng bước 60px, hoặc nhảy về đầu/cuối danh sách trong `UI::ScrollArea`. |
| **Chuyển màn hình Admin** | `F1` – `F5` | Chuyển nhanh: `F1` Tổng quan, `F2` Trạm sạc & Đổi pin, `F3` Bản đồ, `F4` Khách hàng, `F5` Hóa đơn. |
| **Chuyển tab Khách hàng** | `F1` – `F4` | Chuyển nhanh: `F1` Trạm sạc & Đổi pin, `F2` Bản đồ & Chỉ đường, `F3` Lịch sử hóa đơn, `F4` Tài khoản & Xe. |
| **Hệ thống & Hộp thoại** | `F10` / `Esc` | `F10`: Mở hộp thoại xác nhận Đăng xuất; `Esc`: Đóng hộp thoại/form hoặc hủy chế độ đặt vị trí. |
| **Bản đồ — Di chuyển & Zoom** | `W`/`A`/`S`/`D`, `+`/`-` | Di chuyển vùng nhìn bản đồ (tốc độ `460 px/s`) và phóng to/thu nhỏ từ mức `Z11` đến `Z17`. |
| **Bản đồ — Tiện ích nhanh** | `[`/`]`, `L`, `N`, `P` | `[`/`]`: Chuyển trạm trước/sau; `L`: Định vị IP; `N`: Tìm trạm trống gần nhất; `P`: Bật tâm ngắm đặt vị trí (`↑↓←→`/`WASD` + `Enter`). |

## 2.2. Phân hệ Quản trị viên (`Admin`)

Phân hệ Quản trị viên được hiện thực hóa qua lớp nền `AdminScreenBase` cùng 5 lớp màn hình con trong `UI.cpp` và `UIAdmin.cpp`, chia sẻ thanh điều hướng bên trái (`DrawAdminSidebar`) và thanh tiêu đề (`DrawAdminHeader`):

1. **Tổng quan hệ thống (`AdminDashboardScreen` — `F1`):**
   - Hiển thị 4 thẻ chỉ số KPI thời gian thực: *Cổng sạc trống (`avail / totalPorts`)*, *Đang sạc (`occ`)*, *Tổng khách hàng*, và *Tổng doanh thu (`sem.getTotalRevenue()` — tra cứu $O(1)$)*.
   - Hiển thị lưới 4 cột trực quan hóa trạng thái từng cổng sạc (mã cổng, loại trụ, công suất, đơn giá hoặc tên khách hàng đang sạc) và từng tủ đổi pin (tỷ lệ pin đầy/tổng ngăn, phí đổi pin) với mã màu trực quan (xanh lá: Trống, đỏ: Đang sạc, cam: Bảo trì).
2. **Quản lý Trạm sạc, Cổng sạc & Tủ đổi pin (`AdminStationsScreen` — `F2`):**
   - **Đồng bộ API VinFast / V-Green tại Đà Nẵng:** Nhấn nút *"Đồng bộ API VinFast"* → gọi bất đồng bộ `MapService::requestVinFastStationsAsync()`. Sau khi nhận dữ liệu, `StationManager::syncStationsFromApi()` tự động loại bỏ các trạm nằm ngoài địa bàn Đà Nẵng (trừ trạm có cổng đang sạc), cập nhật tọa độ chuẩn trên đất liền theo `kDaNangLandmarks[]`, bổ sung các điểm mới từ OpenStreetMap Nominatim và tự động khởi tạo từ 2 đến 4 cổng sạc (`AC Standard 22kW`, `DC Fast 60kW`, `Supercharge 150kW/250kW`), sau đó tự lưu SQL Server.
   - **Quản lý Trạm sạc & Cổng sạc thủ công:** Thêm/sửa/xóa trạm sạc (`STxx`), thêm cổng sạc (`Pxx`) với 3 loại công suất mẫu, chỉnh sửa đơn giá điện (VNĐ/kWh), chuyển đổi trạng thái giữa `AVAILABLE` và `MAINTENANCE`. Hệ thống tự động khóa thao tác sửa giá/bảo trì/xóa đối với cổng đang `OCCUPIED` và chặn xóa trạm đang có xe sạc.
   - **Quản lý Tủ đổi pin xe máy (`SwapStation`):** Thêm/sửa/xóa tủ đổi pin (`SWxx`) với số ngăn và phí đổi pin tùy chỉnh; thao tác *"Nạp đầy pin"* (`restockSwapStation`) đưa toàn bộ ngăn về trạng thái đầy pin ngay lập tức.
3. **Bản đồ trạm sạc (`AdminMapScreen` — `F3`):**
   - Tái sử dụng hoàn toàn panel bản đồ tương tác `DrawStationMapPanel(..., isAdmin = true)` kèm nút *"Đồng bộ API VinFast"* và chú thích đầy đủ 4 trạng thái (Trống, Bận, Bảo trì, Đổi pin), giúp quản trị viên giám sát độ phủ hạ tầng trực quan trên địa bàn TP. Đà Nẵng và chuyển nhanh về màn hình cấu hình trạm.
4. **Quản lý Khách hàng & Nạp tiền ví (`AdminCustomersScreen` — `F4`):**
   - Tìm kiếm tức thì theo tên, số điện thoại, biển số xe hoặc mã khách hàng không phân biệt dấu tiếng Việt (`Algorithm::containsText`).
   - Sắp xếp danh sách khách hàng theo số dư ví tăng/giảm dần bằng `MergeSort + InsertionSort` (`um.sortCustomersByBalance`).
   - Thêm mới khách hàng (kiểm tra trùng tên đăng nhập trong $O(1)$ qua `usernameExists`, chọn loại phương tiện Ô tô điện / Xe máy điện), chỉnh sửa hồ sơ & đặt lại mật khẩu, xóa khách hàng có kiểm tra an toàn (từ chối xóa nếu khách đang có phiên sạc hoạt động hoặc đã phát sinh lịch sử phiên/hóa đơn — kiểm tra $O(1)$ qua `customerHistorySet`).
   - **Hộp thoại Nạp tiền ví (`DrawAdminTopupModal`):** Hỗ trợ nạp nhanh 4 mệnh giá phổ biến (`+50.000`, `+100.000`, `+200.000`, `+500.000 VNĐ`) hoặc nhập số tiền dương tùy ý, cập nhật số dư và đồng bộ SQL Server tức thì.
5. **Quản lý Hóa đơn & Thanh toán (`AdminInvoicesScreen` — `F5`):**
   - Hiển thị toàn bộ hóa đơn phát sinh từ cả phiên sạc và đổi pin (mã hóa đơn, khách hàng, trạm/cổng, điện năng kWh, tổng tiền, thời gian lập) bằng bảng có cắt tỉa vùng nhìn `UI::Table`.
   - Lọc theo mã hóa đơn, tên/mã khách hàng hoặc tên trạm; sắp xếp theo 4 tiêu chí (*Tiền tăng*, *Tiền giảm*, *Mới nhất*, *Cũ nhất*) thông qua bản sao bộ nhớ đệm `getInvoicesForDisplay()` nhằm giữ nguyên thứ tự gốc của mảng `invoices`.

## 2.3. Phân hệ Khách hàng (`Customer`)

Phân hệ Khách hàng gồm màn hình chính đa tab `CustomerMenuScreen` (4 tab chuyển nhanh bằng `F1`–`F4`), màn hình sạc trực tiếp `CustomerChargingScreen` và màn hình biên lai `CustomerReceiptScreen` trong `UICustomer.cpp` và `UIMap.cpp`:

1. **Tra cứu Trạm sạc & Tủ đổi pin (`F1`, `customerTab == 0`):**
   - Hiển thị 3 thẻ tổng quan cá nhân: *Phương tiện đăng ký*, *Mức pin hiện tại (% và kWh)* và *Số dư ví điện tử*.
   - **Mục I — Hệ thống trạm sạc điện:** Cho phép khách hàng chọn bất kỳ cổng sạc đang `AVAILABLE` và nhấn *"Bắt đầu sạc"* (yêu cầu pin $< 99.9\%$ và số dư ví $\ge 10.000\text{ VNĐ}$), hoặc nhấn *"Chỉ đường"* để chuyển sang Bản đồ và tự động tính tuyến đường OSRM tới trạm đó.
   - **Mục II — Hệ thống tủ đổi pin nhanh:** Cho phép nhấn *"Đổi pin ngay"* tại tủ còn pin sẵn sàng. Hệ thống kiểm tra đa hình `sw->isVehicleSupported(*c->getVehicle())`: chấp nhận xe máy điện (`ElectricMotorbike`), từ chối và thông báo rõ ràng đối với ô tô điện (`ElectricCar`). Khi hợp lệ, pin xe tăng ngay lên 100%, trừ phí cố định (`swapFee`), giảm 1 pin đầy trong tủ, cộng dồn đồng hồ điện, ghi nhận phiên `SWP_...` + hóa đơn `INV_...` và chuyển sang màn hình Biên lai.
2. **Bản đồ & Chỉ đường thời gian thực (`F2`, `customerTab == 3`):**
   - Tự động định vị người dùng khi khởi động qua `ip-api.com` (nếu nằm ngoài Đà Nẵng sẽ mặc định xuất phát tại *ĐH Bách Khoa Đà Nẵng*, `16.075016, 108.152724`), đồng thời cho phép đặt điểm xuất phát tùy ý bằng tâm ngắm đỏ bàn phím (`P`).
   - Hiển thị danh sách trạm ở cột phải đã sắp xếp theo khoảng cách đường chim bay **Haversine**, hỗ trợ tìm kiếm không dấu, vẽ tuyến đường bộ thực tế bằng **OSRM Routing API** (có đường nét đứt Haversine dự phòng khi mất mạng) kèm quãng đường (`km`) và thời gian di chuyển (`phút`).
   - Hỗ trợ nhấn **"Bắt đầu sạc ngay"** (tự chọn cổng trống đầu tiên của trạm) hoặc **"Đổi pin ngay tại tủ này"** ngay trên thẻ chi tiết bản đồ.
3. **Màn hình Sạc điện thời gian thực (`CustomerChargingScreen`) & Biên lai (`CustomerReceiptScreen`):**
   - Theo dõi trực tiếp thanh tiến trình % pin, thời gian sạc mô phỏng 60x, điện năng đã nạp/còn thiếu (kWh), chi phí tạm tính và số dư ví.
   - Hỗ trợ khách hàng chủ động nhấn *"DỪNG SẠC & THANH TOÁN"* hoặc để hệ thống **tự động ngắt sạc an toàn** khi pin đạt 100% hoặc chi phí chạm mức số dư ví.
   - Sau khi kết thúc phiên, tự động giải phóng cổng sạc về `AVAILABLE`, cập nhật pin/số dư ví/đồng hồ điện trạm, lưu SQL Server và hiển thị **Biên lai hóa đơn điện tử** ghi rõ lý do dừng sạc (`receiptStopReason`).
4. **Lịch sử hóa đơn (`F3`, `customerTab == 1`) & Tài khoản phương tiện (`F4`, `customerTab == 2`):**
   - Tra cứu toàn bộ lịch sử hóa đơn cá nhân sắp xếp mới nhất lên đầu, gắn nhãn `(Mới nhất)` chính xác bằng `sem.getLastInvoice(c->getId())`.
   - Tự cập nhật họ tên, số điện thoại, biển số, dòng xe, dung lượng pin (kWh), phần trăm pin hiện tại, chuyển đổi loại xe (Ô tô điện / Xe máy điện — tự động tái tạo đối tượng đa hình `Vehicle*`) và đổi mật khẩu có kiểm tra mật khẩu cũ.

**Hình 2.2:** Biểu đồ Use Case tổng quát của hệ thống EVC Bách Khoa (Admin và Customer).

```mermaid
flowchart LR
    ADMIN(("Quan tri vien (Admin)"))
    CUST(("Khach hang (Customer)"))
    API(("External APIs (OSM / OSRM / IP)"))
    DB(("SQL Server ODBC"))

    subgraph SYS["He thong Quan ly Tram sac & Tu doi pin Xe dien (EVC Bach Khoa)"]
        UC_LOGIN(["Dang nhap / Dang xuat (Xac thuc O1)"])
        UC_DASH(["Xem Dashboard KPI & Luoi trang thai"])
        UC_STATION(["Quan ly Tram sac, Cong sac & Tu doi pin"])
        UC_SYNC(["Dong bo mang luoi VinFast Da Nang"])
        UC_CUST(["Quan ly Khach hang & Nap tien vi"])
        UC_ALLINV(["Tra cuu, Loc & Sap xep Hoa don he thong"])
        UC_MAP(["Xem Ban do, Dinh vi IP, Dat tam ngam & Chi duong OSRM"])
        UC_CHARGE(["Sac dien thoi gian thuc 60x & Tu ngat an toan"])
        UC_SWAP(["Doi pin nhanh (Chi danh cho Xe may dien)"])
        UC_MYINV(["Xem Bien lai & Lich su hoa don ca nhan"])
        UC_PROF(["Cap nhat Ho so phuong tien & Doi mat khau"])
    end

    ADMIN --> UC_LOGIN
    ADMIN --> UC_DASH
    ADMIN --> UC_STATION
    ADMIN --> UC_SYNC
    ADMIN --> UC_CUST
    ADMIN --> UC_ALLINV
    ADMIN --> UC_MAP

    CUST --> UC_LOGIN
    CUST --> UC_MAP
    CUST --> UC_CHARGE
    CUST --> UC_SWAP
    CUST --> UC_MYINV
    CUST --> UC_PROF

    UC_SYNC -.->|"include"| API
    UC_MAP -.->|"include"| API
    UC_CHARGE -.->|"tu dong lap"| UC_MYINV
    UC_SWAP -.->|"tu dong lap"| UC_MYINV
    UC_STATION -.->|"luu ACID"| DB
    UC_CUST -.->|"luu ACID"| DB
    UC_MYINV -.->|"luu ACID"| DB
```


---

# CHƯƠNG 3. THIẾT KẾ CẤU TRÚC DỮ LIỆU

## 3.1. Phát biểu bài toán

### a) Mô tả Đầu vào (Input)

Hệ thống tiếp nhận và xử lý bốn nhóm dữ liệu đầu vào chính:
1. **Cấu hình kết nối và dữ liệu bền vững từ cơ sở dữ liệu SQL Server:**
   - Tệp cấu hình `Data/db_config.txt` chứa thông số `Server` (mặc định `.\SQLEXPRESS`), `Database` (`EVC_System`), `Trusted_Connection`, `Uid`/`Pwd`, `Driver`.
   - Tập bản ghi từ 7 bảng chuẩn hóa: `dbo.Admins`, `dbo.Customers`, `dbo.Stations`, `dbo.Ports`, `dbo.SwapStations`, `dbo.Sessions`, `dbo.Invoices`.
2. **Dữ liệu tương tác từ bàn phím người dùng (60 FPS):**
   - Thông tin xác thực đăng nhập (`username`, `password`).
   - Dữ liệu biểu mẫu quản trị: thông tin trạm sạc (`name`, `address`), cổng sạc (`PortType`, `powerKW`, `pricePerKWh`, `PortStatus`), tủ đổi pin (`totalSlots`, `swapFee`), hồ sơ khách hàng (`name`, `phone`, `licensePlate`, `carModel`, `batteryCapacity`, `batteryPercent`, `vehicleType`, `balance`), số tiền nạp ví, từ khóa tìm kiếm tiếng Việt có dấu hoặc không dấu và tiêu chí sắp xếp.
   - Lệnh điều khiển dịch vụ của khách hàng: chọn cổng bắt đầu/dừng sạc, chọn tủ đổi pin, lệnh di chuyển/phóng to/đặt tâm ngắm bản đồ.
3. **Dữ liệu từ các dịch vụ API trực tuyến (`MapService.cpp` qua `winhttp`):**
   - Tọa độ định vị IP dạng JSON từ `ip-api.com`.
   - Danh sách trạm sạc VinFast/V-Green dạng JSON từ `nominatim.openstreetmap.org` kết hợp bộ 13 điểm tọa độ chuẩn trên đất liền TP. Đà Nẵng (`kDaNangLandmarks[]`).
   - Tuyến đường bộ dạng GeoJSON (`distance`, `duration`, mảng tọa độ `[lon, lat]`) từ `router.project-osrm.org`.
   - Ảnh bản đồ nền 256×256 px (PNG/JPEG) từ máy chủ Esri ArcGIS World Street Map, Google Road CDN (`mt0..mt3`) hoặc OpenStreetMap Tile Server.

### b) Mô tả Đầu ra (Output)

1. **Đầu ra đồ họa trực quan thời gian thực (60 FPS qua Raylib):**
   - Các bảng dữ liệu phân trang ảo (*Viewport Culling*), thẻ thống kê KPI Dashboard, lưới trạng thái cổng sạc và tủ đổi pin.
   - Bản đồ nền TP. Đà Nẵng kèm ghim trạng thái màu theo đa hình `StationBase`, tuyến đường bộ OSRM, thông số khoảng cách (`km`) và thời gian dự kiến (`phút`).
   - Màn hình giám sát phiên sạc thời gian thực (% pin, kWh đã nạp, chi phí tạm tính, số dư ví), Biên lai hóa đơn điện tử (`CustomerReceiptScreen`) và chuỗi thông báo nổi `ToastManager`.
2. **Đầu ra lưu trữ bền vững:**
   - Đồng bộ toàn bộ 7 bảng xuống **Microsoft SQL Server** trong một giao dịch nguyên tử (`OdbcTransaction`) đảm bảo tính chất ACID mỗi khi phát sinh thay đổi (`autoSave()`) và khi đóng ứng dụng (`main.cpp`).
   - Lưu bộ đệm ảnh bản đồ xuống ổ đĩa `cache/tiles_v3/` (hoặc `cache/tiles_png/`) phục vụ hiển thị tức thì và vận hành ngoại tuyến (*offline*).

### c) Ràng buộc nghiệp vụ và Ràng buộc toàn vẹn dữ liệu

Để dữ liệu luôn nhất quán từ bộ nhớ RAM đến tầng lưu trữ SQL Server, hệ thống thiết lập hai lớp ràng buộc song song:
- **Ràng buộc nghiệp vụ tại tầng Lõi (`Managers.cpp`):**
  1. Tên đăng nhập (`username`) phải là duy nhất trên cả hai tập `Admin` và `Customer` (`UserManager::usernameExists` — $O(1)$).
  2. Mỗi khách hàng tại một thời điểm chỉ có tối đa 01 phiên sạc đang hoạt động (`activeCustIndex`).
  3. Để bắt đầu sạc điện, cổng phải ở trạng thái `AVAILABLE`, pin xe $< 99.9\%$ và số dư ví $\ge 10.000\text{ VNĐ}$.
  4. Chỉ phương tiện `ElectricMotorbike` (`canSwapBattery() == true`) mới được phép đổi pin tại `SwapStation`; `ElectricCar` bị từ chối ở cấp đa hình (`sw->isVehicleSupported(*c->getVehicle())`).
  5. Không cho phép xóa trạm sạc đang có cổng `OCCUPIED`, không cho phép xóa/bảo trì/sửa giá cổng đang `OCCUPIED`, và không cho phép xóa khách hàng đang sạc hoặc đã có lịch sử phiên/hóa đơn (`hasCustomerHistory`).
  6. Sắp xếp hóa đơn hiển thị chỉ thực hiện trên bản sao `cachedDisplayInvoices`, tuyệt đối không làm xáo trộn thứ tự gốc của danh sách `invoices` và kết quả `getLastInvoice(customerId)`.
- **Ràng buộc toàn vẹn tại tầng CSDL (`Data/init_sqlserver.sql` & `Data/apply_constraints.sql`):**

**Bảng 3.1:** Tổng hợp các ràng buộc toàn vẹn dữ liệu cấp CSDL SQL Server trên 7 bảng.

| Bảng SQL Server | Khóa chính (`PK`) & Duy nhất (`UQ`) | Khóa ngoại (`FK`) | Ràng buộc miền giá trị (`CHECK`) tiêu biểu |
| :--- | :--- | :--- | :--- |
| `dbo.Admins` | `PK(id)`, `UQ(username)` | — | `id`, `username`, `password` không rỗng |
| `dbo.Customers` | `PK(id)`, `UQ(username)` | — | `batteryCapacity > 0`, `balance >= 0`, `batteryPercent ∈ [0, 100]`, `vehicleType ∈ {0, 1}` |
| `dbo.Stations` | `PK(stationId)` | — | `stationId`, `name` không rỗng, `totalKWh >= 0` |
| `dbo.Ports` | `PK(stationId, portId)` | `FK(stationId) → Stations(stationId)` (`ON DELETE/UPDATE CASCADE`) | `type ∈ {0, 1, 2}`, `powerKW > 0`, `status ∈ {0, 1, 2}`, `pricePerKWh >= 0`, `status <> 1 OR currentSessionId <> ''` |
| `dbo.SwapStations` | `PK(stationId)` | — | `totalSlots > 0`, `availableBatteries ∈ [0, totalSlots]`, `swapFee > 0`, `totalKWh >= 0` |
| `dbo.Sessions` | `PK(sessionId)` | `FK(customerId) → Customers(id)` (`ON DELETE/UPDATE CASCADE`) | `startTime > 0`, `energyKWh >= 0`, `cost >= 0`, `(isActive=1 AND endTime=0) OR (isActive=0 AND endTime >= startTime)` |
| `dbo.Invoices` | `PK(invoiceId)`, `UQ(sessionId)` | `FK(sessionId) → Sessions(sessionId)` (`CASCADE`), `FK(customerId) → Customers(id)` | `totalAmount >= 0`, `date > 0` |

---

## 3.2. Phân tích và ứng dụng cấu trúc dữ liệu và thuật toán trong hệ thống

### 3.2.1. Các cấu trúc dữ liệu tự cài đặt (*from scratch* trong `core/Models.h`)

#### 1. Mảng động `MyVector<T>` (*Dynamic Array*)

- **Cấu trúc lưu trữ:** Sử dụng 3 thuộc tính `private` gồm con trỏ vùng nhớ liên tiếp `T* data`, số phần tử hiện hành `size_t count` và sức chứa đã cấp phát `size_t cap`. Lớp cài đặt đầy đủ **Rule of Three** (hàm tạo sao chép sâu, toán tử gán sao chép sâu và hàm hủy `delete[] data`) để tránh lỗi *shallow copy* hoặc rò rỉ bộ nhớ, đặc biệt khi `T` là `Customer` (có con trỏ `Vehicle*`) hoặc `ChargingStation` (lồng `MyVector<ChargingPort>`).
- **Cơ chế mở rộng & phân tích chi phí khấu hao (*Amortized Analysis*):** Khi gọi `push_back(item)` mà `count >= cap`, hàm `reserve(nextCap)` cấp phát mảng mới có sức chứa `nextCap = (cap == 0) ? 8 : (cap * 2)`, sao chép `count` phần tử sang vùng nhớ mới và giải phóng mảng cũ.
  - Xét chuỗi $n$ phép `push_back` liên tiếp từ mảng rỗng với ngưỡng khởi đầu $c_0 = 8$: tổng số phép sao chép do mở rộng xảy ra tại các kích thước $8, 16, 32, \dots, 2^k < n$ là:
  $$T_{\text{copy}}(n) = \sum_{j=3}^{\lfloor \log_2 n \rfloor} 2^j < 2n$$
  - Cộng với $n$ phép ghi phần tử mới, tổng chi phí cho $n$ thao tác là $T(n) < 3n = O(n)$, suy ra chi phí khấu hao trung bình cho mỗi lần `push_back` là:
  $$T_{\text{amortized}} = \frac{T(n)}{n} < 3 = O(1)$$
- **Lý do lựa chọn và ứng dụng:** Vùng nhớ liền kề giúp tận dụng tối đa bộ nhớ đệm CPU (*cache locality*) khi duyệt danh sách trạm, cổng, khách hàng, hóa đơn ở 60 FPS; truy cập ngẫu nhiên `operator[]` đạt $O(1)$, kiểm tra biên an toàn `at()` ném ngoại lệ `std::out_of_range`, hỗ trợ con trỏ iterator `begin()`/`end()` tương thích vòng lặp `range-based for` của C++11.

**Hình 3.1:** Minh họa cơ chế mở rộng mảng động `MyVector<T>` theo chiến lược nhân đôi dung lượng (`cap * 2`).

```mermaid
flowchart TB
    subgraph S1["Buoc 1: Mang day (count = 8, cap = 8)"]
        direction LR
        A0["[0]"] --- A1["[1]"] --- A2["[2]"] --- A3["[3]"] --- A4["[4]"] --- A5["[5]"] --- A6["[6]"] --- A7["[7]"]
    end

    CHECK{"push_back(x): count >= cap ?"}

    subgraph S2["Buoc 2: reserve(cap * 2 = 16) -> Cap phat moi, sao chep 8 phan tu & delete[] cu"]
        direction LR
        B0["[0..7]: Da sao chep (8 phan tu)"] --- B8["[8]: Phan tu moi x"] --- B9["[9..15]: 7 o trong du phong"]
    end

    RESULT["Ket qua: count = 9, cap = 16 -> Chi phi khau hao Amortized O(1)"]

    S1 --> CHECK
    CHECK -->|"Dung (8 >= 8)"| S2
    S2 --> RESULT
```

#### 2. Bảng băm nối kết `MyHashMap<V>` (*Hash Table + Separate Chaining*)

- **Cấu trúc tổ chức bộ nhớ:** Sử dụng mảng động các con trỏ đầu danh sách liên kết đơn `HashNode** buckets` (khởi tạo mặc định `bucketCount = 32`, tối thiểu 8), trong đó mỗi nút `HashNode` lưu bộ ba `(string key, V value, HashNode* next)`.
- **Hàm băm `FNV-1a 32-bit` (`fnv1aHash`):** Áp dụng chuẩn *Fowler–Noll–Vo* biến thể 1a với giá trị khởi tạo `offset_basis = 2166136261u` (`0x811C9DC5`) và số nguyên tố băm `FNV_prime = 16777619u` (`0x01000193`):
  $$h_0 = 2166136261, \qquad h_{i+1} = \big((h_i \oplus \text{byte}_i) \times 16777619\big) \bmod 2^{32}$$
  Chỉ số bucket được xác định bởi $\text{idx} = h(key) \bmod \text{bucketCount}$.
- **Xử lý đụng độ & Tự động băm lại (*Rehashing*):** Các khóa trùng chỉ số bucket được chèn vào đầu danh sách liên kết đơn tại `buckets[idx]` (*Separate Chaining*). Trước mỗi thao tác thêm mới (`put` hoặc `operator[]`), hệ thống kiểm tra điều kiện hệ số tải bằng phép nhân nguyên chính xác không cần số thực:
  $$(\text{itemCount} + 1) \times 4 > \text{bucketCount} \times 3 \iff \alpha = \frac{n + 1}{m} > 0.75$$
  Khi vượt ngưỡng, `rehash(bucketCount * 2)` nhân đôi số bucket và **tái sử dụng trực tiếp các nút `HashNode*` hiện có** (chỉ nối lại con trỏ `next`, không cấp phát/hủy nút mới), giảm đáng kể chi phí cấp phát bộ nhớ động.

#### 3. Kho dữ liệu lập chỉ mục tổng hợp `IndexedStore<T, KeyExtractor>`

- **Thiết kế kết hợp CTDL + OOP7 Template:** Trong một hệ thống quản lý, mỗi thực thể vừa cần **duyệt tuần tự nhanh** (để hiển thị lên bảng/bản đồ và lưu CSDL) vừa cần **tra cứu tức thì theo mã khóa chính** (`id`, `stationId`, `sessionId`). `IndexedStore<T, KeyExtractor>` đóng gói song song `MyVector<T> items` và `MyHashMap<size_t> idIndex` (ánh xạ `key → chỉ số trong items`) cùng functor trích xuất khóa `KeyExtractor keyOf`.
- **Bảo toàn bất biến chỉ mục (*Index Invariant*):** Mọi thao tác biến đổi dữ liệu đều duy trì bất biến:
  $$\forall i \in [0, \text{items.size}() - 1]: \quad \text{idIndex}[\text{keyOf}(\text{items}[i])] = i$$
  - `add(item)`: đẩy vào cuối `items` ($O(1)$ khấu hao) và ghi `idIndex.put(keyOf(item), items.size() - 1)` ($O(1)$).
  - `findById(key)` / `contains(key)`: tra `idIndex.get(key, idx)` và kiểm chứng `keyOf(items[idx]) == key` trong $O(1)$.
  - `removeByIdIf(key, pred)`: kiểm tra điều kiện nghiệp vụ (như không có cổng `OCCUPIED`), xóa `items.removeAt(idx)` và gọi `rebuildIndex()` ($O(n)$) để đồng bộ lại toàn bộ chỉ số phía sau.
- **Tái sử dụng:** Được dùng chung cho toàn bộ 5 kho dữ liệu cốt lõi thông qua 3 functor (`UserIdKey`, `StationIdKey`, `SessionIdKey`): `adminStore`, `customerStore`, `stationStore`, `swapStore`, `sessionStore`, loại bỏ hoàn toàn mã tìm kiếm tuyến tính lặp lại.

**Hình 3.2:** Minh họa cấu trúc bảng băm `MyHashMap<V>` (FNV-1a + Separate Chaining) và lớp tổng hợp `IndexedStore<T, KeyExtractor>`.

```mermaid
flowchart LR
    KEY["Khoa tra cuu key = 'ST02'"] --> HASH["Ham bam FNV-1a 32-bit\nidx = fnv1aHash(key) % bucketCount"]

    subgraph HM["MyHashMap(size_t) idIndex (Separate Chaining, alpha <= 0.75)"]
        direction TB
        BK0["buckets[0] -> nullptr"]
        BK1["buckets[k] -> (ST01 : 0) -> (ST02 : 1) -> nullptr"]
        BK2["buckets[m-1] -> (ST05 : 4) -> nullptr"]
    end

    subgraph VEC["MyVector(ChargingStation) items (Mang dong lien tiep)"]
        direction TB
        V0["items[0]: ChargingStation(ST01, DH Bach Khoa)"]
        V1["items[1]: ChargingStation(ST02, Cau Rong APEC)"]
        V2["items[4]: ChargingStation(ST05, Nguyen Van Linh)"]
    end

    HASH -->|"O(1)"| BK1
    BK1 -->|"Lay chi so idx = 1 trong O(1)"| V1
    BK1 -.->|"idx = 0"| V0
    BK2 -.->|"idx = 4"| V2
```

**Bảng 3.2:** Danh sách các bảng băm chỉ mục `MyHashMap<V>` được triển khai thực tế trong hệ thống.

| Biến / Thành viên | Kiểu dữ liệu | Tệp khai báo | Mục đích & Tác động hiệu năng |
| :--- | :--- | :--- | :--- |
| `IndexedStore::idIndex` | `MyHashMap<size_t>` | `Models.h` | Chỉ mục khóa chính cho 5 kho (`adminStore`, `customerStore`, `stationStore`, `swapStore`, `sessionStore`) — tra cứu `findById` $O(1)$. |
| `adminUserIndex`, `customerUserIndex` | `MyHashMap<size_t>` | `Managers.h` | Xác thực đăng nhập `UserManager::login()` và kiểm tra trùng tên đăng nhập `usernameExists()` trong $O(1)$. |
| `activeCustIndex` | `MyHashMap<size_t>` | `Managers.h` | Tra cứu phiên đang sạc theo `customerId` trong `getActiveSession()` và `endSession()` trong $O(1)$. |
| `customerHistorySet` | `MyHashMap<bool>` | `Managers.h` | Kiểm tra khách hàng đã phát sinh phiên sạc/hóa đơn trước khi xóa (`hasCustomerHistory()`) trong $O(1)$. |
| `stationKWhMap` | `MyHashMap<float>` | `Managers.h` | Cộng dồn và truy vấn tổng sản lượng điện (kWh) theo `stationId` (`getStationTotalKWh()`) trong $O(1)$. |
| `tileCacheIndex` | `MyHashMap<size_t>` | `UI.h` | Ánh xạ khóa tile `"z_x_y"` sang chỉ số texture GPU trong `tileCache` ($O(1)$ mỗi ô vẽ ở 60 FPS). |
| `g_tileRequested`, `g_tileFailCooldown` | `MyHashMap<int>`, `MyHashMap<long long>` | `MapService.cpp` | Chống yêu cầu trùng lặp cùng một tile giữa 4 luồng và lưu mốc cooldown 2 giây tự động tải lại khi lỗi mạng ($O(1)$). |

#### 4. Hàng đợi vòng `MyQueue<T>` (*Circular Queue / Ring Buffer*)

- **Cấu trúc và cơ chế xoay vòng:** Quản lý mảng động `T* buffer` với hai chỉ số `head` (phần tử đầu hàng đợi), `tail` (vị trí ghi kế tiếp), `count` và `cap`. Hai thao tác cơ bản tuân thủ nghiêm ngặt nguyên lý **FIFO** (*First-In, First-Out*):
  - `enqueue(item)`: ghi `buffer[tail] = item`, cập nhật `tail = (tail + 1) % cap`, tăng `count`. Khi `count >= cap`, hàm `grow(cap * 2)` cấp phát mảng gấp đôi và sắp thẳng lại theo thứ tự logic `newBuf[i] = buffer[(head + i) % cap]` rồi đặt `head = 0, tail = count`.
  - `dequeue(outItem)`: đọc `buffer[head]`, cập nhật `head = (head + 1) % cap`, giảm `count` — không bao giờ phải dịch chuyển mảng ($O(1)$ tuyệt đối).
  - `front()`: truy cập đầu hàng đợi, ném `std::out_of_range` nếu hàng đợi rỗng.
- **Ứng dụng thực tế:**
  1. `UI::ToastManager` (`UIComponents.h/.cpp`): xếp hàng tối đa 4 thông báo nổi hiển thị tuần tự không chồng lấn.
  2. Pipeline tải bản đồ bất đồng bộ trong `MapService.cpp`: hàng đợi yêu cầu `g_tileReqQueue` (`MyQueue<TileCoord>`) và hàng đợi kết quả hoàn tất `g_tileDoneQueue` (`MyQueue<TilePayload>`) kết hợp `std::mutex` + `std::condition_variable` phục vụ mô hình *Producer–Consumer* giữa luồng giao diện và 4 luồng nền `tileWorkerLoop`.

**Hình 3.3:** Minh họa cấu trúc hàng đợi vòng `MyQueue<T>` (Circular Ring Buffer với hai chỉ số `head`/`tail`).

```mermaid
flowchart TB
    subgraph RING["Mang vong buffer[0..7] (cap = 8, count = 4, xoay vong modulo % cap)"]
        direction LR
        C0["[0]: Tile_E"] --- C1["[1]: Trong (tail = 1)"] --- C2["[2]: Trong"] --- C3["[3]: Trong"] --- C4["[4]: Trong"] --- C5["[5]: Tile_B (head = 5)"] --- C6["[6]: Tile_C"] --- C7["[7]: Tile_D"]
    end

    DEQ["dequeue() -> O(1)\nLay buffer[head=5] (Tile_B)\nhead = (5 + 1) % 8 = 6"]
    ENQ["enqueue(Tile_F) -> O(1) amortized\nGhi vao buffer[tail=1]\ntail = (1 + 1) % 8 = 2"]
    GROW["Khi count == cap:\ngrow(cap * 2) nan thang ve [0..count-1]"]

    C5 --> DEQ
    ENQ --> C1
    RING -.-> GROW
```

#### 5. Bộ nhớ đệm Dirty-Flag (*Memoization Cache*)

Trong kiến trúc giao diện Immediate-Mode của Raylib, hàm vẽ chạy lại **60 lần mỗi giây**. Nếu các phép tính thống kê, sắp xếp hoặc lọc được thực thi lại mỗi khung hình, CPU sẽ bị lãng phí nghiêm trọng. Hệ thống áp dụng mẫu thiết kế **Dirty-Flag / Versioned Cache** tại hai điểm nóng:
- **Trong `SessionManager` (`Managers.h/.cpp`):**
  - Duy trì sẵn `cachedTotalRevenue` và `cachedTotalEnergy` được cộng dồn trực tiếp mỗi khi kết thúc phiên sạc hoặc đổi pin → các hàm `getTotalRevenue()` và `getTotalEnergyConsumed()` trả kết quả tức thì trong $O(1)$.
  - Danh sách hóa đơn hiển thị được lưu trong `cachedDisplayInvoices` kèm cờ `displayCacheDirty` và chế độ `cachedSortMode`. Chỉ khi có hóa đơn mới hoặc người dùng đổi chế độ sắp xếp (`invoiceSortMode`), `getInvoicesForDisplay()` mới chạy lại `MergeSort` một lần duy nhất.
- **Trong `AppUI` + `StationManager::getVersion()` (`UI.h`, `UIMap.cpp`):**
  - `StationManager` duy trì bộ đếm phiên bản `unsigned int dataVersion` (tăng lên mỗi khi `markModified()` được gọi sau bất kỳ thay đổi nào về trạm, cổng, tủ pin hoặc đồng bộ API).
  - `AppUI::ensureMapEntriesCache()` kiểm tra điều kiện `(mapEntriesCacheReady && cachedMapStationVersion == sm.getVersion() && cachedMapUserLat == userLocation.lat && cachedMapUserLon == userLocation.lon)`. Nếu khớp, hàm thoát ngay trong $O(1)$ mà không cần gom danh sách đa hình `StationBase`, tính lại Haversine hay gọi `MergeSort`. Tương tự, `ensureMapFilterCache(kw)` chỉ chạy lại tìm kiếm chuỗi khi số thứ tự bản đệm `cachedMapEntriesSeq` hoặc từ khóa `mapSearch` thay đổi.

---

### 3.2.2. Các thuật toán cốt lõi và phân tích độ phức tạp

#### Thuật toán 1: `MergeSort` kết hợp `InsertionSort` cutoff ($n \le 16$) — *Giáo trình Lectures 1–2*

Thay vì duy trì nhiều thuật toán sắp xếp rời rạc, `MyVector<T>` cài đặt một bộ sắp xếp lai thống nhất (*Hybrid Stable Sort*) cho cả ba phương thức `sort(comp)`, `sortAscending()` và `sortDescending()`:
- Với mảng hoặc mảng con có kích thước $m = \text{right} - \text{left} + 1 \le 16$: chuyển trực tiếp sang `InsertionSort` tại chỗ (không cấp phát mảng phụ `aux` nếu tổng kích thước $n \le 16$).
- Với mảng lớn hơn: cấp phát duy nhất một mảng phụ `T* aux = new T[count]` ở đầu `sort()`, thực hiện chia đôi đệ quy ở `mid = left + (right - left) / 2` (tránh tràn số nguyên) và trộn hai nửa đã có thứ tự bằng điều kiện giữ tính ổn định `!comp(data[j], data[i])`.

**Trích đoạn cài đặt thực tế (`EVC_System/core/Models.h`, dòng 47–87 & 200–210):**
```cpp
template <typename Compare>
void mergeSort(size_t left, size_t right, T* aux, Compare comp) {
    if (left >= right) return;
    if (right - left <= 16) {           // Cutoff chuyen sang InsertionSort
        insertionSort(left, right, comp);
        return;
    }
    size_t mid = left + (right - left) / 2;
    mergeSort(left, mid, aux, comp);
    mergeSort(mid + 1, right, aux, comp);

    size_t i = left, j = mid + 1, k = left;
    while (i <= mid && j <= right) {
        if (!comp(data[j], data[i])) aux[k++] = data[i++]; // Bao toan tinh on dinh (Stable)
        else                         aux[k++] = data[j++];
    }
    while (i <= mid)   aux[k++] = data[i++];
    while (j <= right) aux[k++] = data[j++];
    for (size_t idx = left; idx <= right; ++idx) data[idx] = aux[idx];
}
```

**Phân tích độ phức tạp bằng phương trình truy hồi (Định lý Thợ – *Lectures 4–5*):**
- Gọi $T(n)$ là thời gian thực thi của `mergeSort` trên $n$ phần tử ($n > 16$). Thuật toán chia bài toán thành $a = 2$ bài toán con kích thước $n/b = n/2$ và tốn chi phí trộn tuyến tính $f(n) = \Theta(n)$:
  $$T(n) = 2T\!\left(\frac{n}{2}\right) + \Theta(n), \qquad T(m) = O(m^2) = O(1) \text{ với } m \le 16$$
- Tính $n^{\log_b a} = n^{\log_2 2} = n^1$. Do $f(n) = \Theta(n^{\log_2 2})$, áp dụng **Trường hợp 2 của Định lý Thợ (*Master Theorem*)**, ta có:
  $$T(n) = \Theta(n \log n) \quad \text{trong mọi trường hợp (Best, Average, Worst)}$$
- **Tính ổn định (*Stability*):** Khi hai phần tử bằng nhau (`!comp(data[j], data[i])` và `!comp(data[i], data[j])`), nhánh `if` luôn ưu tiên lấy phần tử nửa trái `data[i]` trước. Điều này đặc biệt có ý nghĩa khi sắp xếp danh sách hóa đơn theo số tiền: các hóa đơn cùng số tiền vẫn giữ nguyên thứ tự thời gian lập ban đầu.
- **Độ phức tạp không gian:** $O(n)$ cho mảng phụ `aux` + $O(\log n)$ ngăn xếp đệ quy khi $n > 16$; và $O(1)$ (sắp xếp tại chỗ) khi $n \le 16$.
- **Ứng dụng trong dự án:** Sắp xếp khách hàng theo số dư ví (`um.sortCustomersByBalance`), sắp xếp hóa đơn theo tổng tiền/thời gian (`SessionManager::getInvoicesForDisplay`, `loadData`, `getInvoicesByCustomer`) và sắp xếp danh sách trạm bản đồ theo khoảng cách Haversine (`ensureMapEntriesCache`).

**Hình 3.4:** Sơ đồ chia để trị `MergeSort` kết hợp `InsertionSort` (`n ≤ 16`) và biểu đồ so sánh độ phức tạp Big-O.

```mermaid
flowchart TD
    ROOT["MyVector::sort(n phan tu)"] --> CUT{"n <= 16 ?"}
    CUT -->|"Co (Khong cap phat aux)"| INS0["InsertionSort tai cho\nChi phi thap, tan dung L1 Cache"]
    CUT -->|"Khong (Cap phat 1 mang aux[n])"| DIV["Chia doi tai mid = left + (right - left)/2\nT(n) = 2T(n/2) + Theta(n)"]
    DIV --> LEFT["Nua trai [left .. mid]\n(De quy cho den <= 16 -> InsertionSort)"]
    DIV --> RIGHT["Nua phai [mid+1 .. right]\n(De quy cho den <= 16 -> InsertionSort)"]
    LEFT --> MERGE["Tron on dinh vao aux[]:\nif (!comp(data[j], data[i])) chon ben trai"]
    RIGHT --> MERGE
    MERGE --> BACK["Chep nguoc aux[left..right] -> data[]\nDo phuc tap: Theta(n log n) moi truong hop"]
```

```mermaid
xychart-beta
    title "So sanh phep so sanh: Cot = MergeSort O(n log n) vs Duong = InsertionSort O(n^2 / 4)"
    x-axis "Kich thuoc du lieu (n)" [16, 64, 128, 256, 512, 1024]
    y-axis "So phep so sanh uoc tinh" 0 --> 120000
    bar [64, 384, 896, 2048, 4608, 10240]
    line [64, 1024, 4096, 16384, 65536, 120000]
```

> **Mã nguồn Python (`matplotlib`) xuất biểu đồ Hình 3.4 độ phân giải cao 300 DPI (phục vụ chèn vào bản Word):**
> ```python
> import numpy as np
> import matplotlib.pyplot as plt
>
> n = np.linspace(16, 1024, 200)
> t_o1 = np.ones_like(n) * 10
> t_nlogn = n * np.log2(n)
> t_n2 = (n ** 2) / 4.0
>
> plt.figure(figsize=(8, 4.8), dpi=300)
> plt.plot(n, t_n2, label=r'Sắp xếp cơ bản $O(n^2)$ (trung bình $n^2/4$)', color='#DC2626', linewidth=2.2)
> plt.plot(n, t_nlogn, label=r'MergeSort + InsertionSort $\Theta(n \log_2 n)$', color='#1D63DC', linewidth=2.5)
> plt.plot(n, t_o1, label=r'Tra cứu HashMap / Cache Dirty-Flag $O(1)$', color='#16A34A', linestyle='--', linewidth=2.0)
> plt.yscale('log')
> plt.title('So sánh tốc độ tăng trưởng chi phí thuật toán (Thang đo Logarit)', fontweight='bold')
> plt.xlabel('Kích thước dữ liệu (n bản ghi)')
> plt.ylabel('Số phép toán cơ sở (log scale)')
> plt.grid(True, which='both', linestyle=':', alpha=0.6)
> plt.legend()
> plt.tight_layout()
> plt.savefig('Hinh_3_4_BigO_Comparison.png', dpi=300)
> ```

#### Thuật toán 2: Băm `FNV-1a 32-bit` và Đa chỉ mục `Hash Table` — *Giáo trình Lecture 13*

- **Phân tích độ phức tạp:** Theo giả thiết băm đều đơn giản (*Simple Uniform Hashing*), với $n$ phần tử phân bố trên $m$ bucket, độ dài kỳ vọng của mỗi danh sách liên kết là hệ số tải $\alpha = n/m$. Vì `MyHashMap<V>` tự động gọi `rehash(2m)` ngay khi $\alpha > 0.75$, độ dài chuỗi kỳ vọng luôn bị chặn trên bởi hằng số:
  $$E[\text{số phép so sánh}] = \Theta(1 + \alpha) \le \Theta(1.75) = O(1)$$
- Trường hợp xấu nhất (*Worst case*, khi mọi khóa rơi vào cùng 1 bucket): $O(n)$. Chi phí `rehash` đơn lẻ là $O(n)$, nhưng vì số bucket tăng gấp đôi sau mỗi lần băm lại nên chi phí khấu hao cho mỗi phép `put` vẫn là $O(1)$.
- Không gian bộ nhớ: $O(n + m) = O(n)$ do $m < \frac{8}{3}n$.

#### Thuật toán 3: Bộ đệm trực tuyến `LRU Cache` kết hợp *Parent-Tile Fallback* — *Giáo trình Lecture 6 (Online Algorithms)*

- **Bối cảnh bài toán:** Bản đồ tương tác tải liên tục các ô ảnh 256×256 px lên bộ nhớ đồ họa GPU (`Texture2D`). Nếu không giới hạn, VRAM sẽ tràn khi người dùng cuộn/phóng to nhiều khu vực.
- **Thuật toán cài đặt (`AppUI::PollMapAsyncEvents` & `DrawStationMapPanel`, `UIMap.cpp`):**
  1. Mỗi khung hình tăng biến đếm logic `mapFrameCounter++`. Khi vẽ hoặc nạp một ô tile có khóa `key`, hệ thống tra `tileCacheIndex.get(key, idx)` trong $O(1)$ và cập nhật dấu thời gian sử dụng `tileCache[idx].lastUsedFrame = mapFrameCounter`.
  2. Giới hạn dung lượng tối đa $C = 256$ ô trên GPU và nạp tối đa **8 tile mỗi khung hình** để tránh tụt FPS khi giải mã PNG/JPEG.
  3. Khi `tileCache.size() >= 256`, thuật toán **LRU (*Least Recently Used*)** tìm phần tử nạn nhân `victim` có `lastUsedFrame` nhỏ nhất, giải phóng VRAM bằng `UnloadTexture(tileCache[victim].tex)`, xóa khỏi `tileCacheIndex`, thông báo `MapService::markTileEvicted(evictedKey)` và ghi đè trực tiếp texture mới vào vị trí `victim`.
  4. **Kỹ thuật *Parent-Tile Fallback*:** Nếu ô `(z, wTx, ty)` chưa tải xong, vòng lặp lùi tối đa 3 bậc zoom (`dz = 1..3`, `pz = z - dz`) để cắt một phần ảnh của ô cha `(pz, wTx >> dz, ty >> dz)` đang có sẵn trong cache và phóng đại tạm thời bằng `DrawTexturePro`, giúp bản đồ không bao giờ bị nhấp nháy khung trắng khi zoom nhanh.
- **Độ phức tạp:** Tra cứu hit/miss là $O(1)$; chi phí tìm nạn nhân khi đầy là $O(C) = O(256) = O(1)$ (hằng số nhỏ, thời gian thực thi dưới 1 microsecond); bộ nhớ VRAM bị chặn chặt ở $O(C) \approx 256 \times 256 \times 256 \times 4\text{ bytes} = 64\text{ MB}$.

#### Thuật toán 4: Tham lam chọn trạm gần nhất `Greedy Nearest` — *Giáo trình Lectures 20–21*

- **Cơ chế hoạt động (`AppUI::FocusNearestStation`, `UIMap.cpp` dòng 253–278):**
  - Nhờ mảng `cachedMapEntries` đã được duy trì theo thứ tự tăng dần khoảng cách Haversine `distKm` bởi Dirty-Flag Cache, thuật toán tham lam duyệt tuần tự từ chỉ số `i = 0`, bỏ qua tủ đổi pin (`e.isSwap`) và các trạm đã hết cổng trống (nếu `requireAvailable == true`), và **chọn ngay ứng viên hợp lệ đầu tiên**.
  - Vì mảng đã sắp tăng dần, lựa chọn cục bộ đầu tiên này đảm bảo tính chất lựa chọn tham lam (*Greedy Choice Property*) — chính là nghiệm tối ưu toàn cục về khoảng cách đường chim bay. Sau đó, hệ thống gọi bất đồng bộ `MapService::requestRouteAsync()` để vẽ lộ trình đường bộ thực tế bằng OSRM.
- **Độ phức tạp:** $O(k)$ với $k \le n$ là vị trí của trạm trống gần nhất (tốt nhất $O(1)$ ngay phần tử đầu tiên, xấu nhất $O(n)$ khi mọi trạm đều bận).

#### Thuật toán 5: Chuẩn hóa tiếng Việt UTF-8 & Tìm kiếm chuỗi (`normalizeVietnamese` + `containsText`)

- **Cơ chế hoạt động (`EVC_System/core/Models.h` dòng 624–696):**
  1. Hàm `normalizeVietnamese(s)` duyệt tuyến tính từng chuỗi byte UTF-8 (nhận diện ký tự 1 byte `< 0x80`, 2 byte `0xC0`, 3 byte `0xE0` chứa hầu hết chữ tiếng Việt vùng `U+1EA0..U+1EF9`, và 4 byte `0xF0`), giải mã ra Unicode codepoint `cp`.
  2. Hàm `foldVietnameseCodepoint(cp)` ánh xạ toàn bộ nguyên âm có dấu (sắc, huyền, hỏi, ngã, nặng, mũ, móc) và ký tự `Đ`/`đ` (`0x0110`/`0x0111`) về 7 chữ cái ASCII thường (`a, d, e, i, o, u, y`), đồng thời bỏ qua dấu tổ hợp NFD (`0x0300..0x036F`).
  3. Hàm `containsText(rawText, rawPattern)` chuẩn hóa cả hai chuỗi rồi kiểm tra sự xuất hiện của chuỗi con (`std::string::find`).
- **Độ phức tạp:** Quá trình giải mã và chuẩn hóa UTF-8 là $O(|T| + |P|)$. Trên độ dài chuỗi thực tế ngắn (tên người, địa chỉ, biển số dài 10–120 ký tự), tổng chi phí tìm kiếm thực tế đạt $O(|T| + |P|)$ (xấu nhất lý thuyết của `find` cơ bản là $O(|T| \cdot |P|)$).
- **Ứng dụng:** Tìm kiếm khách hàng, lọc hóa đơn, lọc trạm bản đồ và đối khớp 13 địa danh TP. Đà Nẵng trong bảng `kDaNangLandmarks[]` (`Managers.cpp`).

#### Thuật toán 6: Các kỹ thuật tối ưu chuyên biệt

1. **Cắt tỉa vùng nhìn `Viewport Culling` (`UI::Table::Begin`, `UIComponents.cpp` dòng 906–923):**
   - Thay vì lặp qua toàn bộ $n$ dòng dữ liệu của bảng để vẽ và tạo nút bấm mỗi khung hình, `UI::Table` tính trực tiếp chỉ số dòng đầu và dòng cuối nằm trong khung cuộn `body.height` (cộng thêm 1 dòng đệm trên/dưới để phím mũi tên `↑`/`↓` cuộn mượt sang dòng kế tiếp):
   $$\text{firstRow} = \max\!\left(0,\; \left\lfloor \frac{\text{scroll} - 4 - \text{rowH}}{\text{rowH}} \right\rfloor - 1\right), \qquad \text{lastRow} = \min\!\left(n - 1,\; \left\lceil \frac{\text{scroll} + \text{body.height}}{\text{rowH}} \right\rceil + 1\right)$$
   - Vòng lặp hiển thị chỉ chạy trên $k = \text{lastRow} - \text{firstRow} + 1 \approx 12\text{–}18$ dòng ($k \ll n$), giảm độ phức tạp dựng bảng từ $O(n)$ xuống $O(k) = O(1)$ theo kích thước khung nhìn.

2. **Kẹp biên kép mô phỏng sạc điện (*Dual-Constraint Clamping*) & Đổi pin (`SessionManager::endSession`, `AppUI::DrawCustomerCharging`):**
   - Với thời gian sạc thực $\Delta t = \max(1,\; t_{\text{now}} - t_{\text{start}})$ (giây) ở hệ số mô phỏng **60x** (1 giây thực = 1 phút sạc), điện năng mô phỏng được tính và kẹp đồng thời theo hai ràng buộc vật lý – tài chính trong $O(1)$:
   $$h_{\text{sim}} = \frac{\Delta t \cdot 60}{3600}, \qquad E_{\text{raw}} = \max\!\left(0.2,\; P_{\text{kW}} \cdot h_{\text{sim}}\right)$$
   $$E_{\max} = C_{\text{bat}} \cdot \frac{100 - p_0}{100}, \qquad E_1 = \min\!\left(E_{\text{raw}},\; E_{\max}\right), \qquad M_1 = E_1 \cdot \text{price}$$
   $$\text{Nếu } M_1 \ge B_{\text{wallet}}: \quad M_{\text{final}} = B_{\text{wallet}}, \quad E_{\text{final}} = \frac{M_{\text{final}}}{\text{price}}$$
   - Khi chạm một trong hai ngưỡng (`reachedFullBattery` hoặc `reachedWalletLimit`), `DrawCustomerCharging()` lập tức gọi `sem.endSession()`, tự động ngắt sạc an toàn, giải phóng cổng và xuất biên lai điện tử ghi rõ nguyên nhân.

**Hình 3.5:** Lưu đồ thuật toán phiên sạc điện (kẹp biên kép pin & số dư) và quy trình đổi pin xe máy điện.

```mermaid
flowchart TD
    subgraph CHARGE["Nhanh A: Phien sac dien thoi gian thuc 60x (O to & Xe may dien)"]
        C_START(["Bat dau sac tai cong AVAILABLE\n(Pin < 99.9%, Vi >= 10.000 VND)"])
        C_TICK["Moi frame (60 FPS) tinh O(1):\nh_sim = (dt * 60) / 3600\nE_raw = P_kW * h_sim"]
        C_PIN{"Kiem tra bien 1:\nE_raw >= E_max (Pin 100%)?"}
        C_CLAMP1["Kep E = E_max\nreachedFullBattery = true"]
        C_COST["Tinh chi phi tam tinh:\nM = E * pricePerKWh"]
        C_WAL{"Kiem tra bien 2:\nM >= So du vi?"}
        C_CLAMP2["Kep M = balance, E = M / price\nreachedWalletLimit = true"]
        C_STOP{"Tu dong ngat HOAC\nKhach nhan Dung sac?"}
        C_END["endSession(): Cap nhat % pin, tru vi,\ncong ElectricMeter, tra cong AVAILABLE,\nluu Session & Invoice, autoSave SQL"]
        C_REC(["Hien thi Bien lai dien tu"])

        C_START --> C_TICK --> C_PIN
        C_PIN -->|"Co"| C_CLAMP1 --> C_COST
        C_PIN -->|"Khong"| C_COST
        C_COST --> C_WAL
        C_WAL -->|"Co"| C_CLAMP2 --> C_STOP
        C_WAL -->|"Khong"| C_STOP
        C_STOP -->|"Chua"| C_TICK
        C_STOP -->|"Co"| C_END --> C_REC
    end

    subgraph SWAP["Nhanh B: Quy trinh doi pin nhanh (SwapStation)"]
        S_START(["Khach chon Tu doi pin"])
        S_POLY{"Da hinh isVehicleSupported()\n(Xe may dien)?"}
        S_REJ1(["Tu choi: O to dien\nkhong the doi pin"])
        S_CHK{"Pin < 99.9%, Tu con pin,\nVi >= swapFee?"}
        S_REJ2(["Bao loi cu the qua Toast"])
        S_EXEC["swapBattery(): Pin -> 100%, tru swapFee,\nconsumeOneBattery(), cong ElectricMeter,\ntao phien SWP_ & hoa don INV_, autoSave SQL"]
        S_REC(["Hien thi Bien lai doi pin"])

        S_START --> S_POLY
        S_POLY -->|"Sai (ElectricCar)"| S_REJ1
        S_POLY -->|"Dung (ElectricMotorbike)"| S_CHK
        S_CHK -->|"Sai"| S_REJ2
        S_CHK -->|"Dung"| S_EXEC --> S_REC
    end
```

3. **Công thức cầu `Haversine` & Phép chiếu bản đồ `Web Mercator (EPSG:3857)` (`MapService.cpp` dòng 651–682):**
   - **Khoảng cách mặt cầu Haversine** giữa hai điểm $(\varphi_1, \lambda_1)$ và $(\varphi_2, \lambda_2)$ (tính bằng radian, bán kính Trái Đất $R = 6371\text{ km}$) có độ phức tạp $O(1)$:
   $$a = \sin^2\!\left(\frac{\Delta \varphi}{2}\right) + \cos\varphi_1 \cos\varphi_2 \sin^2\!\left(\frac{\Delta \lambda}{2}\right), \qquad d = 2R \cdot \operatorname{atan2}\!\left(\sqrt{a},\; \sqrt{\max(0, 1 - a)}\right)$$
   - **Phép chiếu Web Mercator (`latLonToWorldPixel` và nghịch đảo `worldPixelToLatLon`)** ở mức thu phóng $z \in [11, 17]$ với độ phân giải thế giới $N = 2^z \cdot 256$ pixel (kẹp $|\varphi| \le 85.05112878^\circ$) có độ phức tạp $O(1)$:
   $$x = \frac{\lambda + 180}{360} \cdot N, \qquad y = \frac{1 - \dfrac{\ln(\tan\varphi + \sec\varphi)}{\pi}}{2} \cdot N$$
   $$\lambda = \frac{x}{N} \cdot 360 - 180, \qquad \varphi = \frac{180}{\pi} \cdot \arctan\!\left(\sinh\!\left(\pi \left(1 - \frac{2y}{N}\right)\right)\right)$$

---

### 3.2.3. Bảng tổng hợp độ phức tạp và đánh giá hiệu năng trước – sau tối ưu

**Bảng 3.3:** Phân tích tổng hợp độ phức tạp thời gian và không gian của các CTDL và thuật toán cốt lõi.

| Thành phần / Thuật toán | Best Case | Average Case | Worst Case | Không gian (Space) |
| :--- | :---: | :---: | :---: | :---: |
| `MyVector<T>::push_back` | $O(1)$ | $O(1)$ *amortized* | $O(n)$ (khi nhân đôi `cap`) | $O(n)$ |
| `MyVector<T>::operator[]` / `at()` | $O(1)$ | $O(1)$ | $O(1)$ | $O(1)$ |
| `MyVector<T>::erase` / `removeAt` | $O(1)$ (cuối mảng) | $O(n)$ | $O(n)$ (đầu mảng) | $O(1)$ |
| `MyHashMap<V>` (`put`, `get`, `remove`, `[]`) | $O(1)$ | $O(1)$ ($\alpha \le 0.75$) | $O(n)$ (đụng độ toàn bộ) | $O(n)$ |
| `IndexedStore<T>` (`findById` / `add` / `removeById`) | $O(1)$ / $O(1)$ / $O(n)$ | $O(1)$ / $O(1)$ / $O(n)$ | $O(n)$ / $O(n)$ / $O(n)$ | $O(n)$ |
| `MyQueue<T>` (`enqueue`, `dequeue`, `front`) | $O(1)$ | $O(1)$ *amortized* | $O(n)$ (chỉ khi `grow`) | $O(n)$ |
| `MergeSort` + `InsertionSort` ($n \le 16$) | $\Theta(n \log n)$ *(hoặc $O(n)$ nếu $n \le 16$)* | $\Theta(n \log n)$ | $\Theta(n \log n)$ | $O(n)$ *(hoặc $O(1)$ nếu $n \le 16$)* |
| `LRU Tile Cache` ($C = 256$ GPU textures) | $O(1)$ | $O(1)$ | $O(C) = O(1)$ | $O(C)$ ($\le 64\text{ MB}$ VRAM) |
| `Greedy Nearest` (`FocusNearestStation`) | $O(1)$ | $O(k),\; k \le n$ | $O(n)$ | $O(1)$ |
| `normalizeVietnamese` + `containsText` | $O(|T| + |P|)$ | $O(|T| + |P|)$ | $O(|T| \cdot |P|)$ | $O(|T| + |P|)$ |
| `Viewport Culling` (`UI::Table`) | $O(k)$ | $O(k),\; k \ll n$ | $O(k)$ | $O(1)$ |
| Kẹp biên kép sạc điện, Haversine, Web Mercator | $O(1)$ | $O(1)$ | $O(1)$ | $O(1)$ |

**Bảng 3.4:** So sánh hiệu năng vận hành thực tế trước và sau khi tối ưu CTDL & Thuật toán.

| Nghiệp vụ / Tác vụ nóng | Trước tối ưu (Cài đặt cơ bản) | Sau tối ưu (Phiên bản hiện tại) | Cải thiện đạt được |
| :--- | :--- | :--- | :--- |
| Đăng nhập & kiểm tra trùng `username` | Duyệt tuyến tính $O(N_{\text{user}})$ | `adminUserIndex` / `customerUserIndex` ($O(1)$) | $O(n) \to O(1)$ |
| Tra cứu Khách hàng / Trạm / Phiên theo ID | Duyệt mảng $O(n)$ mỗi lần vẽ dòng | `IndexedStore<T>::findById()` ($O(1)$) | $O(n) \to O(1)$ |
| Kiểm tra lịch sử khách & tổng kWh trạm | Quét toàn bộ `sessions` + `invoices` ($O(S+I)$) | `customerHistorySet` & `stationKWhMap` ($O(1)$) | $O(S+I) \to O(1)$ |
| Doanh thu & tổng điện năng trên Dashboard | Cộng dồn toàn bảng mỗi khung hình ($O(I)/$frame) | `cachedTotalRevenue` / `cachedTotalEnergy` ($O(1)$) | $O(I) \to O(1)$ |
| Sắp xếp & lọc trạm trên Bản đồ ở 60 FPS | Chạy `MergeSort` + Haversine 60 lần/giây ($O(n \log n)/$frame) | Dirty-Flag Cache theo `StationManager::getVersion()` ($O(1)/$frame) | $O(n \log n)/\text{frame} \to O(1)/\text{frame}$ |
| Vẽ bảng Khách hàng & Hóa đơn lớn | Vẽ toàn bộ $n$ dòng mỗi khung hình ($O(n)$) | `UI::Table` Viewport Culling chỉ vẽ $k$ dòng hiển thị ($O(k)$) | $O(n) \to O(k)$ ($k \approx 15 \ll n$) |
| Tải ảnh bản đồ nền & điều hướng OSRM | Chặn luồng chính gây đứng hình (0 FPS) | 4 luồng Worker + `MyQueue` + Disk Cache + nạp $\le 8$ tile/frame | Giữ vững **60 FPS** mượt mà |


---

# CHƯƠNG 4. PHÂN TÍCH HƯỚNG ĐỐI TƯỢNG VÀ TRIỂN KHAI HỆ THỐNG

## 4.1. Cấu trúc hệ thống hướng đối tượng (`class`, `object`, `relation`)

Hệ thống **EVC Bách Khoa** được phân tích và hiện thực hóa bám sát toàn bộ giáo trình Lập trình Hướng đối tượng (`OOP1`–`OOP8`), thể hiện rõ ràng qua 6 trụ cột kỹ thuật sau:

### 1. Tính Đóng gói (*Encapsulation*) & Quản lý tài nguyên RAII (`OOP3`)

- **Bảo vệ trạng thái nội bộ:** Toàn bộ thuộc tính cốt lõi của các lớp dữ liệu (`User`, `Customer`, `Vehicle`, `ChargingPort`, `StationBase`, `SwapStation`, `ElectricMeter`, `ChargingSession`, `Invoice`) đều đặt trong tầm vực `private` hoặc `protected`, chỉ cho phép tương tác qua phương thức `get*`/`set*` có kiểm soát miền giá trị (ví dụ `Vehicle::setBatteryPercent` luôn kẹp trong $[0, 100]$, `Customer::deductBalance` không cho phép số dư âm, `SwapStation::setAvailableBatteries` luôn chặn trong $[0, \text{totalSlots}]$).
- **Quy tắc Bộ ba (*Rule of Three*) & Sao chép sâu (*Deep Copy*):** Do lớp `Customer` sở hữu con trỏ đa hình `Vehicle* vehicle` được cấp phát động trên Heap (`new ElectricCar` hoặc `new ElectricMotorbike`), lớp cài đặt đầy đủ hàm tạo sao chép `Customer(const Customer&)` gọi `other.vehicle->clone()`, toán tử gán `operator=` xử lý tự gán (`this != &other`) và hàm hủy ảo `~Customer()` giải phóng `delete vehicle`. Tương tự, `MyVector<T>`, `MyHashMap<V>` và `MyQueue<T>` đều cài đặt đầy đủ Rule of Three để tuyệt đối không xảy ra lỗi *double-free* hay *dangling pointer*.
- **Mẫu thiết kế RAII (*Resource Acquisition Is Initialization*):**
  - `OdbcStmt` (`services/Database.cpp`): cấp phát `SQLHSTMT` trong constructor, cấm sao chép (`= delete`) và **tự động giải phóng `SQLFreeHandle`** trong destructor `~OdbcStmt()` dù hàm kết thúc bình thường hay thoát đột ngột vì ngoại lệ.
  - `OdbcTransaction` (`services/Database.cpp`): tắt `SQL_AUTOCOMMIT` trong constructor; chỉ khi `commit()` được gọi thành công mới đánh dấu `committed = true`; nếu ngoại lệ xảy ra giữa chừng, destructor `~OdbcTransaction()` tự động gọi `SQLEndTran(..., SQL_ROLLBACK)` và khôi phục `AUTOCOMMIT`, bảo vệ tuyệt đối tính toàn vẹn ACID của CSDL.
  - `AppUI::~AppUI()` (`ui/UI.cpp`): tự động giải phóng toàn bộ 9 con trỏ màn hình `IScreen* screens[STATE_COUNT]`, đóng 4 luồng nền `MapService::shutdown()`, giải phóng toàn bộ `Texture2D` bản đồ (`UnloadTileCache()`), font chữ (`Theme::UnloadFonts()`) và ảnh nền `loginBgTexture`.

### 2. Nạp chồng toán tử (*Operator Overloading* — `OOP4`)

Toán tử được nạp chồng nhất quán theo đúng ngữ nghĩa bài toán để rút gọn biểu thức so sánh, tìm kiếm, sắp xếp và xuất luồng gỡ lỗi:

**Bảng 4.1:** Bảng tổng hợp các toán tử nạp chồng (`OOP4`) trong mã nguồn dự án (`core/Models.h/.cpp`).

| Lớp | Toán tử nạp chồng | Ngữ nghĩa và Ứng dụng thực tế |
| :--- | :---: | :--- |
| `User` | `operator==` | So sánh đồng nhất hai người dùng theo mã `id`. |
| `Customer` | `==` (`Customer` & `string`), `<`, `>`, `<<` | So sánh trùng theo `id` hoặc biển số `licensePlate`; so sánh thứ tự theo `balance` (tiêu chí phụ `id`) phục vụ `sortCustomersByBalance`; xuất hồ sơ ra `ostream`. |
| `ChargingPort` | `==` (`ChargingPort` & `string`) | Tìm và xóa cổng sạc theo `portId` trực tiếp trong `ChargingStation::getPortById` / `removePort`. |
| `StationBase` | `==` (`StationBase` & `string`) | So sánh đồng nhất trạm dịch vụ theo `stationId`. |
| `ChargingStation`, `SwapStation` | `operator<<` (`friend`) | Xuất thông tin tổng quan trạm sạc / tủ đổi pin kèm đồng hồ điện và phí dịch vụ. |
| `ChargingSession` | `operator==` | So sánh hai phiên giao dịch theo `sessionId`. |
| `Invoice` | `==` (`Invoice` & `string`), `<`, `>`, `<<` | So sánh theo `invoiceId`; so sánh thứ tự theo `totalAmount` (nếu bằng nhau xét `date`) phục vụ `sortAscending()`/`sortDescending()`; xuất hóa đơn ra `ostream`. |
| `MyVector<T>` | `operator[]`, `operator=` | Truy cập phần tử $O(1)$ (bản `const` và không `const`); gán sao chép sâu. |
| `MyHashMap<V>` | `operator[]`, `operator=` | Truy cập hoặc tự khởi tạo giá trị theo khóa trong $O(1)$ (ví dụ `stationKWhMap[stId] += e;`). |

### 3. Tính Kế thừa (*Inheritance* — `OOP5`) & Quan hệ Hợp thành (*Composition*)

Hệ thống tổ chức 4 cây kế thừa (*Is-A*) kết hợp chặt chẽ với quan hệ hợp thành (*Has-A*):
1. **Cây Người dùng:** `User` (trừu tượng) $\leftarrow$ `Admin`, `Customer`.
2. **Cây Phương tiện:** `Vehicle` (trừu tượng) $\leftarrow$ `ElectricCar`, `ElectricMotorbike`; được **hợp thành** bên trong `Customer` qua con trỏ `Vehicle* vehicle`.
3. **Cây Trạm dịch vụ:** `StationBase` (trừu tượng, **hợp thành** đối tượng `ElectricMeter meter`) $\leftarrow$ `ChargingStation` (**hợp thành** `MyVector<ChargingPort> ports`) và `SwapStation`.
4. **Cây Màn hình giao diện (kế thừa nhiều mức):** `IScreen` (trừu tượng) $\leftarrow$ `LoginScreen`, `CustomerMenuScreen`, `CustomerChargingScreen`, `CustomerReceiptScreen`, và lớp trung gian `AdminScreenBase` (dùng chung xử lý phím tắt `F1`–`F5`, `F10` và chuỗi hướng dẫn) $\leftarrow$ 5 lớp con `AdminDashboardScreen`, `AdminStationsScreen`, `AdminMapScreen`, `AdminCustomersScreen`, `AdminInvoicesScreen`.

### 4. Tính Đa hình (*Polymorphism* — `OOP6`)

Đa hình động (*Dynamic Dispatch* thông qua bảng phương thức ảo `vtable` và từ khóa `virtual`/`override`) được vận dụng thực chất ở cả tầng nghiệp vụ lẫn tầng giao diện:
- **Đa hình nghiệp vụ phương tiện & trạm (`Models.h/.cpp`):**
  - `Vehicle` định nghĩa 4 hàm thuần ảo `getVehicleTypeName()`, `canSwapBattery()`, `canChargeAtStation()`, `clone()`. Nhờ đó, `ElectricCar::canSwapBattery()` trả về `false` còn `ElectricMotorbike::canSwapBattery()` trả về `true`.
  - `StationBase` định nghĩa các hàm thuần ảo `getStationCategory()`, `isVehicleSupported(const Vehicle&)`, `calculateServiceCost(energyKWh, unitPrice)`. Trong `SessionManager::endSession` và `swapBattery`, việc kiểm tra tương thích xe và tính cước phí gọi thống nhất qua phương thức ảo thay vì rẽ nhánh `if (type == ...)`.
- **Đa hình hiển thị bản đồ (`UIMap.cpp`):**
  - `StationBase` cung cấp giao diện ảo thống nhất gồm `isSwapStation()`, `getAvailableUnits()`, `getTotalUnits()`, `getMapStatusCode()` và `getMapStatusSummary()`. Nhờ vậy, hàm lambda `appendStation(const StationBase& st)` trong `AppUI::ensureMapEntriesCache()` và con trỏ `const StationBase* target` trong `SelectMapStation()` xử lý đồng nhất cả `ChargingStation` lẫn `SwapStation` chỉ bằng một nhánh mã duy nhất.
- **Đa hình điều phối màn hình (`IScreen` trong `UI.h/.cpp`):**
  - `AppUI` duy trì mảng con trỏ đa hình `IScreen* screens[STATE_COUNT]`. Tại vòng lặp `AppUI::UpdateDrawFrame()`, thay cho khối `switch(currentState)` dài hàng trăm dòng, hệ thống chỉ cần gọi trực tiếp `screens[currentState]->handleShortcuts()`, `screens[currentState]->draw()` và `screens[currentState]->getHelpText()`.

### 5. Lập trình Tổng quát (*Generic Programming / Templates* — `OOP7`)

**Bảng 4.2:** Tổng hợp ứng dụng Class Template và Function Template (`OOP7`) trong dự án.

| Phân loại | Tên Template | Vị trí | Mô tả & Lợi ích tái sử dụng |
| :--- | :--- | :---: | :--- |
| **Class Template** | `MyVector<T>` | `Models.h` | Mảng động tổng quát dùng cho mọi kiểu từ `int`, `Vector2` đến `Customer`, `ChargingPort`, `Invoice`. |
| **Class Template** | `MyHashMap<V>` | `Models.h` | Bảng băm khóa `string`, giá trị bất kỳ (`size_t`, `bool`, `float`, `int`, `long long`). |
| **Class Template** | `MyQueue<T>` | `Models.h` | Hàng đợi vòng FIFO cho `ToastItem`, `TileCoord`, `TilePayload`. |
| **Class Template** | `IndexedStore<T, KeyExtractor>` | `Models.h` | Kho lập chỉ mục kết hợp `MyVector` + `MyHashMap`, tái sử dụng cho 5 thực thể cốt lõi. |
| **Function Template** | `MyVector::sort<Compare>`, `mergeSort`, `insertionSort` | `Models.h` | Chấp nhận mọi bộ so sánh lambda `Compare`, dùng chung cho sắp xếp khách hàng, hóa đơn, trạm bản đồ. |
| **Function Template** | `Algorithm::generateNextId<T, KeyFn>` | `Models.h` | Sinh mã tự tăng dạng `<prefix><02d>` (`C06`, `ST14`, `SW03`, `P04`) cho mọi danh sách đối tượng. |
| **Function Template** | `queryRows<RowHandler>`, `execBatch<T, RowExec>`, `runDbAction<Action>` | `Database.cpp` | Tách biệt khung quản lý `OdbcStmt`/vòng lặp fetch/bắt ngoại lệ khỏi từng câu truy vấn SQL cụ thể. |

### 6. Xử lý Ngoại lệ (*Exception Handling* — `OOP8`)

- **Kiểm tra biên CTDL:** `MyVector<T>::at(index)` và `MyQueue<T>::front()` ném ngoại lệ chuẩn `std::out_of_range` khi truy cập vượt giới hạn mảng hoặc đọc đầu hàng đợi rỗng.
- **Ngoại lệ CSDL chuyên biệt kết hợp Stack Unwinding của RAII (`Database.cpp`):** Định nghĩa lớp `class DbException : public std::runtime_error`. Mọi lỗi ODBC tại `OdbcStmt` hoặc `OdbcTransaction` đều trích xuất mã lỗi chi tiết qua `SQLGetDiagRecW` (`extractOdbcError`) và ném `DbException`. Toàn bộ hàm public của `Database` được bao bọc bởi Function Template `runDbAction`:

```cpp
// EVC_System/services/Database.cpp (dong 659-669)
template <typename Action>
bool runDbAction(Action fn) {
    if (!ensureConnected()) return false;
    try {
        fn();
        return true;
    } catch (const exception& ex) {
        g_lastError = ex.what(); // Ghi nhan thong bao loi de tang Manager/UI bao cao
        return false;            // RAII ~OdbcStmt() & ~OdbcTransaction() da tu dong don dep / ROLLBACK
    }
}
```

### Biểu đồ lớp UML tổng thể & Biểu đồ thực thể quan hệ ERD

**Hình 4.1:** Biểu đồ lớp UML tổng thể hệ thống (`User`, `Vehicle`, `StationBase`, `IScreen`, `Managers`, `Database RAII`).

```mermaid
classDiagram
    class User {
        <<abstract>>
        #string id
        #string username
        #string password
        #UserRole role
        +checkPassword(pass) bool
        +operator==(other) bool
        +getRoleName()* string
    }
    class Admin {
        +getRoleName() string
    }
    class Customer {
        -string name
        -string phone
        -float balance
        -Vehicle* vehicle
        +Customer(other)
        +operator=(other) Customer
        +deductBalance(amount) void
        +addBalance(amount) void
        +getRoleName() string
    }

    class Vehicle {
        <<abstract>>
        #string licensePlate
        #string model
        #float batteryCapacity
        #float batteryPercent
        #VehicleType type
        +getVehicleTypeName()* string
        +canSwapBattery()* bool
        +canChargeAtStation()* bool
        +clone()* Vehicle*
    }
    class ElectricCar {
        +canSwapBattery() bool
        +clone() Vehicle*
    }
    class ElectricMotorbike {
        +canSwapBattery() bool
        +clone() Vehicle*
    }

    class ElectricMeter {
        -float totalKWh
        +getTotalKWh() float
        +addKWh(kwh) void
    }
    class ChargingPort {
        -string portId
        -PortType type
        -float powerKW
        -PortStatus status
        -float pricePerKWh
        -string currentSessionId
        +operator==(pId) bool
    }
    class StationBase {
        <<abstract>>
        #string stationId
        #string name
        #string address
        #ElectricMeter meter
        #double latitude
        #double longitude
        +isVehicleSupported(v)* bool
        +calculateServiceCost(e, p)* float
        +getAvailableUnits()* int
        +getMapStatusCode()* int
        +getMapStatusSummary()* string
    }
    class ChargingStation {
        -MyVector~ChargingPort~ ports
        +addPort(port) void
        +removePort(portId) bool
        +getPortById(portId) ChargingPort*
    }
    class SwapStation {
        -int totalSlots
        -int availableBatteries
        -float swapFee
        +consumeOneBattery() bool
        +restockAllBatteries() void
    }

    class ChargingSession {
        -string sessionId
        -string customerId
        -string stationId
        -string portId
        -long long startTime
        -long long endTime
        -float energyKWh
        -float cost
        -bool isActive
        +endSession(endT, e, c) void
    }
    class Invoice {
        -string invoiceId
        -string sessionId
        -string customerId
        -float totalAmount
        -long long date
        +operator==(other) bool
    }

    class IndexedStore~T~ {
        -MyVector~T~ items
        -MyHashMap~size_t~ idIndex
        +findById(key) T*
        +add(item) void
        +removeByIdIf(key, pred) bool
        +generateNextId(prefix) string
    }

    class UserManager {
        -IndexedStore~Admin~ adminStore
        -IndexedStore~Customer~ customerStore
        -MyHashMap~size_t~ customerUserIndex
        -User* loggedInUser
        +login(u, p) bool
        +sortCustomersByBalance(asc) void
    }
    class StationManager {
        -IndexedStore~ChargingStation~ stationStore
        -IndexedStore~SwapStation~ swapStore
        -unsigned int dataVersion
        +syncStationsFromApi(apiList) int
    }
    class SessionManager {
        -IndexedStore~ChargingSession~ sessionStore
        -MyVector~Invoice~ invoices
        -MyHashMap~size_t~ activeCustIndex
        -MyHashMap~bool~ customerHistorySet
        -MyHashMap~float~ stationKWhMap
        +startSession(...) bool
        +endSession(...) bool
        +swapBattery(...) bool
        +getInvoicesForDisplay() MyVector~Invoice~
    }

    class IScreen {
        <<interface>>
        +draw()* void
        +handleShortcuts() void
        +getHelpText()* string
        +usesMapKeyboard() bool
    }
    class AdminScreenBase {
        #AppUI app
        +handleShortcuts() void
    }
    class AppUI {
        -IScreen* screens
        -MyVector~CachedTile~ tileCache
        -MyHashMap~size_t~ tileCacheIndex
        +UpdateDrawFrame() void
    }

    class Database {
        +initialize() bool
        +saveAll(...) bool
    }
    class OdbcStmt {
        -SQLHSTMT hStmt
        +prepare(sql) void
        +execute() void
    }
    class OdbcTransaction {
        -bool committed
        +commit() void
    }
    class DbException {
        +what() char*
    }

    User <|-- Admin
    User <|-- Customer
    Vehicle <|-- ElectricCar
    Vehicle <|-- ElectricMotorbike
    Customer *-- Vehicle : so huu
    StationBase <|-- ChargingStation
    StationBase <|-- SwapStation
    StationBase *-- ElectricMeter : dong ho dien
    ChargingStation *-- ChargingPort : danh sach cong

    UserManager *-- IndexedStore : quan ly User
    StationManager *-- IndexedStore : quan ly Tram
    SessionManager *-- IndexedStore : quan ly Phien
    SessionManager *-- Invoice : luu hoa don
    SessionManager ..> ChargingSession : dieu phoi

    IScreen <|-- LoginScreen
    IScreen <|-- AdminScreenBase
    AdminScreenBase <|-- AdminScreens
    IScreen <|-- CustomerScreens
    AppUI *-- IScreen : da hinh man hinh
    AppUI o-- UserManager
    AppUI o-- StationManager
    AppUI o-- SessionManager

    Database ..> OdbcStmt : RAII
    Database ..> OdbcTransaction : RAII
    Database ..> DbException : throws
```

**Hình 4.2:** Biểu đồ quan hệ thực thể (ERD) cơ sở dữ liệu SQL Server `EVC_System` (7 bảng chuẩn hóa).

```mermaid
erDiagram
    Admins {
        nvarchar id PK "NVARCHAR(32) NOT NULL"
        nvarchar username UK "NVARCHAR(64) UNIQUE"
        nvarchar password "NVARCHAR(128) NOT NULL"
    }

    Customers {
        nvarchar id PK "NVARCHAR(32) NOT NULL"
        nvarchar username UK "NVARCHAR(64) UNIQUE"
        nvarchar password "NVARCHAR(128) NOT NULL"
        nvarchar name "NVARCHAR(128) NOT NULL"
        nvarchar phone "NVARCHAR(32)"
        nvarchar licensePlate "NVARCHAR(32)"
        nvarchar carModel "NVARCHAR(128)"
        float batteryCapacity "CHECK > 0, DEFAULT 75.0"
        float balance "CHECK >= 0, DEFAULT 0.0"
        float batteryPercent "CHECK 0..100, DEFAULT 30.0"
        int vehicleType "CHECK IN (0,1)"
    }

    Stations {
        nvarchar stationId PK "NVARCHAR(32) NOT NULL"
        nvarchar name "NVARCHAR(128) NOT NULL"
        nvarchar address "NVARCHAR(256) NOT NULL"
        float totalKWh "CHECK >= 0, DEFAULT 0.0"
        float latitude "WGS84, DEFAULT 0.0"
        float longitude "WGS84, DEFAULT 0.0"
    }

    Ports {
        nvarchar stationId PK,FK "FK -> Stations (CASCADE)"
        nvarchar portId PK "NVARCHAR(32) NOT NULL"
        int type "0:AC, 1:DC Fast, 2:Super"
        float powerKW "CHECK > 0"
        int status "0:Avail, 1:Occ, 2:Maint"
        float pricePerKWh "CHECK >= 0"
        nvarchar currentSessionId "CHECK status != 1 OR len > 0"
    }

    SwapStations {
        nvarchar stationId PK "NVARCHAR(32) NOT NULL"
        nvarchar name "NVARCHAR(128) NOT NULL"
        nvarchar address "NVARCHAR(256) NOT NULL"
        int totalSlots "CHECK > 0"
        int availableBatteries "CHECK 0..totalSlots"
        float swapFee "CHECK > 0"
        float totalKWh "CHECK >= 0"
        float latitude "WGS84"
        float longitude "WGS84"
    }

    Sessions {
        nvarchar sessionId PK "NVARCHAR(64) NOT NULL"
        nvarchar customerId FK "FK -> Customers (CASCADE)"
        nvarchar stationId "Station or SwapStation ID"
        nvarchar portId "Port ID or SWAP"
        bigint startTime "CHECK > 0"
        bigint endTime "CHECK active/end logic"
        float energyKWh "CHECK >= 0"
        float cost "CHECK >= 0"
        bit isActive "1:Active, 0:Ended"
    }

    Invoices {
        nvarchar invoiceId PK "NVARCHAR(64) NOT NULL"
        nvarchar sessionId UK,FK "UNIQUE FK -> Sessions (CASCADE)"
        nvarchar customerId FK "FK -> Customers"
        float totalAmount "CHECK >= 0"
        bigint date "CHECK > 0"
    }

    Stations ||--o{ Ports : "co nhieu cong sac (CASCADE)"
    Customers ||--o{ Sessions : "thuc hien phien (CASCADE)"
    Customers ||--o{ Invoices : "thanh toan"
    Sessions ||--o| Invoices : "sinh hoa don 1-1 (CASCADE)"
```

**Bảng 4.3:** Đặc tả thuộc tính, phương thức và vai trò của các lớp chính trong hệ thống.

| Lớp | Tệp | Thuộc tính chính | Phương thức trọng tâm | Vai trò trong kiến trúc |
| :--- | :---: | :--- | :--- | :--- |
| `User`, `Admin`, `Customer` | `Models.h/.cpp` | `id`, `username`, `password`, `role`, `name`, `phone`, `balance`, `Vehicle* vehicle` | `checkPassword`, `deductBalance`, `addBalance`, `getRoleName` (ảo), `==`, `<`, `>` | Biểu diễn người dùng và quản lý ví + phương tiện (Rule of Three). |
| `Vehicle`, `ElectricCar`, `ElectricMotorbike` | `Models.h/.cpp` | `licensePlate`, `model`, `batteryCapacity`, `batteryPercent`, `type` | `getVehicleTypeName`, `canSwapBattery`, `canChargeAtStation`, `clone` (thuần ảo) | Phân tách hành vi sạc điện và đổi pin theo loại phương tiện. |
| `StationBase`, `ChargingStation`, `SwapStation`, `ElectricMeter`, `ChargingPort` | `Models.h/.cpp` | `stationId`, `name`, `address`, `meter`, `latitude`, `longitude`, `ports`, `totalSlots`, `availableBatteries`, `swapFee` | `isVehicleSupported`, `calculateServiceCost`, `getAvailableUnits`, `getMapStatusCode`, `getMapStatusSummary`, `consumeOneBattery`, `restockAllBatteries` | Mô hình hóa trạm sạc, tủ đổi pin, đồng hồ điện và giao diện đa hình bản đồ. |
| `ChargingSession`, `Invoice` | `Models.h/.cpp` | `sessionId`, `customerId`, `stationId`, `portId`, `startTime`, `endTime`, `energyKWh`, `cost`, `isActive`, `invoiceId`, `totalAmount`, `date` | `endSession`, `==`, `<`, `>`, `<<` | Lưu vết phiên giao dịch và hóa đơn thanh toán. |
| `UserManager`, `StationManager`, `SessionManager`, `DataManager` | `Managers.h/.cpp` | 5 kho `IndexedStore`, 5 bảng băm chỉ mục phụ, `dataVersion`, `cachedDisplayInvoices`, `cachedTotalRevenue` | `login`, `sortCustomersByBalance`, `syncStationsFromApi`, `startSession`, `endSession`, `swapBattery`, `getInvoicesForDisplay`, `loadAll`, `saveAll` | Tầng nghiệp vụ trung tâm, quản lý chỉ mục $O(1)$ và đồng bộ CSDL. |
| `Database` (`OdbcStmt`, `OdbcTransaction`, `DbException`) | `Database.h/.cpp` | `SQLHENV`, `SQLHDBC`, `SQLHSTMT`, `committed` | `initialize`, `loadUsers`, `saveUsers` (`MERGE`), `loadStations`, `saveAll`, `queryRows`, `execBatch`, `runDbAction` | Giao tiếp SQL Server ODBC an toàn RAII, ACID Transaction và ngoại lệ. |
| `MapService` | `MapService.h/.cpp` | 4 worker threads, `g_tileReqQueue`, `g_tileDoneQueue`, `g_tileRequested`, `g_sharedSession` | `haversineKm`, `isInDaNang`, `latLonToWorldPixel`, `requestCurrentLocationAsync`, `requestVinFastStationsAsync`, `requestRouteAsync`, `requestTile` | Dịch vụ bản đồ, định vị, đồng bộ trạm VinFast và chỉ đường OSRM đa luồng. |
| `AppUI` & `IScreen` (9 màn hình) | `UI.h/.cpp`, `UIAdmin.cpp`, `UICustomer.cpp`, `UIMap.cpp` | `IScreen* screens[STATE_COUNT]`, `tileCache` (LRU 256), `cachedMapEntries`, `ToastManager` | `UpdateDrawFrame`, `ensureMapEntriesCache`, `FocusNearestStation`, `DrawStationMapPanel`, `DrawCustomerCharging` | Điều phối giao diện Raylib 60 FPS thuần bàn phím và trực quan hóa bản đồ. |

---

## 4.2. Kết quả

### 4.2.1. Giao diện chính của chương trình

Toàn bộ giao diện được xây dựng bằng thư viện **Raylib** với hệ thống thiết kế thống nhất (`Theme.h/.cpp`): bảng màu xanh dương chủ đạo Bách Khoa (`#1D63DC`), thanh bên tối (`#0D1321`), thẻ trắng đổ bóng bo góc có thanh màu nhấn bên trái (`Theme::AccentCard`), phông chữ **Segoe UI** đầy đủ dấu tiếng Việt với hai mức texture atlas (64 px và 128 px), co giãn tự động theo mọi độ phân giải màn hình (1280×720, 1600×900, 1920×1080) và thanh gợi ý phím tắt động ở đáy màn hình.

Dưới đây là đặc tả 8 giao diện chính của chương trình cùng khung vị trí chèn ảnh chụp màn hình thực tế từ `EVC_System.exe`:

---

#### [Vị trí chèn Hình 4.3: Giao diện Màn hình Đăng nhập (`LoginScreen`)]

> **Hình 4.3:** Giao diện Màn hình Đăng nhập (`LoginScreen`) thiết kế chia đôi với nền Trường ĐH Bách Khoa Đà Nẵng, hộp đăng nhập có viền Focus Ring bàn phím và tùy chọn hiện mật khẩu.
> - *Mô tả:* Nửa trái hiển thị ảnh nền `assets/login_bg.png` phủ chuyển sắc mượt sang nền sáng kèm nhãn `PBL2 QUẢN LÝ TRẠM SẠC` và địa chỉ `54 Nguyễn Lương Bằng, Q. Liên Chiểu, TP. Đà Nẵng`; nửa phải là thẻ đăng nhập hỗ trợ di chuyển `↑↓`/`Tab`, checkbox *"Hiện mật khẩu"* và thông báo lỗi định danh chi tiết.

---

#### [Vị trí chèn Hình 4.4: Giao diện Tổng quan Quản trị viên (`AdminDashboardScreen`)]

> **Hình 4.4:** Giao diện Tổng quan Quản trị viên (`AdminDashboardScreen`) gồm 4 thẻ KPI thống kê và lưới trạng thái thời gian thực của các cổng sạc & tủ đổi pin.
> - *Mô tả:* Hàng trên hiển thị 4 thẻ thống kê (*Cổng sạc trống*, *Đang sạc*, *Khách hàng*, *Tổng doanh thu*); bên dưới là lưới 4 cột liệt kê từng trụ sạc (`P01 • ST01`, loại cổng, công suất, đơn giá hoặc tên khách đang sạc) và tủ đổi pin (`SW01`, số pin đầy/tổng ngăn) phân biệt rõ theo 3 màu trạng thái Trống / Đang sạc / Bảo trì.

---

#### [Vị trí chèn Hình 4.5: Giao diện Quản lý Trạm sạc, Cổng sạc & Tủ đổi pin (`AdminStationsScreen`)]

> **Hình 4.5:** Giao diện Quản lý Trạm sạc, Cổng sạc & Tủ đổi pin (`AdminStationsScreen`) với panel Đồng bộ API VinFast Đà Nẵng và danh sách trạm/cổng/tủ pin.
> - *Mô tả:* Thanh công cụ hỗ trợ mở nhanh panel *Đồng bộ API VinFast*, biểu mẫu *+ Thêm tủ đổi pin*, *+ Thêm trạm sạc*; bên dưới chia hai khu vực rõ ràng: danh sách trạm sạc kèm đồng hồ điện (kWh), thao tác sửa/thêm cổng/sửa giá/bảo trì/xóa cổng và danh sách tủ đổi pin kèm nút *"Nạp đầy pin"*.

---

#### [Vị trí chèn Hình 4.6: Giao diện Bản đồ trạm sạc VinFast Đà Nẵng & Chỉ đường OSRM]

> **Hình 4.6:** Giao diện Bản đồ trạm sạc VinFast Đà Nẵng & chỉ đường OSRM (`AdminMapScreen` / Tab *Bản đồ & Chỉ đường* của Khách hàng).
> - *Mô tả:* Khung trái hiển thị bản đồ nền TP. Đà Nẵng (Esri/OSM Tiles), vị trí *"Bạn ở đây"*, các ghim màu trạng thái kèm số cổng trống (hoặc chữ `P` cho tủ đổi pin), tuyến đường bộ xanh dương từ OSRM kèm banner quãng đường (`km`) & thời gian dự kiến (`phút`); cột phải hiển thị danh sách trạm đã sắp xếp theo khoảng cách Haversine, ô lọc không dấu và thẻ chi tiết trạm đang chọn.

---

#### [Vị trí chèn Hình 4.7: Giao diện Quản lý Khách hàng & Hộp thoại Nạp tiền ví]

> **Hình 4.7:** Giao diện Quản lý Khách hàng (`AdminCustomersScreen`) và Hộp thoại Nạp tiền vào ví điện tử (`DrawAdminTopupModal`).
> - *Mô tả:* Hiển thị thanh tìm kiếm tiếng Việt không dấu, hai nút sắp xếp `Số dư tăng`/`Số dư giảm`, bảng `UI::Table` 7 cột có nhãn màu phân biệt *Ô tô điện* (xanh) / *Xe máy điện* (tím) và hộp thoại nạp tiền với 4 nút mệnh giá nhanh (`+50.000` đến `+500.000 VNĐ`) cùng ô nhập tùy ý.

---

#### [Vị trí chèn Hình 4.8: Giao diện Tra cứu & Sắp xếp Hóa đơn toàn hệ thống (`AdminInvoicesScreen`)]

> **Hình 4.8:** Giao diện Quản lý Hóa đơn & Thanh toán (`AdminInvoicesScreen`) hỗ trợ lọc đa trường và 4 chế độ sắp xếp ổn định.
> - *Mô tả:* Ô tìm kiếm lọc tức thì theo mã hóa đơn, khách hàng hoặc trạm sạc/tủ đổi pin; 4 nút sắp xếp *Tiền tăng*, *Tiền giảm*, *Mới nhất*, *Cũ nhất* hiển thị mũi tên chỉ báo hướng ngay trên tiêu đề cột bảng.

---

#### [Vị trí chèn Hình 4.9: Giao diện Sạc điện thời gian thực của Khách hàng (`CustomerChargingScreen`)]

> **Hình 4.9:** Giao diện Sạc điện thời gian thực (`CustomerChargingScreen`) với thanh tiến trình % pin, 4 chỉ số mô phỏng tốc độ 60x và nút *DỪNG SẠC & THANH TOÁN*.
> - *Mô tả:* Hiển thị tên trạm/cổng/công suất đang sạc, thanh tiến trình % pin cập nhật liên tục, 4 thẻ thông số (*Thời gian đã sạc 60x*, *Điện năng đã nạp / Còn thiếu*, *Chi phí tạm tính*, *Số dư ví hiện tại*) cùng cảnh báo cơ chế tự ngắt an toàn khi đầy 100% pin hoặc chạm số dư ví.

---

#### [Vị trí chèn Hình 4.10: Giao diện Biên lai Hóa đơn điện tử (`CustomerReceiptScreen`)]

> **Hình 4.10:** Giao diện Biên lai Hóa đơn điện tử (`CustomerReceiptScreen`) xuất ngay sau khi kết thúc phiên sạc hoặc đổi pin xe máy điện.
> - *Mô tả:* Hiển thị nhãn *Thanh toán thành công*, khung lý do kết thúc phiên (`receiptStopReason`), mã hóa đơn (`INV_...`), thông tin khách hàng & phương tiện, điểm dịch vụ, điện năng & mức pin sau dịch vụ, tổng tiền đã thanh toán và số dư ví còn lại.

---

**Bảng 4.4:** Hướng dẫn trạng thái màn hình và phím tắt thao tác để chụp ảnh giao diện thực tế từ `EVC_System.exe` (khuyến nghị độ phân giải 1600×900 hoặc 1920×1080 ở chế độ cửa sổ phóng to mặc định).

| Hình | Màn hình cần chụp | Tài khoản & Trạng thái chuẩn bị | Phím tắt thao tác trên bàn phím |
| :---: | :--- | :--- | :--- |
| **Hình 4.3** | Đăng nhập | Mở `EVC_System.exe`, gõ `admin` vào ô Tên đăng nhập | `Tab` / `↓` di chuyển để lộ rõ Focus Ring |
| **Hình 4.4** | Admin Dashboard | Đăng nhập `admin` / `admin123` (màn hình mặc định sau đăng nhập) | `F1` (nếu muốn thấy trạng thái *Đang sạc*, cho 1 khách sạc trước hoặc chụp trực tiếp lưới trụ) |
| **Hình 4.5** | Quản lý Trạm & Cổng | Ở phiên Admin, mở panel Đồng bộ API hoặc hiển thị danh sách trạm Đà Nẵng đã đồng bộ | Nhấn `F2` → `↑↓←→` chọn nút *"Đồng bộ API VinFast"* → `Enter` |
| **Hình 4.6** | Bản đồ & Chỉ đường OSRM | Ở phiên Admin (`F3`) hoặc Khách hàng (`F2`), đã đồng bộ 13 trạm Đà Nẵng | Nhấn `N` để tìm trạm trống gần nhất & chờ 1 giây để vẽ xong tuyến đường OSRM; nhấn `+`/`-` chỉnh zoom `Z13`–`Z14` đẹp nhất |
| **Hình 4.7** | Quản lý Khách hàng & Nạp ví | Ở phiên Admin, mở hộp thoại Nạp tiền trên tài khoản `C01` (hoặc chụp 2 ảnh: bảng + modal) | Nhấn `F4` → di chuyển `↓`/`→` đến nút `+ Nạp tiền` → `Enter` |
| **Hình 4.8** | Quản lý Hóa đơn | Ở phiên Admin, bật sắp xếp *Mới nhất* hoặc *Tiền giảm* | Nhấn `F5` → `→` chọn nút *"Tiền giảm"* hoặc *"Mới nhất"* → `Enter` |
| **Hình 4.9** | Khách hàng đang sạc 60x | Đăng nhập `khach1` / `123` (pin 30%), chọn cổng `P02` (60 kW) | Ở tab `F1`, di chuyển đến nút *"Bắt đầu sạc"* → `Enter`, chờ 3–5 giây cho % pin & chi phí tăng rõ rồi chụp |
| **Hình 4.10** | Biên lai điện tử | Tiếp nối Hình 4.9 hoặc đăng nhập `xemay1` / `123` thực hiện đổi pin tại `SW01` | Nhấn `Enter` vào *"DỪNG SẠC & THANH TOÁN"* (hoặc *"Đổi pin ngay"* với `xemay1`) → chụp biên lai |

---

### 4.2.2. Kết quả thực thi của chương trình

#### a) Kết quả biên dịch sạch không cảnh báo

Toàn bộ 18 tệp mã nguồn (10.080 dòng C++11) được biên dịch kiểm chứng với trình biên dịch **GCC `g++ 14.2.0` (MSYS2 MinGW-w64)** cùng bộ cờ kiểm tra nghiêm ngặt nhất `-Wall -Wextra -std=c++11 -O2`:

```text
> g++ -Wall -Wextra -std=c++11 -O2 -finput-charset=UTF-8 -fexec-charset=UTF-8 ^
      -I. -I"C:\raylib\raylib\src" -I"EVC_System\core" -I"EVC_System\services" -I"EVC_System\ui" ^
      main.cpp EVC_System\core\Models.cpp EVC_System\core\Managers.cpp ^
      EVC_System\services\Database.cpp EVC_System\services\MapService.cpp ^
      EVC_System\ui\Theme.cpp EVC_System\ui\UIComponents.cpp ^
      EVC_System\ui\UI.cpp EVC_System\ui\UIAdmin.cpp EVC_System\ui\UICustomer.cpp EVC_System\ui\UIMap.cpp ^
      -o EVC_System.exe -L"C:\raylib\raylib\src" -lraylib -lopengl32 -lgdi32 -lwinmm -lodbc32 -lwinhttp

Ket qua: EXIT = 0 (0 loi, 0 canh bao - Clean Build).
```

#### b) Kết quả kiểm thử đơn vị (Unit Test)

Nhóm thực hiện biên dịch và chạy kịch bản kiểm thử đơn vị tự động liên kết trực tiếp với `Models.cpp`, `Managers.cpp`, `Database.cpp` và `MapService.cpp`, kiểm chứng lần lượt:
1. `MyVector<T>`: mở rộng dung lượng `cap * 2`, sao chép sâu Rule of Three, ném `std::out_of_range` ở `at()`, sắp xếp `MergeSort` ($n = 50$) và `InsertionSort` cutoff ($n = 9 \le 16$).
2. `MyHashMap<V>`: chèn 100 khóa vượt ngưỡng $\alpha > 0.75$ kích hoạt `rehash`, truy cập/cập nhật `operator[]`, xóa phần tử `remove`.
3. `MyQueue<T>`: ném `std::out_of_range` khi `front()` rỗng, xoay vòng `head`/`tail` và tự mở rộng `grow()` bảo toàn đúng thứ tự FIFO.
4. `Algorithm::containsText`: chuẩn hóa tìm kiếm chuỗi tiếng Việt có dấu / không dấu.
5. Đa hình OOP (`Customer` Rule of Three + `clone()`, `StationBase*` kiểm tra `isVehicleSupported` cho Ô tô và Xe máy điện), nghiệp vụ `UserManager`/`StationManager`/`SessionManager`, bảo toàn `getLastInvoice` sau khi sắp xếp hiển thị, và phép tính địa lý Haversine + nghịch đảo Web Mercator (sai số $< 10^{-6}$ độ).

```text
> run_unit_tests.exe
ALL_TESTS_PASSED
```

#### c) Bảng kịch bản kiểm thử hệ thống (Test Cases)

**Bảng 4.5:** Tổng hợp 12 kịch bản kiểm thử chức năng, nghiệp vụ và phi chức năng trên `EVC_System.exe`.

| Mã TC | Hạng mục kiểm thử | Kịch bản & Dữ liệu đầu vào | Kết quả kỳ vọng | Kết quả thực tế |
| :---: | :--- | :--- | :--- | :---: |
| **TC01** | Đăng nhập hợp lệ & phân quyền | Đăng nhập `admin`/`admin123`, sau đó đăng xuất (`F10`) và đăng nhập `khach1`/`123`. | `admin` vào `AdminDashboardScreen`, `khach1` vào `CustomerMenuScreen`, Toast chào đúng họ tên. | **Đạt** |
| **TC02** | Đăng nhập sai / bỏ trống | Để trống mật khẩu hoặc nhập `admin`/`sai123`. | Báo lỗi đỏ ngay dưới ô nhập tương ứng và hiển thị banner + Toast *"Sai tên đăng nhập hoặc mật khẩu!"*. | **Đạt** |
| **TC03** | Bảo toàn dữ liệu SQL Server | Admin nạp `+100.000 VNĐ` cho `C01`, thêm trạm mới, tắt ứng dụng rồi mở lại `EVC_System.exe`. | Dữ liệu nạp ví và trạm mới được lưu qua `OdbcTransaction` (`MERGE`/`INSERT`) và khôi phục chính xác 100%. | **Đạt** |
| **TC04** | Sắp xếp hóa đơn không xáo trộn hóa đơn gần nhất | Admin mở `F5`, bấm *Tiền tăng* / *Tiền giảm*; sau đó Khách hàng kiểm tra tab *Lịch sử hóa đơn* (`F3`). | Bản hiển thị Admin sắp xếp đúng tiêu chí; `sem.getLastInvoice()` và nhãn `(Mới nhất)` của khách vẫn không bị xáo trộn. | **Đạt** |
| **TC05** | Sạc xe tự ngắt khi đầy 100% pin | Khách `khach1` chỉnh pin lên `98%` ở tab `F4`, bắt đầu sạc tại trụ `DC Fast 60 kW`. | Sau vài giây mô phỏng 60x, pin chạm đúng `100.0%`, tự động ngắt, trả cổng về `AVAILABLE`, xuất biên lai ghi lý do *"Pin xe đã đầy 100%"*. | **Đạt** |
| **TC06** | Sạc xe tự ngắt khi chạm số dư ví | Tạo khách mới pin `10%` (80 kWh), ví `15.000 VNĐ`, sạc tại trụ `Supercharge 150 kW` (`5.000 VNĐ/kWh`). | Tự động ngắt khi chi phí đạt đúng `15.000 VNĐ` (nạp `3.00 kWh`), ví còn `0 VNĐ` (không âm), xuất biên lai ghi lý do *"chạm mức số dư ví"*. | **Đạt** |
| **TC07** | Đổi pin nhanh — Xe máy điện | Đăng nhập `xemay1` (`Evo200`, pin `20%`, ví `500.000 VNĐ`), chọn *"Đổi pin ngay"* tại `SW01` (`25.000 VNĐ`). | Đổi pin thành công: pin lên `100%`, ví còn `475.000 VNĐ`, số pin `SW01` giảm 1, lập phiên `SWP_...` và biên lai điện tử. | **Đạt** |
| **TC08** | Đổi pin nhanh — Từ chối Ô tô điện | Đăng nhập `khach1` (`VinFast VF8`), nhấn *"Đổi pin ngay"* tại `SW01`. | Đa hình `sw->isVehicleSupported()` trả về `false`; hệ thống từ chối và hiện thông báo *"Ô tô điện – Chỉ hỗ trợ sạc tại Trạm sạc, KHÔNG thể đổi pin..."*. | **Đạt** |
| **TC09** | Bảo vệ ràng buộc xóa dữ liệu | Thử xóa trạm đang có cổng `OCCUPIED`, hoặc xóa khách `C01` đã có hóa đơn. | Hệ thống từ chối xóa an toàn, báo lỗi chi tiết qua Toast, bảo toàn toàn vẹn khóa ngoại SQL Server. | **Đạt** |
| **TC10** | Tìm kiếm tiếng Việt không dấu | Tại bảng Khách hàng (`F4`) gõ `"nguyen van"`, tại Bản đồ gõ `"bach khoa"` hoặc `"cau rong"`. | Lọc khớp tức thì cả chuỗi có dấu (`"Trạm sạc VinFast ĐH Bách Khoa"`) nhờ `normalizeVietnamese`. | **Đạt** |
| **TC11** | Đồng bộ API VinFast Đà Nẵng & Chỉ đường OSRM | Admin nhấn *"Đồng bộ API VinFast"* (`F2`/`F3`); nhấn `P` đặt tâm ngắm, nhấn `N` tìm trạm gần nhất. | Tải đủ 13+ trạm chuẩn đất liền TP. Đà Nẵng, vẽ tuyến đường bộ xanh dương OSRM kèm `km` & `phút` mà không giật khung hình (60 FPS). | **Đạt** |
| **TC12** | Điều khiển 100% thuần bàn phím | Thao tác toàn bộ quy trình từ đăng nhập → nạp ví → điều khiển bản đồ (`WASD`, `+/-`, `[/]`, `P`, `N`) → sạc → đăng xuất mà không chạm chuột. | Mọi nút bấm, ô nhập, hộp thoại, cuộn trang và bản đồ phản hồi chính xác 100% với Focus Ring 2D rõ ràng. | **Đạt** |

---

### 4.2.3. Nhận xét

**a) Các ưu điểm nổi bật đạt được:**
- **Kiến trúc rõ ràng, chuẩn mực kỹ thuật phần mềm:** Phân tách triệt để 3 tầng `core` – `services` – `ui`, cách ly hoàn toàn Windows API (`odbc32`, `winhttp`) khỏi Raylib, đạt 0 cảnh báo biên dịch với `-Wall -Wextra -O2`.
- **Áp dụng sâu và thực chất lý thuyết CTDL & OOP:** Không cài đặt CTDL hay OOP theo kiểu đối phó; mọi cấu trúc tự xây dựng (`MyVector`, `MyHashMap`, `MyQueue`, `IndexedStore`, Dirty-Flag Cache, LRU Cache) và tính chất OOP (`Vehicle`, `StationBase`, `IScreen`, RAII `OdbcStmt`/`OdbcTransaction`, `DbException`, Templates) đều trực tiếp giải quyết bài toán hiệu năng 60 FPS và độ tin cậy giao dịch.
- **Trải nghiệm người dùng hiện đại và giàu tính thực tiễn:** Hỗ trợ giao diện tiếng Việt sắc nét, điều khiển 100% thuần bàn phím có Focus Ring 2D và tự động cuộn thông minh, tích hợp bản đồ trực tuyến TP. Đà Nẵng có bộ đệm đĩa ngoại tuyến và chỉ đường thực tế OSRM.

**b) Một số hạn chế còn tồn tại:**
- **Cơ chế đồng bộ dữ liệu tổng (`Database::saveAll`):** Hiện tại mỗi lần lưu toàn hệ thống thực hiện xóa-chèn lại theo thứ tự khóa ngoại trong 1 giao dịch ACID; tuy đảm bảo nhất quán tuyệt đối ở quy mô đồ án (vài chục đến vài trăm bản ghi), nhưng với hệ thống quy mô hàng triệu bản ghi cần nâng cấp sang ghi tăng trưởng (*incremental CRUD / unit-of-work*) cho từng thực thể.
- **Bảo mật mật khẩu & phân tán đa máy:** Mật khẩu trong bảng `dbo.Admins` và `dbo.Customers` hiện lưu dạng chuỗi rõ để thuận tiện kiểm thử tài khoản mẫu (`admin123`, `123`), chưa áp dụng hàm băm mật mã có muối (*salted hash* như Argon2/PBKDF2); ứng dụng chạy theo mô hình Desktop đơn điểm kết nối trực tiếp SQL Server cục bộ.
- **Trạng thái cổng sạc lỗi phần cứng:** Hiện `PortStatus` hỗ trợ 3 trạng thái (`AVAILABLE`, `OCCUPIED`, `MAINTENANCE`); trạng thái lỗi cảm biến phần cứng (`FAULTED`) chưa được tách riêng trong lược đồ CSDL.

---

# KẾT LUẬN VÀ HƯỚNG PHÁT TRIỂN

## a. Kết luận

Qua quá trình nghiên cứu, phân tích, thiết kế và triển khai đồ án **PBL2: Dự án Cơ sở Lập trình**, nhóm 7 đã hoàn thành trọn vẹn **"Hệ thống Quản lý Trạm sạc và Tủ đổi pin Xe điện (EVC Bách Khoa)"** đáp ứng đầy đủ các yêu cầu về học thuật lẫn tính ứng dụng thực tiễn:
1. **Về Cấu trúc Dữ liệu & Giải thuật:** Tự thiết kế và cài đặt từ đầu bằng C++11 Template bộ CTDL gồm `MyVector<T>`, `MyHashMap<V>`, `MyQueue<T>`, `IndexedStore<T, KeyExtractor>` cùng bộ đệm Dirty-Flag Cache; áp dụng thống nhất thuật toán sắp xếp ổn định `MergeSort` kết hợp `InsertionSort` cutoff ($n \le 16$), băm `FNV-1a 32-bit` đa chỉ mục ($O(1)$), bộ đệm trực tuyến `LRU Cache`, tham lam `Greedy Nearest`, chuẩn hóa tìm kiếm tiếng Việt UTF-8, `Viewport Culling` ($O(k)$) và mô phỏng sạc kẹp biên kép an toàn.
2. **Về Lập trình Hướng đối tượng:** Vận dụng đầy đủ 8 chương kiến thức `OOP1`–`OOP8`, nổi bật với 4 cây kế thừa đa hình (`User`, `Vehicle`, `StationBase`, `IScreen`), sao chép sâu Rule of Three, nạp chồng toán tử có ngữ nghĩa, lập trình tổng quát Template và cơ chế quản lý tài nguyên RAII kết hợp ngoại lệ `DbException` bảo vệ giao dịch SQL Server.
3. **Về Sản phẩm & Kiểm thử:** Xây dựng hoàn chỉnh 10.080 dòng mã trên 18 tệp, biên dịch sạch 0 cảnh báo (`-Wall -Wextra -O2`), vượt qua toàn bộ bộ kiểm thử đơn vị (`ALL_TESTS_PASSED`) và 12 kịch bản kiểm thử hệ thống, tích hợp thành công SQL Server ODBC (7 bảng chuẩn hóa), bản đồ tương tác Đà Nẵng, đồng bộ trạm sạc VinFast và dẫn đường thực tế OSRM ở tốc độ 60 FPS thuần bàn phím.

Đồ án đã giúp các thành viên trong nhóm củng cố sâu sắc tư duy thiết kế phần mềm hướng đối tượng, kỹ năng phân tích độ phức tạp thuật toán gắn với tối ưu hiệu năng thực tế cũng như kinh nghiệm làm việc nhóm chuyên nghiệp.

## b. Hướng phát triển

Trong các phiên bản tiếp theo, hệ thống có thể mở rộng theo bốn định hướng chính sau:
1. **Đặt lịch giữ cổng sạc trước (*Port Reservation*):** Bổ sung bảng `dbo.Reservations` và trạng thái cổng `RESERVED`, cho phép khách hàng đặt trước trụ sạc theo khung giờ mong muốn kèm cơ chế tự động hủy giữ chỗ nếu quá hạn bằng hàng đợi ưu tiên (*Min-Heap / Priority Queue*).
2. **Thống kê và biểu đồ trực quan doanh thu – sản lượng điện:** Tích hợp biểu đồ cột/đường trực tiếp trên `AdminDashboardScreen` thống kê doanh thu (VNĐ) và sản lượng điện (kWh) theo ngày, tuần, tháng và theo từng trạm sạc, hỗ trợ xuất báo cáo tổng hợp ra tệp CSV/Excel.
3. **Tích hợp thanh toán mã QR và nâng cao bảo mật:** Kết nối cổng thanh toán VietQR/VNPay để khách hàng tự động nạp tiền vào ví điện tử 24/7; bổ sung mã hóa mật khẩu bằng thuật toán băm mật mã kèm *salt* (SHA-256/Argon2) và cơ chế ghi tăng trưởng SQL (*Incremental Repository*).
4. **Kết nối giám sát phần cứng IoT thực tế:** Nâng cấp tầng dịch vụ sang mô hình Client–Server giao tiếp theo giao thức chuẩn công nghiệp cho trạm sạc xe điện **OCPP 1.6J / 2.0.1** (qua WebSocket/MQTT) để đọc trực tiếp điện áp, dòng điện, nhiệt độ trụ sạc và phát hiện trạng thái lỗi phần cứng (`FAULTED`) theo thời gian thực.

---

# TÀI LIỆU THAM KHẢO

[1] TS. Lê Thị Mỹ Hạnh, *Bài giảng Lập trình Hướng đối tượng (OOP1 – OOP8)*, Khoa Công nghệ Thông tin, Trường Đại học Bách Khoa – Đại học Đà Nẵng.

[2] Thomas H. Cormen, Charles E. Leiserson, Ronald L. Rivest, Clifford Stein, *Introduction to Algorithms (3rd Edition)*, The MIT Press, 2009 (kèm bộ bài giảng Cấu trúc Dữ liệu & Giải thuật: *Lectures 1–2 InsertionSort & MergeSort, Lecture 3 Asymptotic Analysis, Lectures 4–5 Recurrences, Lecture 6 Online Algorithms, Lecture 13 Hash Tables, Lectures 20–21 Greedy Algorithms*).

[3] Ramon Santamaria (raysan5), *Raylib — A simple and easy-to-use library to enjoy videogames programming*, https://www.raylib.com/, truy cập tháng 12/2026.

[4] Microsoft Learn, *Microsoft ODBC Driver for SQL Server & ODBC Programmer's Reference*, https://learn.microsoft.com/en-us/sql/odbc/reference/odbc-programmer-s-reference, truy cập tháng 12/2026.

[5] Microsoft Learn, *Windows HTTP Services (WinHTTP) Reference*, https://learn.microsoft.com/en-us/windows/win32/winhttp/winhttp-start-page, truy cập tháng 12/2026.

[6] OpenStreetMap Foundation, *Nominatim Search API Documentation & Slippy Map Tilenames (Web Mercator EPSG:3857)*, https://nominatim.org/release-docs/latest/api/Search/ và https://wiki.openstreetmap.org/wiki/Slippy_map_tilenames, truy cập tháng 12/2026.

[7] Project OSRM, *Open Source Routing Machine (OSRM) HTTP API Documentation*, https://project-osrm.org/docs/v5.24.0/api/, truy cập tháng 12/2026.

[8] Glenn Fowler, Landon Curt Noll, Kiem-Phong Vo, *The FNV Non-Cryptographic Hash Algorithm (FNV-1a)*, IETF Internet-Draft, https://datatracker.ietf.org/doc/html/draft-eastlake-fnv, truy cập tháng 12/2026.
