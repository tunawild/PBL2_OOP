#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winhttp.h>

#include "MapService.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <algorithm>
#include <chrono>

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
        CreateDirectoryA("cache\\tiles_v3", nullptr);
        CreateDirectoryA("cache\\tiles_png", nullptr);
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
    // HTTP / HTTPS CLIENT SU DUNG WINHTTP VOI KEEP-ALIVE CONNECTION POOLING
    // =====================================================================

    mutex g_sessionMutex;
    HINTERNET g_sharedSession = nullptr;
    HINTERNET g_directSession = nullptr;
    atomic<bool> g_preferDirectSession(false);

    mutex g_errMutex;
    string g_lastTileError = "";

    void setLastTileErr(const string& err) {
        lock_guard<mutex> lk(g_errMutex);
        g_lastTileError = err;
    }

    void configureSessionOptions(HINTERNET hSess) {
        if (!hSess) return;
        DWORD maxConns = 12;
        WinHttpSetOption(hSess, WINHTTP_OPTION_MAX_CONNS_PER_SERVER, &maxConns, sizeof(maxConns));
        // Bat TLS 1.2 (va TLS 1.3 neu Windows ho tro) de tranh loi bat tay HTTPS tren Windows 10 cu
        DWORD tls12And13 = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 | 0x00002000;
        if (!WinHttpSetOption(hSess, WINHTTP_OPTION_SECURE_PROTOCOLS, &tls12And13, sizeof(tls12And13))) {
            DWORD tls12Only = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2;
            WinHttpSetOption(hSess, WINHTTP_OPTION_SECURE_PROTOCOLS, &tls12Only, sizeof(tls12Only));
        }
    }

    HINTERNET getOrCreateSession(bool forceDirect = false) {
        lock_guard<mutex> lk(g_sessionMutex);
        if (forceDirect || g_preferDirectSession.load()) {
            if (!g_directSession) {
                g_directSession = WinHttpOpen(
                    L"Mozilla/5.0 (Windows NT 10.0; Win64; x64) EVC-BachKhoa-PBL2/1.0",
                    WINHTTP_ACCESS_TYPE_NO_PROXY,
                    WINHTTP_NO_PROXY_NAME,
                    WINHTTP_NO_PROXY_BYPASS,
                    0
                );
                configureSessionOptions(g_directSession);
            }
            return g_directSession;
        }
        if (!g_sharedSession) {
            g_sharedSession = WinHttpOpen(
                L"Mozilla/5.0 (Windows NT 10.0; Win64; x64) EVC-BachKhoa-PBL2/1.0",
                WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                WINHTTP_NO_PROXY_NAME,
                WINHTTP_NO_PROXY_BYPASS,
                0
            );
            if (!g_sharedSession) {
                g_sharedSession = WinHttpOpen(
                    L"Mozilla/5.0 (Windows NT 10.0; Win64; x64) EVC-BachKhoa-PBL2/1.0",
                    WINHTTP_ACCESS_TYPE_NO_PROXY,
                    WINHTTP_NO_PROXY_NAME,
                    WINHTTP_NO_PROXY_BYPASS,
                    0
                );
            }
            configureSessionOptions(g_sharedSession);
        }
        return g_sharedSession;
    }

    void closeSharedSession() {
        lock_guard<mutex> lk(g_sessionMutex);
        if (g_sharedSession) {
            WinHttpCloseHandle(g_sharedSession);
            g_sharedSession = nullptr;
        }
        if (g_directSession) {
            WinHttpCloseHandle(g_directSession);
            g_directSession = nullptr;
        }
    }

    bool httpGetBytesWithSession(HINTERNET hSession, const wstring& host, const wstring& path, bool useHttps,
                                 vector<unsigned char>& outData, int timeoutMs,
                                 DWORD& outWinErr, DWORD& outHttpStatus) {
        outData.clear();
        outWinErr = 0;
        outHttpStatus = 0;
        if (!hSession) return false;

        INTERNET_PORT port = useHttps ? INTERNET_DEFAULT_HTTPS_PORT : INTERNET_DEFAULT_HTTP_PORT;
        HINTERNET hConnect = WinHttpConnect(hSession, host.c_str(), port, 0);
        if (!hConnect) { outWinErr = GetLastError(); return false; }

        DWORD flags = useHttps ? WINHTTP_FLAG_SECURE : 0;
        HINTERNET hRequest = WinHttpOpenRequest(
            hConnect, L"GET", path.c_str(),
            nullptr, WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES, flags
        );
        if (!hRequest) {
            outWinErr = GetLastError();
            WinHttpCloseHandle(hConnect);
            return false;
        }

        WinHttpSetTimeouts(hRequest, timeoutMs, timeoutMs, timeoutMs, timeoutMs);

        WinHttpAddRequestHeaders(
            hRequest,
            L"Accept: image/png,image/jpeg,*/*\r\nAccept-Language: vi,en;q=0.9\r\n",
            (DWORD)-1,
            WINHTTP_ADDREQ_FLAG_ADD
        );

        bool ok = false;
        if (!WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                                WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) {
            outWinErr = GetLastError();
        } else if (!WinHttpReceiveResponse(hRequest, nullptr)) {
            outWinErr = GetLastError();
        } else {
            DWORD statusSize = sizeof(outHttpStatus);
            WinHttpQueryHeaders(
                hRequest,
                WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                WINHTTP_HEADER_NAME_BY_INDEX,
                &outHttpStatus, &statusSize, WINHTTP_NO_HEADER_INDEX
            );

            if (outHttpStatus == 200) {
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
                    if (outData.size() > 8 * 1024 * 1024) break;
                }
                ok = !outData.empty();
            }
        }

        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        return ok;
    }

    bool httpGetBytes(const wstring& host, const wstring& path, bool useHttps,
                      vector<unsigned char>& outData, int timeoutMs = 8000,
                      string* outErrDesc = nullptr) {
        DWORD winErr = 0, httpSt = 0;
        HINTERNET hSess = getOrCreateSession(false);
        if (httpGetBytesWithSession(hSess, host, path, useHttps, outData, timeoutMs, winErr, httpSt)) {
            return true;
        }
        // Neu phien AUTOMATIC_PROXY bi loi WPAD/Proxy tren Windows (12180/12178/12002/12029), thu ket noi truc tiep NO_PROXY
        if (!g_preferDirectSession.load() && winErr != 0) {
            DWORD dErr = 0, dSt = 0;
            HINTERNET hDirect = getOrCreateSession(true);
            if (httpGetBytesWithSession(hDirect, host, path, useHttps, outData, timeoutMs, dErr, dSt)) {
                g_preferDirectSession.store(true);
                return true;
            }
            if (dErr != 0) winErr = dErr;
            if (dSt != 0) httpSt = dSt;
        }
        if (outErrDesc) {
            char buf[96];
            if (httpSt != 0) snprintf(buf, sizeof(buf), "HTTP %lu", (unsigned long)httpSt);
            else snprintf(buf, sizeof(buf), "WinHTTP err=%lu", (unsigned long)winErr);
            *outErrDesc = buf;
        }
        return false;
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
    // BO DU LIEU TRAM SAC VINFAST / V-GREEN CHINH XAC TAI DA NANG
    // Toan bo toa do da xac thuc tren dat lien bang OpenStreetMap Nominatim
    // =====================================================================

    void appendVerifiedVinFastStations(SyncRegion region, MyVector<ApiStationInfo>& list) {
        (void)region;
        auto addIfNotDup = [&](const string& name, const string& addr, double lat, double lon,
                               int ports, float maxKW, const string& tag) {
            for (size_t i = 0; i < list.size(); ++i) {
                if (MapService::haversineKm(list[i].lat, list[i].lon, lat, lon) < 0.18) {
                    return; // Da co tram trong ban kinh 180m
                }
            }
            ApiStationInfo info = { name, addr, lat, lon, ports, maxKW, tag };
            list.push_back(info);
        };

        // 13 tram sac VinFast / V-Green trong diem tren dia ban TP. Da Nang (toa do dat lien chuan 100%)
        addIfNotDup("Trạm sạc VinFast ĐH Bách Khoa", "54 Nguyễn Lương Bằng, Hòa Khánh Bắc, Liên Chiểu, Đà Nẵng",
                    16.075016, 108.152724, 3, 150.0f, "VinFast / V-Green");
        addIfNotDup("Trạm sạc VinFast Cầu Rồng (APEC)", "Đường 2 Tháng 9, Công viên APEC, Hải Châu, Đà Nẵng",
                    16.058753, 108.223512, 3, 150.0f, "VinFast / V-Green");
        addIfNotDup("Trạm sạc VinFast Vincom Plaza", "910A Ngô Quyền, An Hải Bắc, Sơn Trà, Đà Nẵng",
                    16.071360, 108.230259, 4, 250.0f, "VinFast / V-Green");
        addIfNotDup("Trạm sạc VinFast Lotte Mart", "6 Nại Nam, Hòa Cường Bắc, Hải Châu, Đà Nẵng",
                    16.034935, 108.229229, 4, 150.0f, "VinFast / V-Green");
        addIfNotDup("Trạm sạc VinFast Nguyễn Văn Linh", "Đường Nguyễn Văn Linh, Nam Dương, Hải Châu, Đà Nẵng",
                    16.060460, 108.216379, 3, 60.0f, "VinFast / V-Green");
        addIfNotDup("Trạm sạc VinFast Sân bay Đà Nẵng", "Đường Duy Tân, Nhà ga Sân bay Quốc tế, Hải Châu, Đà Nẵng",
                    16.055420, 108.202380, 4, 250.0f, "VinFast / V-Green");
        addIfNotDup("Trạm sạc VinFast Biển Mỹ Khê", "Công viên Biển Đông, Võ Nguyên Giáp, Sơn Trà, Đà Nẵng",
                    16.068351, 108.245934, 3, 60.0f, "VinFast / V-Green");
        addIfNotDup("Trạm sạc VinFast Helio Center", "Đường 2 Tháng 9, Hòa Cường Bắc, Hải Châu, Đà Nẵng",
                    16.036183, 108.224724, 3, 150.0f, "VinFast / V-Green");
        addIfNotDup("Trạm sạc VinFast KCN Hòa Khánh", "Đường số 2, KCN Hòa Khánh, Liên Chiểu, Đà Nẵng",
                    16.082950, 108.134621, 3, 60.0f, "VinFast / V-Green");
        addIfNotDup("Trạm sạc VinFast FPT Complex", "Nam Kỳ Khởi Nghĩa, Hòa Hải, Ngũ Hành Sơn, Đà Nẵng",
                    15.979590, 108.262048, 4, 150.0f, "VinFast / V-Green");
        addIfNotDup("Trạm sạc VinFast Bệnh viện Vinmec", "323 Nguyễn Hữu Thọ, Hòa Cường Bắc, Hải Châu, Đà Nẵng",
                    16.037732, 108.210345, 3, 60.0f, "VinFast / V-Green");
        addIfNotDup("Trạm sạc VinFast Ga Đà Nẵng", "791 Hải Phòng, Tân Chính, Thanh Khê, Đà Nẵng",
                    16.071583, 108.209269, 2, 60.0f, "VinFast / V-Green");
        addIfNotDup("Trạm sạc VinFast Chợ Hàn", "119 Trần Phú, Hải Châu, Đà Nẵng",
                    16.068353, 108.224283, 2, 60.0f, "VinFast / V-Green");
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
    MyHashMap<long long> g_tileFailCooldown;
    atomic<int> g_activeZoom(13);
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

    atomic<bool> g_preferPngTiles(false);

    bool isPngBytes(const vector<unsigned char>& data) {
        return data.size() >= 64 &&
               data[0] == 0x89 && data[1] == 0x50 && data[2] == 0x4E && data[3] == 0x47;
    }

    bool isValidImageBytes(const vector<unsigned char>& data) {
        if (data.size() < 64) return false;
        bool isPng = isPngBytes(data);
        bool isJpg = (data[0] == 0xFF && data[1] == 0xD8 && data[2] == 0xFF);
        return isPng || isJpg;
    }

    bool loadTileFromDiskOrNet(int z, int x, int y, vector<unsigned char>& outImg, string& outDiskPath) {
        outImg.clear();
        bool pngOnly = g_preferPngTiles.load();
        char fname[128];
        if (pngOnly) {
            snprintf(fname, sizeof(fname), "cache\\tiles_png\\%d_%d_%d.png", z, x, y);
        } else {
            snprintf(fname, sizeof(fname), "cache\\tiles_v3\\%d_%d_%d.tile", z, x, y);
        }
        outDiskPath = fname;

        // 1. Kiem tra cache tren o cung truoc (toc do tuc thi + ho tro offline)
        {
            ifstream in(fname, ios::binary | ios::ate);
            if (in.is_open()) {
                streamsize sz = in.tellg();
                if (sz > 64) {
                    in.seekg(0, ios::beg);
                    outImg.resize((size_t)sz);
                    if (in.read((char*)outImg.data(), sz) &&
                        (pngOnly ? isPngBytes(outImg) : isValidImageBytes(outImg))) {
                        return true;
                    }
                    outImg.clear();
                }
            }
        }

        const wchar_t* gHosts[4] = { L"mt0.google.com", L"mt1.google.com", L"mt2.google.com", L"mt3.google.com" };
        const wchar_t* gHost = gHosts[abs(x + y) % 4];
        char pathBuf[160];
        string errDesc;
        bool ok = false;

        if (pngOnly) {
            // Che do 100% PNG (cho ban Raylib tat JPG): Uu tien Google Road PNG (4 shard CDN nhanh) -> OSM -> OSM DE -> HTTP
            snprintf(pathBuf, sizeof(pathBuf), "/vt/lyrs=m&x=%d&y=%d&z=%d&hl=vi", x, y, z);
            ok = httpGetBytes(gHost, asciiToWide(pathBuf), true, outImg, 4500, &errDesc);
            if (ok && !isPngBytes(outImg)) ok = false;

            if (!ok) {
                outImg.clear();
                snprintf(pathBuf, sizeof(pathBuf), "/%d/%d/%d.png", z, x, y);
                ok = httpGetBytes(L"tile.openstreetmap.org", asciiToWide(pathBuf), true, outImg, 4500, &errDesc);
                if (ok && !isPngBytes(outImg)) ok = false;
            }
            if (!ok) {
                outImg.clear();
                snprintf(pathBuf, sizeof(pathBuf), "/%d/%d/%d.png", z, x, y);
                ok = httpGetBytes(L"tile.openstreetmap.de", asciiToWide(pathBuf), true, outImg, 4500, &errDesc);
                if (ok && !isPngBytes(outImg)) ok = false;
            }
            if (!ok) {
                // Du phong HTTP (khong TLS) phong truong hop phan mem diet virus chan HTTPS
                outImg.clear();
                snprintf(pathBuf, sizeof(pathBuf), "/vt/lyrs=m&x=%d&y=%d&z=%d&hl=vi", x, y, z);
                ok = httpGetBytes(gHost, asciiToWide(pathBuf), false, outImg, 4500, &errDesc);
                if (ok && !isPngBytes(outImg)) ok = false;
            }
        } else {
            // Che do mac dinh: Esri CDN (nhanh, dep) -> du phong Google Road PNG -> OSM PNG -> HTTP PNG
            snprintf(pathBuf, sizeof(pathBuf), "/ArcGIS/rest/services/World_Street_Map/MapServer/tile/%d/%d/%d", z, y, x);
            ok = httpGetBytes(L"server.arcgisonline.com", asciiToWide(pathBuf), true, outImg, 4500, &errDesc);
            if (ok && !isValidImageBytes(outImg)) ok = false;

            if (!ok) {
                outImg.clear();
                snprintf(pathBuf, sizeof(pathBuf), "/vt/lyrs=m&x=%d&y=%d&z=%d&hl=vi", x, y, z);
                ok = httpGetBytes(gHost, asciiToWide(pathBuf), true, outImg, 4500, &errDesc);
                if (ok && !isPngBytes(outImg)) ok = false;
            }
            if (!ok) {
                outImg.clear();
                snprintf(pathBuf, sizeof(pathBuf), "/%d/%d/%d.png", z, x, y);
                ok = httpGetBytes(L"tile.openstreetmap.org", asciiToWide(pathBuf), true, outImg, 4500, &errDesc);
                if (ok && !isPngBytes(outImg)) ok = false;
            }
            if (!ok) {
                outImg.clear();
                snprintf(pathBuf, sizeof(pathBuf), "/vt/lyrs=m&x=%d&y=%d&z=%d&hl=vi", x, y, z);
                ok = httpGetBytes(gHost, asciiToWide(pathBuf), false, outImg, 4500, &errDesc);
                if (ok && !isPngBytes(outImg)) ok = false;
            }
        }

        // Luu cache xuong o cung neu tai thanh cong (van tra ve true ngay ca khi thu muc chi doc)
        if (ok && (pngOnly ? isPngBytes(outImg) : isValidImageBytes(outImg))) {
            setLastTileErr("");
            ofstream out(fname, ios::binary);
            if (out.is_open()) {
                out.write((const char*)outImg.data(), (streamsize)outImg.size());
            } else {
                outDiskPath.clear();
            }
            return true;
        }
        setLastTileErr(errDesc.empty() ? "Không thể tải ô bản đồ" : errDesc);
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

                // Bo qua tile cua muc zoom cu neu nguoi dung vua zoom sang muc moi (uu tien vung dang xem)
                int curZ = g_activeZoom.load();
                if (req.z != curZ && abs(req.z - curZ) > 0) {
                    g_tileRequested.remove(req.key);
                    continue;
                }
            }

            TilePayload payload;
            payload.z = req.z;
            payload.x = req.x;
            payload.y = req.y;
            payload.key = req.key;
            payload.success = loadTileFromDiskOrNet(req.z, req.x, req.y, payload.pngBytes, payload.diskPath);

            {
                lock_guard<mutex> lk(g_tileMutex);
                if (payload.success) {
                    g_tileFailCooldown.remove(req.key);
                    g_tileDoneQueue.enqueue(payload);
                } else {
                    // Go khoi g_tileRequested + dat cooldown 2 giay de tu dong tai lai, KHONG bi trang xam vinh vien
                    g_tileRequested.remove(req.key);
                    g_tileFailCooldown.put(req.key, (long long)time(nullptr));
                }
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
    getOrCreateSession();
    g_running.store(true);
    // Khoi dong 4 luong tai o ban do song song (Keep-Alive pooling)
    for (int i = 0; i < 4; ++i) {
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
    closeSharedSession();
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

bool MapService::isInDaNang(double lat, double lon) {
    // Pham vi dia ly TP. Da Nang (loai tru Hoi An, Ha Noi, TP.HCM...)
    return (lat >= 15.965 && lat <= 16.165 && lon >= 108.100 && lon <= 108.295);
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
        loc.lat = 16.075016;
        loc.lon = 108.152724;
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
    (void)region;
    (void)refLat;
    (void)refLon;
    if (g_syncing.exchange(true)) return;

    thread([]() {
        MyVector<ApiStationInfo> results;
        int osmCount = 0;

        // Chi gioi han nghiem ngat trong dia ban TP. Da Nang
        const double minLon = 108.100, maxLon = 108.295;
        const double minLat = 15.965,  maxLat = 16.165;

        // 1. Nap danh sach tram VinFast / V-Green da xac thuc toa do dat lien chinh xac tai Da Nang truoc
        appendVerifiedVinFastStations(REGION_DANANG, results);

        // 2. Goi OpenStreetMap Nominatim API bo sung cac diem VinFast khac trong dia ban Da Nang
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
                if (!MapService::isInDaNang(lat, lon)) continue;

                bool isCharger = (typ == "charging_station");
                bool isVfPoint = (cls == "amenity" || cls == "shop" || cls == "landuse");
                if (!isCharger && !isVfPoint) continue;

                // Khong them trung neu da co tram trong ban kinh 180m
                bool dup = false;
                for (size_t j = 0; j < results.size(); ++j) {
                    if (MapService::haversineKm(results[j].lat, results[j].lon, lat, lon) < 0.18) {
                        dup = true;
                        break;
                    }
                }
                if (dup) continue;

                string addr = cleanAddress(disp, name);
                string finalName = name.empty() ? "Trạm sạc VinFast" : name;
                if (!Algorithm::containsText(finalName, "tram")) {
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

        queryNominatim("VinFast");
        queryNominatim("trạm sạc VinFast");

        ostringstream msg;
        msg << "Đã đồng bộ " << results.size() << " trạm VinFast tại Đà Nẵng";
        if (osmCount > 0) msg << " (+" << osmCount << " từ OpenStreetMap API)";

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

void MapService::setActiveZoom(int zoom) {
    g_activeZoom.store(zoom);
}

void MapService::setPreferPngTiles(bool preferPng) {
    bool prev = g_preferPngTiles.exchange(preferPng);
    if (prev != preferPng) {
        resetTileRequests();
    }
}

bool MapService::isPreferPngTiles() {
    return g_preferPngTiles.load();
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

        // Cho cooldown 2 giay neu tile vua that bai, sau do tu dong tai lai
        long long lastFail = 0;
        if (g_tileFailCooldown.get(key, lastFail)) {
            if ((long long)time(nullptr) - lastFail < 2) return;
        }

        g_tileRequested.put(key, 1);
        TileCoord tc = { z, x, y, key };
        g_tileReqQueue.enqueue(tc);
    }
    g_tileCv.notify_one();
}

void MapService::markTileEvicted(const string& key) {
    lock_guard<mutex> lk(g_tileMutex);
    g_tileRequested.remove(key);
}

bool MapService::pollLoadedTile(TilePayload& outTile) {
    lock_guard<mutex> lk(g_tileMutex);
    return g_tileDoneQueue.dequeue(outTile);
}

void MapService::resetTileRequests() {
    lock_guard<mutex> lk(g_tileMutex);
    g_tileReqQueue.clear();
    g_tileRequested.clear();
    g_tileFailCooldown.clear();
}

string MapService::getLastTileError() {
    lock_guard<mutex> lk(g_errMutex);
    return g_lastTileError;
}

void MapService::reportTileDecodeError(const string& err) {
    setLastTileErr(err);
}
