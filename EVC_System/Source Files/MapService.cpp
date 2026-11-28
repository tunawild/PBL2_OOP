#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winhttp.h>
#include <shellapi.h>

#include "MapService.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <algorithm>

using namespace std;

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace {

    // =====================================================================
    // TIEN ICH TAO THU MUC CACHE & CHUOI
    // =====================================================================

    void ensureCacheDir() {
        CreateDirectoryA("cache", nullptr);
        CreateDirectoryA("cache\\tiles", nullptr);
    }

    string urlEncode(const string& value) {
        ostringstream escaped;
        escaped.fill('0');
        escaped << hex;
        for (unsigned char c : value) {
            if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') {
                escaped << (char)c;
            } else if (c == ' ') {
                escaped << '+';
            } else {
                escaped << uppercase << '%' << setw(2) << (int)c << nouppercase;
            }
        }
        return escaped.str();
    }

    string formatCoordStr(double v) {
        ostringstream oss;
        oss << fixed << setprecision(6) << v;
        return oss.str();
    }

    // =====================================================================
    // HTTP / HTTPS CLIENT SU DUNG WINDOWS NATIVE WINHTTP
    // =====================================================================

    bool httpGetBytes(const wstring& host, const wstring& path, bool useHttps,
                      vector<unsigned char>& outData, int timeoutMs = 8000) {
        outData.clear();

        HINTERNET hSession = WinHttpOpen(
            L"EVC-BachKhoa-PBL2/1.0 (https://dut.udn.vn)",
            WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
            WINHTTP_NO_PROXY_NAME,
            WINHTTP_NO_PROXY_BYPASS,
            0
        );
        if (!hSession) return false;

        WinHttpSetTimeouts(hSession, timeoutMs, timeoutMs, timeoutMs, timeoutMs);

        INTERNET_PORT port = useHttps ? INTERNET_DEFAULT_HTTPS_PORT : INTERNET_DEFAULT_HTTP_PORT;
        HINTERNET hConnect = WinHttpConnect(hSession, host.c_str(), port, 0);
        if (!hConnect) {
            WinHttpCloseHandle(hSession);
            return false;
        }

        DWORD flags = useHttps ? WINHTTP_FLAG_SECURE : 0;
        HINTERNET hRequest = WinHttpOpenRequest(
            hConnect, L"GET", path.c_str(),
            nullptr, WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES, flags
        );
        if (!hRequest) {
            WinHttpCloseHandle(hConnect);
            WinHttpCloseHandle(hSession);
            return false;
        }

        WinHttpAddRequestHeaders(
            hRequest,
            L"Accept: */*\r\nAccept-Language: vi,en;q=0.9\r\n",
            (DWORD)-1,
            WINHTTP_ADDREQ_FLAG_ADD
        );

        bool ok = false;
        if (WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                               WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
            WinHttpReceiveResponse(hRequest, nullptr)) {
            DWORD statusCode = 0;
            DWORD statusSize = sizeof(statusCode);
            WinHttpQueryHeaders(
                hRequest,
                WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                WINHTTP_HEADER_NAME_BY_INDEX,
                &statusCode, &statusSize, WINHTTP_NO_HEADER_INDEX
            );

            if (statusCode == 200) {
                DWORD avail = 0;
                while (WinHttpQueryDataAvailable(hRequest, &avail) && avail > 0) {
                    size_t oldSz = outData.size();
                    outData.resize(oldSz + avail);
                    DWORD readBytes = 0;
                    if (!WinHttpReadData(hRequest, outData.data() + oldSz, avail, &readBytes)) {
                        outData.resize(oldSz);
                        break;
                    }
                    outData.resize(oldSz + readBytes);
                    if (outData.size() > 8 * 1024 * 1024) break; // Gioi han an toan 8MB
                }
                ok = !outData.empty();
            }
        }

        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return ok;
    }

    bool httpGetString(const wstring& host, const wstring& path, bool useHttps,
                       string& outText, int timeoutMs = 8000) {
        vector<unsigned char> raw;
        if (!httpGetBytes(host, path, useHttps, raw, timeoutMs)) return false;
        outText.assign((const char*)raw.data(), raw.size());
        return true;
    }

    wstring asciiToWide(const string& s) {
        wstring w;
        w.reserve(s.size());
        for (unsigned char c : s) w.push_back((wchar_t)c);
        return w;
    }

    // =====================================================================
    // PARSER JSON NHE (KHONG PHU THUOC THU VIEN NGOAI, HO TRO UNICODE \uXXXX)
    // =====================================================================

    void appendUtf8Codepoint(string& out, unsigned int cp) {
        if (cp <= 0x7F) {
            out.push_back((char)cp);
        } else if (cp <= 0x7FF) {
            out.push_back((char)(0xC0 | ((cp >> 6) & 0x1F)));
            out.push_back((char)(0x80 | (cp & 0x3F)));
        } else if (cp <= 0xFFFF) {
            out.push_back((char)(0xE0 | ((cp >> 12) & 0x0F)));
            out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back((char)(0x80 | (cp & 0x3F)));
        } else {
            out.push_back((char)(0xF0 | ((cp >> 18) & 0x07)));
            out.push_back((char)(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back((char)(0x80 | (cp & 0x3F)));
        }
    }

    bool parseJsonStringAt(const string& src, size_t& pos, string& out) {
        out.clear();
        if (pos >= src.size() || src[pos] != '"') return false;
        ++pos;
        while (pos < src.size()) {
            char c = src[pos++];
            if (c == '"') return true;
            if (c == '\\' && pos < src.size()) {
                char e = src[pos++];
                if (e == '"' || e == '\\' || e == '/') out.push_back(e);
                else if (e == 'n') out.push_back(' ');
                else if (e == 'r') {}
                else if (e == 't') out.push_back(' ');
                else if (e == 'u' && pos + 4 <= src.size()) {
                    unsigned int cp = 0;
                    for (int k = 0; k < 4; ++k) {
                        char h = src[pos++];
                        cp <<= 4;
                        if (h >= '0' && h <= '9') cp |= (unsigned int)(h - '0');
                        else if (h >= 'a' && h <= 'f') cp |= (unsigned int)(10 + h - 'a');
                        else if (h >= 'A' && h <= 'F') cp |= (unsigned int)(10 + h - 'A');
                    }
                    appendUtf8Codepoint(out, cp);
                }
            } else {
                out.push_back(c);
            }
        }
        return false;
    }

    bool extractJsonString(const string& obj, const string& key, string& outVal) {
        string needle = "\"" + key + "\"";
        size_t pos = obj.find(needle);
        if (pos == string::npos) return false;
        pos = obj.find(':', pos + needle.size());
        if (pos == string::npos) return false;
        ++pos;
        while (pos < obj.size() && (obj[pos] == ' ' || obj[pos] == '\t' || obj[pos] == '\r' || obj[pos] == '\n')) ++pos;
        return parseJsonStringAt(obj, pos, outVal);
    }

    bool extractJsonDouble(const string& obj, const string& key, double& outVal) {
        string needle = "\"" + key + "\"";
        size_t pos = obj.find(needle);
        if (pos == string::npos) return false;
        pos = obj.find(':', pos + needle.size());
        if (pos == string::npos) return false;
        ++pos;
        while (pos < obj.size() && (obj[pos] == ' ' || obj[pos] == '\t' || obj[pos] == '\r' || obj[pos] == '\n')) ++pos;
        if (pos >= obj.size()) return false;
        if (obj[pos] == '"') {
            string s;
            if (!parseJsonStringAt(obj, pos, s)) return false;
            outVal = atof(s.c_str());
            return true;
        }
        char* endPtr = nullptr;
        outVal = strtod(obj.c_str() + pos, &endPtr);
        return (endPtr != obj.c_str() + pos);
    }

    // Tach tung object top-level {...} trong mang JSON [...]
    void splitTopLevelJsonObjects(const string& arr, vector<string>& outObjs) {
        outObjs.clear();
        int depth = 0;
        bool inStr = false;
        bool esc = false;
        size_t objStart = string::npos;
        for (size_t i = 0; i < arr.size(); ++i) {
            char c = arr[i];
            if (inStr) {
                if (esc) { esc = false; }
                else if (c == '\\') { esc = true; }
                else if (c == '"') { inStr = false; }
                continue;
            }
            if (c == '"') { inStr = true; continue; }
            if (c == '{') {
                if (depth == 0) objStart = i;
                depth++;
            } else if (c == '}') {
                depth--;
                if (depth == 0 && objStart != string::npos) {
                    outObjs.push_back(arr.substr(objStart, i - objStart + 1));
                    objStart = string::npos;
                }
            }
        }
    }

    // Rut gon dia chi Nominatim cho gon dep (bo ma buu chinh/Viet Nam du thua)
    string cleanAddress(const string& displayName, const string& name) {
        string s = displayName;
        if (!name.empty() && s.size() > name.size() + 2 && s.substr(0, name.size()) == name) {
            size_t comma = s.find(',');
            if (comma != string::npos) s = s.substr(comma + 1);
        }
        while (!s.empty() && s[0] == ' ') s.erase(s.begin());
        // Bo ", Việt Nam" o cuoi neu qua dai
        size_t vnPos = s.rfind(", Việt Nam");
        if (vnPos != string::npos && vnPos > 10) s = s.substr(0, vnPos);
        if (s.size() > 140) s = s.substr(0, 140);
        return s.empty() ? "Việt Nam" : s;
    }

    // =====================================================================
    // BO DU LIEU TRAM SAC VINFAST / V-GREEN THUC TE (CHUAN TOA DO GPS)
    // Dung bo sung va du phong khi OpenStreetMap thieu du lieu hoac mat mang
    // =====================================================================

    void appendVerifiedVinFastStations(SyncRegion region, MyVector<ApiStationInfo>& list) {
        auto addIfNotDup = [&](const string& name, const string& addr, double lat, double lon,
                               int ports, float maxKW, const string& tag) {
            for (size_t i = 0; i < list.size(); ++i) {
                if (MapService::haversineKm(list[i].lat, list[i].lon, lat, lon) < 0.15) {
                    return; // Da co tram trong ban kinh 150m
                }
            }
            ApiStationInfo info = { name, addr, lat, lon, ports, maxKW, tag };
            list.push_back(info);
        };

        if (region == REGION_DANANG || region == REGION_NEARBY) {
            addIfNotDup("Trạm sạc VinFast ĐH Bách Khoa", "54 Nguyễn Lương Bằng, Liên Chiểu, Đà Nẵng",
                        16.0738, 108.1499, 3, 150.0f, "VinFast / V-Green");
            addIfNotDup("Trạm sạc VinFast Cầu Rồng", "Đường 2 Tháng 9, Hải Châu, Đà Nẵng",
                        16.0610, 108.2270, 3, 150.0f, "VinFast / V-Green");
            addIfNotDup("Trạm sạc VinFast Vincom Plaza", "910A Ngô Quyền, Sơn Trà, Đà Nẵng",
                        16.0721, 108.2305, 4, 250.0f, "VinFast / V-Green");
            addIfNotDup("Trạm sạc VinFast Lotte Mart", "6 Nại Nam, Hòa Cường Bắc, Hải Châu, Đà Nẵng",
                        16.0342, 108.2292, 4, 150.0f, "VinFast / V-Green");
            addIfNotDup("Trạm sạc VinFast Nguyễn Văn Linh", "115 Nguyễn Văn Linh, Hải Châu, Đà Nẵng",
                        16.0605, 108.2164, 3, 60.0f, "VinFast / V-Green");
            addIfNotDup("Trạm sạc VinFast Sân bay Đà Nẵng", "Đường Duy Tân, Hòa Thuận Tây, Hải Châu, Đà Nẵng",
                        16.0544, 108.2022, 4, 250.0f, "VinFast / V-Green");
            addIfNotDup("Trạm sạc VinFast Bãi biển Mỹ Khê", "Võ Nguyên Giáp, Phước Mỹ, Sơn Trà, Đà Nẵng",
                        16.0598, 108.2465, 3, 60.0f, "VinFast / V-Green");
            addIfNotDup("Trạm sạc VinFast Helio Center", "1 Đường 2 Tháng 9, Hòa Cường Bắc, Đà Nẵng",
                        16.0368, 108.2255, 3, 150.0f, "VinFast / V-Green");
            addIfNotDup("Trạm sạc VinFast KCN Hòa Khánh", "Đường số 2, Hòa Khánh Bắc, Liên Chiểu, Đà Nẵng",
                        16.0792, 108.1318, 3, 60.0f, "VinFast / V-Green");
            addIfNotDup("Trạm sạc VinFast FPT Complex", "Nam Kỳ Khởi Nghĩa, Hòa Hải, Ngũ Hành Sơn, Đà Nẵng",
                        15.9788, 108.2618, 4, 150.0f, "VinFast / V-Green");
            addIfNotDup("Trạm sạc VinFast Bệnh viện Vinmec", "30 Tháng 4, Hòa Cường Bắc, Hải Châu, Đà Nẵng",
                        16.0332, 108.2188, 3, 60.0f, "VinFast / V-Green");
            addIfNotDup("Trạm sạc VinFast Ga Đà Nẵng", "791 Hải Phòng, Tam Thuận, Thanh Khê, Đà Nẵng",
                        16.0725, 108.2098, 2, 60.0f, "VinFast / V-Green");
        } else if (region == REGION_HANOI) {
            addIfNotDup("Trạm sạc VinFast Vinhomes Smart City", "Tây Mỗ, Nam Từ Liêm, Hà Nội",
                        21.0086, 105.7412, 4, 250.0f, "VinFast / V-Green");
            addIfNotDup("Trạm sạc VinFast Royal City", "72A Nguyễn Trãi, Thanh Xuân, Hà Nội",
                        21.0028, 105.8152, 4, 150.0f, "VinFast / V-Green");
            addIfNotDup("Trạm sạc VinFast Times City", "458 Minh Khai, Hai Bà Trưng, Hà Nội",
                        20.9952, 105.8685, 4, 150.0f, "VinFast / V-Green");
            addIfNotDup("Trạm sạc VinFast Ocean Park", "Đa Tốn, Gia Lâm, Hà Nội",
                        20.9945, 105.9465, 4, 250.0f, "VinFast / V-Green");
            addIfNotDup("Trạm sạc VinFast Vincom Nguyễn Chí Thanh", "54A Nguyễn Chí Thanh, Đống Đa, Hà Nội",
                        21.0235, 105.8091, 3, 60.0f, "VinFast / V-Green");
            addIfNotDup("Trạm sạc VinFast Sân bay Nội Bài", "Phú Minh, Sóc Sơn, Hà Nội",
                        21.2187, 105.8042, 4, 250.0f, "VinFast / V-Green");
        } else if (region == REGION_HCM) {
            addIfNotDup("Trạm sạc VinFast Landmark 81", "720A Điện Biên Phủ, Bình Thạnh, TP. Hồ Chí Minh",
                        10.7949, 106.7219, 4, 250.0f, "VinFast / V-Green");
            addIfNotDup("Trạm sạc VinFast Vincom Đồng Khởi", "72 Lê Thánh Tôn, Quận 1, TP. Hồ Chí Minh",
                        10.7782, 106.7019, 3, 60.0f, "VinFast / V-Green");
            addIfNotDup("Trạm sạc VinFast Vinhomes Grand Park", "Nguyễn Xiển, TP. Thủ Đức, TP. Hồ Chí Minh",
                        10.8408, 106.8352, 4, 250.0f, "VinFast / V-Green");
            addIfNotDup("Trạm sạc VinFast Sân bay Tân Sơn Nhất", "Trường Sơn, Tân Bình, TP. Hồ Chí Minh",
                        10.8138, 106.6635, 4, 150.0f, "VinFast / V-Green");
            addIfNotDup("Trạm sạc VinFast Thảo Điền", "161 Võ Nguyên Giáp, TP. Thủ Đức, TP. Hồ Chí Minh",
                        10.8021, 106.7405, 3, 150.0f, "VinFast / V-Green");
        }
    }

    // =====================================================================
    // TRANG THAI BAT DONG BO (ASYNC WORKERS & THREAD-SAFE QUEUES)
    // =====================================================================

    struct TileCoord {
        int z, x, y;
        string key;
    };

    mutex g_tileMutex;
    condition_variable g_tileCv;
    MyQueue<TileCoord> g_tileReqQueue;
    MyQueue<TilePayload> g_tileDoneQueue;
    MyHashMap<int> g_tileRequested;
    atomic<bool> g_running(false);
    vector<thread> g_tileWorkers;

    // Location async state
    mutex g_locMutex;
    atomic<bool> g_locating(false);
    bool g_locReady = false;
    UserLocation g_locResult;

    // Sync VinFast API async state
    mutex g_syncMutex;
    atomic<bool> g_syncing(false);
    bool g_syncReady = false;
    MyVector<ApiStationInfo> g_syncResult;
    string g_syncMsg;

    // Route OSRM async state
    mutex g_routeMutex;
    atomic<bool> g_routing(false);
    atomic<int> g_routeGen(0);
    bool g_routeReady = false;
    RouteResult g_routeResult;
    string g_routeTargetId;

    bool loadTileFromDiskOrNet(int z, int x, int y, vector<unsigned char>& outPng) {
        outPng.clear();
        char fname[128];
        snprintf(fname, sizeof(fname), "cache\\tiles\\%d_%d_%d.png", z, x, y);

        // 1. Kiem tra cache tren o cung truoc (toc do tuc thi + ho tro offline)
        {
            ifstream in(fname, ios::binary | ios::ate);
            if (in.is_open()) {
                streamsize sz = in.tellg();
                if (sz > 64) {
                    in.seekg(0, ios::beg);
                    outPng.resize((size_t)sz);
                    if (in.read((char*)outPng.data(), sz)) {
                        return true;
                    }
                    outPng.clear();
                }
            }
        }

        // 2. Tai tu CartoDB Voyager (giao dien sang, ro dep, phan hoi nhanh ~0.2s)
        const wchar_t* hosts[3] = {
            L"a.basemaps.cartocdn.com",
            L"b.basemaps.cartocdn.com",
            L"c.basemaps.cartocdn.com"
        };
        int hostIdx = abs(x + y) % 3;
        char pathBuf[128];
        snprintf(pathBuf, sizeof(pathBuf), "/rastertiles/voyager/%d/%d/%d.png", z, x, y);
        bool ok = httpGetBytes(hosts[hostIdx], asciiToWide(pathBuf), true, outPng, 6000);

        // 3. Du phong sang OpenStreetMap Tile Server neu CartoDB khong phan hoi
        if (!ok) {
            snprintf(pathBuf, sizeof(pathBuf), "/%d/%d/%d.png", z, x, y);
            ok = httpGetBytes(L"tile.openstreetmap.org", asciiToWide(pathBuf), true, outPng, 6000);
        }

        // 4. Luu cache xuong o cung neu tai thanh cong
        if (ok && outPng.size() > 64) {
            ofstream out(fname, ios::binary);
            if (out.is_open()) {
                out.write((const char*)outPng.data(), (streamsize)outPng.size());
            }
            return true;
        }
        return false;
    }

    void tileWorkerLoop() {
        while (g_running.load()) {
            TileCoord req;
            {
                unique_lock<mutex> lk(g_tileMutex);
                g_tileCv.wait(lk, []() {
                    return !g_running.load() || !g_tileReqQueue.empty();
                });
                if (!g_running.load()) break;
                if (!g_tileReqQueue.dequeue(req)) continue;
            }

            TilePayload payload;
            payload.z = req.z;
            payload.x = req.x;
            payload.y = req.y;
            payload.key = req.key;
            payload.success = loadTileFromDiskOrNet(req.z, req.x, req.y, payload.pngBytes);

            {
                lock_guard<mutex> lk(g_tileMutex);
                g_tileDoneQueue.enqueue(payload);
            }
        }
    }

} // anonymous namespace

// =====================================================================
// CAI DAT CAC PHUONG THUC PUBLIC CUA MAP SERVICE
// =====================================================================

void MapService::init() {
    if (g_running.load()) return;
    ensureCacheDir();
    g_running.store(true);
    // Khoi dong 3 luong tai o ban do song song (khong chan 60 FPS)
    for (int i = 0; i < 3; ++i) {
        g_tileWorkers.emplace_back(tileWorkerLoop);
    }
}

void MapService::shutdown() {
    if (!g_running.load()) return;
    g_running.store(false);
    g_tileCv.notify_all();
    for (auto& th : g_tileWorkers) {
        if (th.joinable()) th.join();
    }
    g_tileWorkers.clear();
}

double MapService::haversineKm(double lat1, double lon1, double lat2, double lon2) {
    const double R = 6371.0;
    double dLat = (lat2 - lat1) * M_PI / 180.0;
    double dLon = (lon2 - lon1) * M_PI / 180.0;
    double rLat1 = lat1 * M_PI / 180.0;
    double rLat2 = lat2 * M_PI / 180.0;
    double a = sin(dLat / 2.0) * sin(dLat / 2.0) +
               cos(rLat1) * cos(rLat2) * sin(dLon / 2.0) * sin(dLon / 2.0);
    double c = 2.0 * atan2(sqrt(a), sqrt(max(0.0, 1.0 - a)));
    return R * c;
}

void MapService::latLonToWorldPixel(double lat, double lon, int zoom, double& outX, double& outY) {
    if (lat > 85.05112878) lat = 85.05112878;
    if (lat < -85.05112878) lat = -85.05112878;
    double n = pow(2.0, (double)zoom) * 256.0;
    double latRad = lat * M_PI / 180.0;
    outX = (lon + 180.0) / 360.0 * n;
    outY = (1.0 - log(tan(latRad) + 1.0 / cos(latRad)) / M_PI) / 2.0 * n;
}

void MapService::worldPixelToLatLon(double px, double py, int zoom, double& outLat, double& outLon) {
    double n = pow(2.0, (double)zoom) * 256.0;
    outLon = (px / n) * 360.0 - 180.0;
    double latRad = atan(sinh(M_PI * (1.0 - 2.0 * py / n)));
    outLat = latRad * 180.0 / M_PI;
}

// =====================================================================
// DINH VI VI TRI HIEN TAI (IP GEOLOCATION API)
// =====================================================================

void MapService::requestCurrentLocationAsync() {
    if (g_locating.exchange(true)) return;
    thread([]() {
        UserLocation loc;
        loc.lat = 16.0738;
        loc.lon = 108.1499;
        loc.label = "ĐH Bách Khoa Đà Nẵng (Mặc định)";
        loc.fromApi = false;

        string json;
        if (httpGetString(L"ip-api.com", L"/json/?fields=status,city,lat,lon", false, json, 5000)) {
            string status, city;
            double lat = 0.0, lon = 0.0;
            if (extractJsonString(json, "status", status) && status == "success" &&
                extractJsonDouble(json, "lat", lat) && extractJsonDouble(json, "lon", lon)) {
                extractJsonString(json, "city", city);
                loc.lat = lat;
                loc.lon = lon;
                loc.label = city.empty() ? "Vị trí hiện tại (IP)" : (city + " (Định vị IP)");
                loc.fromApi = true;
            }
        }

        {
            lock_guard<mutex> lk(g_locMutex);
            g_locResult = loc;
            g_locReady = true;
        }
        g_locating.store(false);
    }).detach();
}

bool MapService::isLocating() {
    return g_locating.load();
}

bool MapService::pollLocationResult(UserLocation& outLoc) {
    lock_guard<mutex> lk(g_locMutex);
    if (!g_locReady) return false;
    outLoc = g_locResult;
    g_locReady = false;
    return true;
}

// =====================================================================
// DONG BO TRAM SAC VINFAST / V-GREEN TU OPENSTREETMAP API
// =====================================================================

void MapService::requestVinFastStationsAsync(SyncRegion region, double refLat, double refLon) {
    if (g_syncing.exchange(true)) return;

    thread([region, refLat, refLon]() {
        MyVector<ApiStationInfo> results;
        int osmCount = 0;

        // Xay dung vung tim kiem Nominatim theo khu vuc da chon
        double minLon = 108.05, maxLon = 108.36, minLat = 15.90, maxLat = 16.20;
        string qText = "VinFast";
        string regionLabel = "Đà Nẵng";

        if (region == REGION_DANANG) {
            minLon = 108.05; maxLon = 108.36; minLat = 15.90; maxLat = 16.20;
            qText = "VinFast";
            regionLabel = "Đà Nẵng";
        } else if (region == REGION_NEARBY) {
            minLon = refLon - 0.25; maxLon = refLon + 0.25;
            minLat = refLat - 0.22; maxLat = refLat + 0.22;
            qText = "VinFast";
            regionLabel = "Quanh vị trí hiện tại";
        } else if (region == REGION_HANOI) {
            minLon = 105.68; maxLon = 106.02; minLat = 20.88; maxLat = 21.25;
            qText = "trạm sạc VinFast";
            regionLabel = "Hà Nội";
        } else if (region == REGION_HCM) {
            minLon = 106.52; maxLon = 106.90; minLat = 10.65; maxLat = 10.95;
            qText = "trạm sạc VinFast";
            regionLabel = "TP. Hồ Chí Minh";
        }

        // Goi OpenStreetMap Nominatim API (khong can API key, phan hoi < 1 giay)
        auto queryNominatim = [&](const string& queryStr) {
            ostringstream path;
            path << "/search?q=" << urlEncode(queryStr)
                 << "&viewbox=" << formatCoordStr(minLon) << "," << formatCoordStr(maxLat)
                 << "," << formatCoordStr(maxLon) << "," << formatCoordStr(minLat)
                 << "&bounded=1&countrycodes=vn&format=json&limit=25";

            string json;
            if (!httpGetString(L"nominatim.openstreetmap.org", asciiToWide(path.str()), true, json, 8000)) {
                return;
            }
            vector<string> objs;
            splitTopLevelJsonObjects(json, objs);
            for (size_t i = 0; i < objs.size(); ++i) {
                string cls, typ, name, disp;
                double lat = 0.0, lon = 0.0;
                extractJsonString(objs[i], "class", cls);
                extractJsonString(objs[i], "type", typ);
                extractJsonString(objs[i], "name", name);
                extractJsonString(objs[i], "display_name", disp);
                if (!extractJsonDouble(objs[i], "lat", lat) || !extractJsonDouble(objs[i], "lon", lon)) {
                    continue;
                }
                // Loc dung tram sac (charging_station) hoac showroom/trung tam VinFast co tru sac
                bool isCharger = (typ == "charging_station");
                bool isVfPoint = (cls == "amenity" || cls == "shop" || cls == "landuse");
                if (!isCharger && !isVfPoint) continue;

                // Kiem tra trung lap trong ban kinh 150m
                bool dup = false;
                for (size_t j = 0; j < results.size(); ++j) {
                    if (MapService::haversineKm(results[j].lat, results[j].lon, lat, lon) < 0.15) {
                        dup = true;
                        break;
                    }
                }
                if (dup) continue;

                string addr = cleanAddress(disp, name);
                string finalName = name.empty() ? "Trạm sạc VinFast" : name;
                if (!Algorithm::containsBMH(finalName, "trạm") && !Algorithm::containsBMH(finalName, "tram")) {
                    // Lay ten duong / quan de phan biet ro (neu doan dau chi la so nha thi ghep them ten duong)
                    size_t comma1 = addr.find(',');
                    string shortLoc = (comma1 != string::npos) ? addr.substr(0, comma1) : addr;
                    if (comma1 != string::npos && shortLoc.size() <= 8) {
                        size_t comma2 = addr.find(',', comma1 + 1);
                        string streetPart = (comma2 != string::npos)
                            ? addr.substr(comma1 + 1, comma2 - comma1 - 1)
                            : addr.substr(comma1 + 1);
                        while (!streetPart.empty() && streetPart[0] == ' ') streetPart.erase(streetPart.begin());
                        if (!streetPart.empty()) shortLoc = shortLoc + " " + streetPart;
                    }
                    if (shortLoc.size() > 38) shortLoc = shortLoc.substr(0, 38);
                    finalName = "Trạm sạc VinFast - " + shortLoc;
                }

                ApiStationInfo info;
                info.name = finalName;
                info.address = addr;
                info.lat = lat;
                info.lon = lon;
                info.suggestedPorts = isCharger ? 3 : 2;
                info.maxPowerKW = isCharger ? 150.0f : 60.0f;
                info.sourceTag = "OpenStreetMap API";
                results.push_back(info);
                osmCount++;
            }
        };

        queryNominatim(qText);
        if (qText != "trạm sạc VinFast") {
            queryNominatim("trạm sạc VinFast");
        }

        // Bo sung du lieu tram VinFast / V-Green chuan cua khu vuc (khong trung toa do)
        SyncRegion verifiedRegion = region;
        if (region == REGION_NEARBY) {
            if (MapService::haversineKm(refLat, refLon, 16.068, 108.221) < 50.0) verifiedRegion = REGION_DANANG;
            else if (MapService::haversineKm(refLat, refLon, 21.028, 105.854) < 50.0) verifiedRegion = REGION_HANOI;
            else if (MapService::haversineKm(refLat, refLon, 10.776, 106.700) < 50.0) verifiedRegion = REGION_HCM;
        }
        appendVerifiedVinFastStations(verifiedRegion, results);

        ostringstream msg;
        msg << "Đã tải " << results.size() << " trạm VinFast tại " << regionLabel;
        if (osmCount > 0) msg << " (" << osmCount << " từ OpenStreetMap API)";

        {
            lock_guard<mutex> lk(g_syncMutex);
            g_syncResult = results;
            g_syncMsg = msg.str();
            g_syncReady = true;
        }
        g_syncing.store(false);
    }).detach();
}

bool MapService::isSyncingStations() {
    return g_syncing.load();
}

bool MapService::pollSyncResult(MyVector<ApiStationInfo>& outStations, string& outStatusMsg) {
    lock_guard<mutex> lk(g_syncMutex);
    if (!g_syncReady) return false;
    outStations = g_syncResult;
    outStatusMsg = g_syncMsg;
    g_syncReady = false;
    return true;
}

// =====================================================================
// TIM DUONG DI THUC TE BANG OSRM ROUTING API (DUONG BO)
// =====================================================================

void MapService::requestRouteAsync(double fromLat, double fromLon,
                                   double toLat, double toLon,
                                   const string& targetStationId) {
    int myGen = ++g_routeGen;
    g_routing.store(true);

    thread([fromLat, fromLon, toLat, toLon, targetStationId, myGen]() {
        RouteResult res;

        ostringstream path;
        path << "/route/v1/driving/"
             << formatCoordStr(fromLon) << "," << formatCoordStr(fromLat) << ";"
             << formatCoordStr(toLon) << "," << formatCoordStr(toLat)
             << "?overview=full&geometries=geojson";

        string json;
        bool ok = httpGetString(L"router.project-osrm.org", asciiToWide(path.str()), true, json, 8000);

        if (ok) {
            double distMeters = 0.0, durSeconds = 0.0;
            size_t coordPos = json.find("\"coordinates\":");
            if (coordPos != string::npos &&
                extractJsonDouble(json, "distance", distMeters) &&
                extractJsonDouble(json, "duration", durSeconds)) {
                size_t arrStart = json.find("[[", coordPos);
                if (arrStart != string::npos) {
                    size_t p = arrStart;
                    int bracketDepth = 0;
                    while (p < json.size()) {
                        char c = json[p];
                        if (c == '[') {
                            bracketDepth++;
                            if (bracketDepth == 2) {
                                ++p;
                                char* end1 = nullptr;
                                double lon = strtod(json.c_str() + p, &end1);
                                if (end1 != json.c_str() + p) {
                                    p = (size_t)(end1 - json.c_str());
                                    while (p < json.size() && (json[p] == ',' || json[p] == ' ')) ++p;
                                    char* end2 = nullptr;
                                    double lat = strtod(json.c_str() + p, &end2);
                                    if (end2 != json.c_str() + p) {
                                        GeoPoint gp = { lat, lon };
                                        res.points.push_back(gp);
                                        p = (size_t)(end2 - json.c_str());
                                        continue;
                                    }
                                }
                            }
                        } else if (c == ']') {
                            bracketDepth--;
                            if (bracketDepth <= 0) break;
                        }
                        ++p;
                    }
                }

                if (res.points.size() >= 2) {
                    res.valid = true;
                    res.isRoadRoute = true;
                    res.distanceKm = distMeters / 1000.0;
                    res.durationMin = max(1.0, durSeconds / 60.0);
                    char buf[128];
                    snprintf(buf, sizeof(buf), "%.2f km • %.0f phút (OSRM)", res.distanceKm, res.durationMin);
                    res.summary = buf;
                }
            }
        }

        // Du phong bang tuyen Haversine neu OSRM mat ket noi
        if (!res.valid) {
            double km = MapService::haversineKm(fromLat, fromLon, toLat, toLon);
            res.valid = true;
            res.isRoadRoute = false;
            res.distanceKm = km * 1.25; // Uoc luong he so duong bo
            res.durationMin = max(1.0, (res.distanceKm / 35.0) * 60.0);
            GeoPoint p1 = { fromLat, fromLon };
            GeoPoint p2 = { toLat, toLon };
            res.points.push_back(p1);
            res.points.push_back(p2);
            char buf[128];
            snprintf(buf, sizeof(buf), "~%.2f km • %.0f phút (Ước lượng)", res.distanceKm, res.durationMin);
            res.summary = buf;
        }

        if (myGen == g_routeGen.load()) {
            lock_guard<mutex> lk(g_routeMutex);
            g_routeResult = res;
            g_routeTargetId = targetStationId;
            g_routeReady = true;
            g_routing.store(false);
        }
    }).detach();
}

bool MapService::isRouting() {
    return g_routing.load();
}

bool MapService::pollRouteResult(RouteResult& outRoute, string& outTargetStationId) {
    lock_guard<mutex> lk(g_routeMutex);
    if (!g_routeReady) return false;
    outRoute = g_routeResult;
    outTargetStationId = g_routeTargetId;
    g_routeReady = false;
    return true;
}

// =====================================================================
// HANG DOI TAI O BAN DO (TILE PIPELINE) SU DUNG MYQUEUE + MYHASHMAP
// =====================================================================

string MapService::makeTileKey(int z, int x, int y) {
    char buf[48];
    snprintf(buf, sizeof(buf), "%d_%d_%d", z, x, y);
    return string(buf);
}

void MapService::requestTile(int z, int x, int y) {
    if (!g_running.load()) init();
    int maxTile = (1 << z);
    if (y < 0 || y >= maxTile) return;
    while (x < 0) x += maxTile;
    x %= maxTile;

    string key = makeTileKey(z, x, y);
    {
        lock_guard<mutex> lk(g_tileMutex);
        int dummy = 0;
        if (g_tileRequested.get(key, dummy)) return;
        g_tileRequested.put(key, 1);
        TileCoord tc = { z, x, y, key };
        g_tileReqQueue.enqueue(tc);
    }
    g_tileCv.notify_one();
}

bool MapService::pollLoadedTile(TilePayload& outTile) {
    lock_guard<mutex> lk(g_tileMutex);
    return g_tileDoneQueue.dequeue(outTile);
}

void MapService::resetTileRequests() {
    lock_guard<mutex> lk(g_tileMutex);
    g_tileReqQueue.clear();
    g_tileRequested.clear();
}

void MapService::openGoogleMapsDirections(double fromLat, double fromLon, double toLat, double toLon) {
    ostringstream url;
    url << "https://www.google.com/maps/dir/?api=1&origin="
        << formatCoordStr(fromLat) << "," << formatCoordStr(fromLon)
        << "&destination=" << formatCoordStr(toLat) << "," << formatCoordStr(toLon)
        << "&travelmode=driving";
    ShellExecuteA(nullptr, "open", url.str().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}
