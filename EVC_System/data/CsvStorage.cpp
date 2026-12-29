#include "CsvStorage.h"
#include <cstdio>
#include <cstdlib>
#include <direct.h>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace std;

// =====================================================================
// CÀI ĐẶT TẦNG TRUY XUẤT DỮ LIỆU CSV (DATA ACCESS LAYER)
// - Định dạng: UTF-8, phân tách cột bằng ký tự '|'
// - Lưu trữ cục bộ thuần C++ chuẩn, không phụ thuộc hệ quản trị CSDL ngoài
// - Áp dụng RAII (ifstream/ofstream), Function Template và CsvException
// =====================================================================

namespace {

    const string DATA_DIR           = "Data";
    const string FILE_ADMINS        = "Data/admins.csv";
    const string FILE_CUSTOMERS     = "Data/customers.csv";
    const string FILE_STATIONS      = "Data/stations.csv";
    const string FILE_PORTS         = "Data/ports.csv";
    const string FILE_SWAP_STATIONS = "Data/swap_stations.csv";
    const string FILE_SESSIONS      = "Data/sessions.csv";
    const string FILE_INVOICES      = "Data/invoices.csv";

    bool g_ready = false;
    string g_lastError = "";

    /**
     * @brief Chức năng: Loại bỏ dấu UTF-8 BOM (nếu có) và ký tự xuống dòng '\r' ở cuối dòng.
     *        Nhiệm vụ: Giúp đọc an toàn các tệp CSV kể cả khi người dùng mở/lưu bằng Excel hoặc Notepad.
     */
    string cleanLine(string line, bool isFirstLine) {
        if (isFirstLine && line.size() >= 3 &&
            (unsigned char)line[0] == 0xEF &&
            (unsigned char)line[1] == 0xBB &&
            (unsigned char)line[2] == 0xBF) {
            line.erase(0, 3);
        }
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) {
            line.pop_back();
        }
        return line;
    }

    /**
     * @brief Chức năng: Xóa khoảng trắng thừa ở hai đầu chuỗi.
     *        Nhiệm vụ: Chuẩn hóa dữ liệu trước khi kiểm tra rỗng hoặc chuyển đổi kiểu số.
     */
    string trimStr(const string& s) {
        size_t start = s.find_first_not_of(" \t\r\n");
        if (start == string::npos) return "";
        size_t end = s.find_last_not_of(" \t\r\n");
        return s.substr(start, end - start + 1);
    }

    /**
     * @brief Chức năng: Làm sạch chuỗi văn bản trước khi ghi xuống một ô CSV.
     *        Nhiệm vụ: Thay thế ký tự phân tách '|' và ký tự xuống dòng để không làm hỏng cấu trúc cột CSV.
     */
    string sanitizeField(const string& raw) {
        string out;
        out.reserve(raw.size());
        for (size_t i = 0; i < raw.size(); ++i) {
            char c = raw[i];
            if (c == '|') out.push_back('-');
            else if (c == '\r' || c == '\n') out.push_back(' ');
            else out.push_back(c);
        }
        return out;
    }

    /**
     * @brief Chức năng: Tách một dòng CSV thành mảng các cột theo ký tự phân tách delim.
     *        Nhiệm vụ: Bảo toàn cả ô rỗng nằm giữa hoặc ở cuối dòng (VD: currentSessionId rỗng).
     */
    MyVector<string> splitCsvLine(const string& line, char delim = '|') {
        MyVector<string> cols;
        size_t start = 0;
        while (true) {
            size_t pos = line.find(delim, start);
            if (pos == string::npos) {
                cols.push_back(line.substr(start));
                break;
            }
            cols.push_back(line.substr(start, pos - start));
            start = pos + 1;
        }
        return cols;
    }

    /**
     * @brief Chức năng: Chuyển chuỗi sang số nguyên int một cách an toàn.
     *        Nhiệm vụ: Trả về defaultVal nếu chuỗi rỗng hoặc sai định dạng, tránh dừng đột ngột.
     */
    int safeToInt(const string& s, int defaultVal = 0) {
        string t = trimStr(s);
        if (t.empty()) return defaultVal;
        try {
            return stoi(t);
        } catch (...) {
            return defaultVal;
        }
    }

    /**
     * @brief Chức năng: Chuyển chuỗi sang số nguyên 64-bit long long một cách an toàn.
     *        Nhiệm vụ: Đọc các mốc thời gian Unix timestamp trong sessions.csv và invoices.csv.
     */
    long long safeToLongLong(const string& s, long long defaultVal = 0) {
        string t = trimStr(s);
        if (t.empty()) return defaultVal;
        try {
            return stoll(t);
        } catch (...) {
            return defaultVal;
        }
    }

    /**
     * @brief Chức năng: Chuyển chuỗi sang số thực float một cách an toàn.
     *        Nhiệm vụ: Đọc công suất, đơn giá, số dư, dung lượng pin, % pin và kWh.
     */
    float safeToFloat(const string& s, float defaultVal = 0.0f) {
        string t = trimStr(s);
        if (t.empty()) return defaultVal;
        try {
            return stof(t);
        } catch (...) {
            return defaultVal;
        }
    }

    /**
     * @brief Chức năng: Chuyển chuỗi sang số thực double một cách an toàn.
     *        Nhiệm vụ: Đọc tọa độ GPS (latitude, longitude) với độ chính xác cao.
     */
    double safeToDouble(const string& s, double defaultVal = 0.0) {
        string t = trimStr(s);
        if (t.empty()) return defaultVal;
        try {
            return stod(t);
        } catch (...) {
            return defaultVal;
        }
    }

    /**
     * @brief Chức năng: Định dạng số thực dạng thập phân cố định (không dùng ký hiệu khoa học e+).
     *        Nhiệm vụ: Chống lỗi định dạng kiểu 1.5e+06 khi lưu số dư ví hoặc tọa độ GPS ra CSV.
     */
    string formatFixed(double val, int precision) {
        ostringstream oss;
        oss << fixed << setprecision(precision) << val;
        return oss.str();
    }

    /**
     * @brief Chức năng: Đảm bảo thư mục lưu trữ Data/ đã tồn tại trên ổ đĩa.
     *        Nhiệm vụ: Gọi _mkdir("Data") để sẵn sàng ghi tệp CSV khi chạy lần đầu.
     */
    void ensureDataDirectory() {
        _mkdir(DATA_DIR.c_str());
    }

    /**
     * @brief Chức năng: Hàm mẫu đọc từng dòng dữ liệu của một tệp CSV và gọi callback onRow.
     *        Nhiệm vụ: Tự động mở tệp (RAII ifstream), bỏ qua dòng tiêu đề đầu tiên,
     *        làm sạch ký tự BOM/CRLF và truyền mảng cột đã tách cho hàm xử lý đối tượng.
     */
    template <typename RowHandler>
    void readCsvRows(const string& path, RowHandler onRow) {
        ifstream fin(path.c_str(), ios::in | ios::binary);
        if (!fin.is_open()) {
            // Tệp chưa tồn tại được xem là bảng rỗng, không ném lỗi chết ứng dụng
            return;
        }
        string line;
        bool firstLine = true;
        while (getline(fin, line)) {
            line = cleanLine(line, firstLine);
            if (firstLine) {
                firstLine = false;
                continue; // Bỏ qua dòng tiêu đề cột (header)
            }
            if (trimStr(line).empty()) continue;
            MyVector<string> cols = splitCsvLine(line, '|');
            onRow(cols);
        }
    }

    /**
     * @brief Chức năng: Hàm mẫu ghi danh sách đối tượng ra tệp CSV theo cơ chế ghi an toàn qua tệp tạm.
     *        Nhiệm vụ: Ghi toàn bộ nội dung vào tệp .tmp, kiểm tra trạng thái luồng ghi (ném CsvException nếu lỗi)
     *        rồi thay thế tệp đích để hạn chế mất dữ liệu khi gián đoạn.
     */
    template <typename T, typename RowFormatter>
    void writeCsvFile(const string& path, const string& header, const MyVector<T>& items, RowFormatter formatRow) {
        ensureDataDirectory();
        string tmpPath = path + ".tmp";
        {
            ofstream fout(tmpPath.c_str(), ios::out | ios::binary | ios::trunc);
            if (!fout.is_open()) {
                throw CsvException("Không thể mở tệp để ghi: " + tmpPath);
            }
            fout << header << "\n";
            for (size_t i = 0; i < items.size(); ++i) {
                fout << formatRow(items[i]) << "\n";
            }
            fout.flush();
            if (!fout.good()) {
                throw CsvException("Lỗi trong quá trình ghi dữ liệu xuống tệp: " + tmpPath);
            }
        }
        remove(path.c_str());
        if (rename(tmpPath.c_str(), path.c_str()) != 0) {
            remove(tmpPath.c_str());
            throw CsvException("Không thể cập nhật tệp CSV đích: " + path);
        }
    }

    /**
     * @brief Chức năng: Ghi toàn bộ danh sách cổng sạc thuộc tất cả các trạm ra tệp Data/ports.csv.
     *        Nhiệm vụ: Trải phẳng danh sách ports của từng ChargingStation kèm stationId làm khóa ngoại.
     */
    void writePortsFile(const MyVector<ChargingStation>& stations) {
        ensureDataDirectory();
        string tmpPath = FILE_PORTS + ".tmp";
        {
            ofstream fout(tmpPath.c_str(), ios::out | ios::binary | ios::trunc);
            if (!fout.is_open()) {
                throw CsvException("Không thể mở tệp để ghi: " + tmpPath);
            }
            fout << "stationId|portId|type|powerKW|status|pricePerKWh|currentSessionId\n";
            for (size_t i = 0; i < stations.size(); ++i) {
                const ChargingStation& st = stations[i];
                const MyVector<ChargingPort>& ports = st.getPorts();
                for (size_t j = 0; j < ports.size(); ++j) {
                    const ChargingPort& p = ports[j];
                    fout << sanitizeField(st.getStationId()) << "|"
                         << sanitizeField(p.getPortId()) << "|"
                         << (int)p.getType() << "|"
                         << formatFixed(p.getPowerKW(), 2) << "|"
                         << (int)p.getStatus() << "|"
                         << formatFixed(p.getPricePerKWh(), 2) << "|"
                         << sanitizeField(p.getCurrentSessionId()) << "\n";
                }
            }
            fout.flush();
            if (!fout.good()) {
                throw CsvException("Lỗi ghi dữ liệu xuống tệp cổng sạc: " + tmpPath);
            }
        }
        remove(FILE_PORTS.c_str());
        if (rename(tmpPath.c_str(), FILE_PORTS.c_str()) != 0) {
            remove(tmpPath.c_str());
            throw CsvException("Không thể cập nhật tệp CSV cổng sạc: " + FILE_PORTS);
        }
    }

    /**
     * @brief Chức năng: Bọc thực thi tập trung mọi thao tác CSV trong khối try-catch.
     *        Nhiệm vụ: Bắt CsvException/std::exception, lưu thông báo vào g_lastError và trả về false nếu lỗi.
     */
    template <typename Action>
    bool runCsvAction(Action fn) {
        if (!g_ready) {
            CsvStorage::initialize();
        }
        try {
            fn();
            g_lastError = "";
            return true;
        } catch (const exception& ex) {
            g_lastError = ex.what();
            cerr << "[CsvStorage] Lỗi: " << g_lastError << endl;
            return false;
        }
    }

} // anonymous namespace

// =====================================================================
// CÀI ĐẶT CÁC PHƯƠNG THỨC CÔNG KHAI CỦA CSV STORAGE
// =====================================================================

/**
 * @brief Chức năng: Khởi tạo môi trường lưu trữ CSV trong thư mục Data/.
 *        Nhiệm vụ: Tạo thư mục Data/ nếu chưa có và bật cờ sẵn sàng g_ready.
 */
bool CsvStorage::initialize() {
    ensureDataDirectory();
    g_ready = true;
    g_lastError = "";
    return true;
}

/**
 * @brief Chức năng: Kết thúc phiên làm việc với tầng lưu trữ CSV.
 *        Nhiệm vụ: Đặt lại cờ trạng thái g_ready và xóa thông báo lỗi.
 */
void CsvStorage::shutdown() {
    g_ready = false;
    g_lastError = "";
}

/**
 * @brief Chức năng: Kiểm tra trạng thái sẵn sàng của tầng lưu trữ CSV.
 *        Nhiệm vụ: Trả về giá trị g_ready.
 */
bool CsvStorage::isReady() {
    return g_ready;
}

/**
 * @brief Chức năng: Lấy thông điệp lỗi gần nhất phát sinh khi đọc/ghi CSV.
 *        Nhiệm vụ: Trả về chuỗi g_lastError.
 */
string CsvStorage::getLastError() {
    return g_lastError;
}

/**
 * @brief Chức năng: Nạp dữ liệu Admin và Customer từ các tệp CSV vào đối tượng OOP.
 *        Nhiệm vụ: Đọc Data/admins.csv và Data/customers.csv, kiểm tra tính hợp lệ từng cột
 *        và thêm các đối tượng Admin, Customer hoàn chỉnh vào mảng đầu ra.
 */
bool CsvStorage::loadUsers(MyVector<Admin>& admins, MyVector<Customer>& customers) {
    return runCsvAction([&]() {
        readCsvRows(FILE_ADMINS, [&](const MyVector<string>& c) {
            if (c.size() < 3) return;
            string id = trimStr(c[0]);
            string user = trimStr(c[1]);
            string pass = c[2];
            if (id.empty() || user.empty() || pass.empty()) return;
            admins.push_back(Admin(id, user, pass));
        });

        readCsvRows(FILE_CUSTOMERS, [&](const MyVector<string>& c) {
            if (c.size() < 10) return;
            string id = trimStr(c[0]);
            string user = trimStr(c[1]);
            string pass = c[2];
            string name = c[3];
            if (id.empty() || user.empty() || pass.empty()) return;
            string phone = c[4];
            string plate = c[5];
            string model = c[6];
            float cap = safeToFloat(c[7], 75.0f);
            if (cap <= 0.0f) cap = 75.0f;
            float bal = safeToFloat(c[8], 0.0f);
            if (bal < 0.0f) bal = 0.0f;
            float batPct = safeToFloat(c[9], 30.0f);
            int vt = (c.size() >= 11) ? safeToInt(c[10], 0) : 0;
            VehicleType vType = (vt == 1) ? VEHICLE_MOTORBIKE : VEHICLE_CAR;
            customers.push_back(Customer(id, user, pass, name, phone, plate, model, cap, bal, batPct, vType));
        });
    });
}

/**
 * @brief Chức năng: Lưu toàn bộ Admin và Customer xuống tệp CSV.
 *        Nhiệm vụ: Ghi Data/admins.csv và Data/customers.csv theo đúng thứ tự cột chuẩn.
 */
bool CsvStorage::saveUsers(const MyVector<Admin>& admins, const MyVector<Customer>& customers) {
    return runCsvAction([&]() {
        writeCsvFile(FILE_ADMINS, "id|username|password", admins, [](const Admin& a) {
            return sanitizeField(a.getId()) + "|" +
                   sanitizeField(a.getUsername()) + "|" +
                   sanitizeField(a.getPassword());
        });

        writeCsvFile(
            FILE_CUSTOMERS,
            "id|username|password|name|phone|licensePlate|carModel|batteryCapacity|balance|batteryPercent|vehicleType",
            customers,
            [](const Customer& c) {
                return sanitizeField(c.getId()) + "|" +
                       sanitizeField(c.getUsername()) + "|" +
                       sanitizeField(c.getPassword()) + "|" +
                       sanitizeField(c.getName()) + "|" +
                       sanitizeField(c.getPhone()) + "|" +
                       sanitizeField(c.getLicensePlate()) + "|" +
                       sanitizeField(c.getCarModel()) + "|" +
                       formatFixed(c.getBatteryCapacity(), 2) + "|" +
                       formatFixed(c.getBalance(), 2) + "|" +
                       formatFixed(c.getBatteryPercent(), 2) + "|" +
                       to_string((int)c.getVehicleType());
            }
        );
    });
}

/**
 * @brief Chức năng: Nạp danh sách Trạm sạc, Cổng sạc và Tủ đổi pin từ tệp CSV.
 *        Nhiệm vụ: Đọc stations.csv, lập chỉ mục bảng băm để gắn ports.csv vào đúng trạm trong O(1),
 *        đồng thời đọc swap_stations.csv (hỗ trợ cả tệp cũ chưa có cột latitude/longitude).
 */
bool CsvStorage::loadStations(MyVector<ChargingStation>& stations, MyVector<SwapStation>& swapStations) {
    return runCsvAction([&]() {
        MyHashMap<size_t> stIndex;

        readCsvRows(FILE_STATIONS, [&](const MyVector<string>& c) {
            if (c.size() < 4) return;
            string id = trimStr(c[0]);
            string name = c[1];
            string addr = c[2];
            if (id.empty() || name.empty()) return;
            float totalKWh = safeToFloat(c[3], 0.0f);
            if (totalKWh < 0.0f) totalKWh = 0.0f;
            double lat = (c.size() >= 6) ? safeToDouble(c[4], 0.0) : 0.0;
            double lon = (c.size() >= 6) ? safeToDouble(c[5], 0.0) : 0.0;
            stations.push_back(ChargingStation(id, name, addr, totalKWh, lat, lon));
            stIndex.put(id, stations.size() - 1);
        });

        readCsvRows(FILE_PORTS, [&](const MyVector<string>& c) {
            if (c.size() < 6) return;
            string stId = trimStr(c[0]);
            string pId = trimStr(c[1]);
            if (stId.empty() || pId.empty()) return;
            int rawType = safeToInt(c[2], 0);
            if (rawType < 0 || rawType > 2) rawType = 0;
            float pwr = safeToFloat(c[3], 22.0f);
            if (pwr <= 0.0f) pwr = 22.0f;
            int rawStatus = safeToInt(c[4], 0);
            if (rawStatus < 0 || rawStatus > 2) rawStatus = 0;
            float price = safeToFloat(c[5], 3500.0f);
            if (price < 0.0f) price = 3500.0f;
            string sessId = (c.size() >= 7) ? trimStr(c[6]) : "";

            size_t idx = 0;
            if (stIndex.get(stId, idx) && idx < stations.size()) {
                stations[idx].addPort(ChargingPort(pId, (PortType)rawType, pwr, price, (PortStatus)rawStatus, sessId));
            }
        });

        readCsvRows(FILE_SWAP_STATIONS, [&](const MyVector<string>& c) {
            if (c.size() < 7) return;
            string id = trimStr(c[0]);
            string name = c[1];
            string addr = c[2];
            if (id.empty() || name.empty()) return;
            int slots = safeToInt(c[3], 10);
            int avail = safeToInt(c[4], slots);
            float fee = safeToFloat(c[5], 25000.0f);
            float totalKWh = safeToFloat(c[6], 0.0f);
            if (totalKWh < 0.0f) totalKWh = 0.0f;
            double lat = (c.size() >= 9) ? safeToDouble(c[7], 0.0) : 0.0;
            double lon = (c.size() >= 9) ? safeToDouble(c[8], 0.0) : 0.0;
            swapStations.push_back(SwapStation(id, name, addr, slots, avail, fee, totalKWh, lat, lon));
        });
    });
}

/**
 * @brief Chức năng: Lưu toàn bộ Trạm sạc, Cổng sạc và Tủ đổi pin xuống 3 tệp CSV.
 *        Nhiệm vụ: Ghi stations.csv, ports.csv và swap_stations.csv kèm đầy đủ tọa độ GPS 6 chữ số thập phân.
 */
bool CsvStorage::saveStations(const MyVector<ChargingStation>& stations, const MyVector<SwapStation>& swapStations) {
    return runCsvAction([&]() {
        writeCsvFile(
            FILE_STATIONS,
            "stationId|name|address|totalKWh|latitude|longitude",
            stations,
            [](const ChargingStation& st) {
                return sanitizeField(st.getStationId()) + "|" +
                       sanitizeField(st.getName()) + "|" +
                       sanitizeField(st.getAddress()) + "|" +
                       formatFixed(st.getTotalKWh(), 2) + "|" +
                       formatFixed(st.getLatitude(), 6) + "|" +
                       formatFixed(st.getLongitude(), 6);
            }
        );

        writePortsFile(stations);

        writeCsvFile(
            FILE_SWAP_STATIONS,
            "stationId|name|address|totalSlots|availableBatteries|swapFee|totalKWh|latitude|longitude",
            swapStations,
            [](const SwapStation& sw) {
                return sanitizeField(sw.getStationId()) + "|" +
                       sanitizeField(sw.getName()) + "|" +
                       sanitizeField(sw.getAddress()) + "|" +
                       to_string(sw.getTotalSlots()) + "|" +
                       to_string(sw.getAvailableBatteries()) + "|" +
                       formatFixed(sw.getSwapFee(), 2) + "|" +
                       formatFixed(sw.getTotalKWh(), 2) + "|" +
                       formatFixed(sw.getLatitude(), 6) + "|" +
                       formatFixed(sw.getLongitude(), 6);
            }
        );
    });
}

/**
 * @brief Chức năng: Nạp lịch sử Phiên sạc và Hóa đơn từ tệp CSV vào đối tượng OOP.
 *        Nhiệm vụ: Đọc Data/sessions.csv và Data/invoices.csv rồi điền đầy đủ thuộc tính vào ChargingSession và Invoice.
 */
bool CsvStorage::loadSessionsAndInvoices(MyVector<ChargingSession>& sessions, MyVector<Invoice>& invoices) {
    return runCsvAction([&]() {
        readCsvRows(FILE_SESSIONS, [&](const MyVector<string>& c) {
            if (c.size() < 9) return;
            string sesId = trimStr(c[0]);
            string custId = trimStr(c[1]);
            string stId = trimStr(c[2]);
            string portId = trimStr(c[3]);
            if (sesId.empty() || custId.empty()) return;
            long long startT = safeToLongLong(c[4], 0);
            long long endT = safeToLongLong(c[5], 0);
            float energy = safeToFloat(c[6], 0.0f);
            if (energy < 0.0f) energy = 0.0f;
            float cost = safeToFloat(c[7], 0.0f);
            if (cost < 0.0f) cost = 0.0f;
            bool active = (safeToInt(c[8], 0) != 0);

            ChargingSession ses(sesId, custId, stId, portId, startT);
            ses.setEndTime(endT);
            ses.setEnergyKWh(energy);
            ses.setCost(cost);
            ses.setIsActive(active);
            sessions.push_back(ses);
        });

        readCsvRows(FILE_INVOICES, [&](const MyVector<string>& c) {
            if (c.size() < 5) return;
            string invId = trimStr(c[0]);
            string sesId = trimStr(c[1]);
            string custId = trimStr(c[2]);
            if (invId.empty() || sesId.empty() || custId.empty()) return;
            float amount = safeToFloat(c[3], 0.0f);
            if (amount < 0.0f) amount = 0.0f;
            long long date = safeToLongLong(c[4], 0);
            invoices.push_back(Invoice(invId, sesId, custId, amount, date));
        });
    });
}

/**
 * @brief Chức năng: Lưu toàn bộ Phiên sạc và Hóa đơn xuống tệp CSV.
 *        Nhiệm vụ: Ghi Data/sessions.csv và Data/invoices.csv.
 */
bool CsvStorage::saveSessionsAndInvoices(const MyVector<ChargingSession>& sessions, const MyVector<Invoice>& invoices) {
    return runCsvAction([&]() {
        writeCsvFile(
            FILE_SESSIONS,
            "sessionId|customerId|stationId|portId|startTime|endTime|energyKWh|cost|isActive",
            sessions,
            [](const ChargingSession& s) {
                return sanitizeField(s.getSessionId()) + "|" +
                       sanitizeField(s.getCustomerId()) + "|" +
                       sanitizeField(s.getStationId()) + "|" +
                       sanitizeField(s.getPortId()) + "|" +
                       to_string(s.getStartTime()) + "|" +
                       to_string(s.getEndTime()) + "|" +
                       formatFixed(s.getEnergyKWh(), 2) + "|" +
                       formatFixed(s.getCost(), 2) + "|" +
                       string(s.getIsActive() ? "1" : "0");
            }
        );

        writeCsvFile(
            FILE_INVOICES,
            "invoiceId|sessionId|customerId|totalAmount|date",
            invoices,
            [](const Invoice& inv) {
                return sanitizeField(inv.getInvoiceId()) + "|" +
                       sanitizeField(inv.getSessionId()) + "|" +
                       sanitizeField(inv.getCustomerId()) + "|" +
                       formatFixed(inv.getTotalAmount(), 2) + "|" +
                       to_string(inv.getDate());
            }
        );
    });
}

/**
 * @brief Chức năng: Lưu đồng bộ toàn bộ 7 tệp CSV của hệ thống.
 *        Nhiệm vụ: Lần lượt lưu nhóm người dùng, nhóm trạm/cổng/tủ và nhóm phiên/hóa đơn.
 */
bool CsvStorage::saveAll(const MyVector<Admin>& admins,
                         const MyVector<Customer>& customers,
                         const MyVector<ChargingStation>& stations,
                         const MyVector<SwapStation>& swapStations,
                         const MyVector<ChargingSession>& sessions,
                         const MyVector<Invoice>& invoices) {
    bool ok1 = saveUsers(admins, customers);
    bool ok2 = saveStations(stations, swapStations);
    bool ok3 = saveSessionsAndInvoices(sessions, invoices);
    return ok1 && ok2 && ok3;
}
