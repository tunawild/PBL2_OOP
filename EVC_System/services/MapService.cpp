#include "MapService.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace std;

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace {

    // =====================================================================
    // 1. BANG CAC DIEM MOC CO DINH TAI TP. DA NANG (TOA DO DAT LIEN CHUAN)
    // =====================================================================

    struct LandmarkEntry {
        const char* name;
        const char* address;
        const char* key1;
        const char* key2;
        bool requireBoth;
        double lat;
        double lon;
        double swapLat;     // Neu = 0.0 thi dung chung lat/lon
        double swapLon;
    };

    const LandmarkEntry kFixedLandmarks[] = {
        { "ĐH Bách Khoa Đà Nẵng", "54 Nguyễn Lương Bằng, Liên Chiểu",
          "bach khoa", "nguyen luong bang", false, 16.075016, 108.152724, 16.074620, 108.153450 },
        { "Cầu Rồng (Công viên APEC)", "Đường 2 Tháng 9, Hải Châu",
          "cau rong", "apec", false, 16.058753, 108.223512, 16.059450, 108.223250 },
        { "Sân bay Quốc tế Đà Nẵng", "Đường Duy Tân, Hải Châu",
          "san bay da nang", nullptr, false, 16.055420, 108.202380, 0.0, 0.0 },
        { "Vincom Plaza Sơn Trà", "910A Ngô Quyền, Sơn Trà",
          "vincom plaza", "910a ngo quyen", false, 16.071360, 108.230259, 0.0, 0.0 },
        { "Biển Mỹ Khê (Biển Đông)", "Võ Nguyên Giáp, Sơn Trà",
          "my khe", "bien dong", false, 16.068351, 108.245934, 0.0, 0.0 },
        { "Chợ Hàn (Trung tâm)", "119 Trần Phú, Hải Châu",
          "cho han", nullptr, false, 16.068353, 108.224283, 0.0, 0.0 },
        { "Lotte Mart Đà Nẵng", "6 Nại Nam, Hòa Cường Bắc, Hải Châu",
          "lotte mart", nullptr, false, 16.034935, 108.229229, 0.0, 0.0 },
        { "KCN Hòa Khánh", "Đường số 2, Liên Chiểu",
          "hoa khanh", nullptr, false, 16.082950, 108.134621, 0.0, 0.0 },
        { "FPT Complex Đà Nẵng", "Nam Kỳ Khởi Nghĩa, Ngũ Hành Sơn",
          "fpt complex", nullptr, false, 15.979590, 108.262048, 0.0, 0.0 },
        { "Ga Đà Nẵng", "791 Hải Phòng, Thanh Khê",
          "ga da nang", nullptr, false, 16.071583, 108.209269, 0.0, 0.0 },
        { "Bệnh viện Vinmec", "323 Nguyễn Hữu Thọ, Hải Châu",
          "vinmec", nullptr, false, 16.037732, 108.210345, 0.0, 0.0 },
        { "Helio Center", "Đường 2 Tháng 9, Hải Châu",
          "helio", nullptr, false, 16.036183, 108.224724, 0.0, 0.0 },
        { "Nguyễn Văn Linh (Hải Châu)", "Đường Nguyễn Văn Linh, Hải Châu",
          "nguyen van linh", "da nang", true, 16.060460, 108.216379, 0.0, 0.0 }
    };

    const int kFixedLandmarkCount = (int)(sizeof(kFixedLandmarks) / sizeof(kFixedLandmarks[0]));

    bool matchesEntry(const string& text, const LandmarkEntry& lm) {
        bool m1 = Algorithm::containsText(text, lm.key1);
        if (!lm.key2) return m1;
        bool m2 = Algorithm::containsText(text, lm.key2);
        return lm.requireBoth ? (m1 && m2) : (m1 || m2);
    }

    // =====================================================================
    // 2. DO THI MANG LUOI DUONG CHINH TP. DA NANG (27 DINH - 43 CANH)
    //    Trong so moi canh la khoang cach Haversine (km) -> trong so duong
    //    Phu hop truc tiep voi thuat toan Dijkstra O(V^2)
    // =====================================================================

    const RoadNode kRoadNodes[] = {
        // --- Bo Tay Song Han (0..16) ---
        { "KCN Hòa Khánh",          16.082950, 108.134621 }, // 0
        { "ĐH Bách Khoa",           16.075016, 108.152724 }, // 1
        { "Ngã 3 Huế",              16.068000, 108.176000 }, // 2
        { "Biển Thanh Khê",         16.080200, 108.188000 }, // 3
        { "Điện Biên Phủ",          16.068200, 108.204000 }, // 4
        { "Ga Đà Nẵng",             16.071583, 108.209269 }, // 5
        { "Cầu Thuận Phước (Tây)",  16.093500, 108.217500 }, // 6
        { "Cầu Sông Hàn (Tây)",     16.072000, 108.222500 }, // 7
        { "Chợ Hàn",                16.068353, 108.224283 }, // 8
        { "Sân bay Đà Nẵng",        16.055420, 108.202380 }, // 9
        { "Nguyễn Văn Linh",        16.060460, 108.216379 }, // 10
        { "Cầu Rồng (Tây)",         16.058753, 108.223512 }, // 11
        { "Cầu Trần Thị Lý (Tây)",  16.050000, 108.224500 }, // 12
        { "BV Vinmec",              16.037732, 108.210345 }, // 13
        { "Helio Center",           16.036183, 108.224724 }, // 14
        { "Lotte Mart",             16.034935, 108.229229 }, // 15
        { "Ngã 4 Cẩm Lệ",           16.019500, 108.212000 }, // 16

        // --- Bo Dong Song Han (17..26) ---
        { "Ngô Quyền (Bắc)",        16.091380, 108.243316 }, // 17
        { "Vincom Plaza",           16.071360, 108.230259 }, // 18
        { "Biển Mỹ Khê",            16.068351, 108.245934 }, // 19
        { "Cầu Rồng (Đông)",        16.061500, 108.232500 }, // 20
        { "Võ Nguyên Giáp",         16.062000, 108.247500 }, // 21
        { "Cầu Trần Thị Lý (Đông)", 16.050000, 108.236000 }, // 22
        { "Hồ Xuân Hương",          16.035000, 108.241000 }, // 23
        { "Bắc Mỹ An",              16.035000, 108.251500 }, // 24
        { "Trường Sa / Non Nước",   16.006213, 108.265677 }, // 25
        { "FPT Complex",            15.979590, 108.262048 }  // 26
    };

    const RoadEdge kRoadEdges[] = {
        // Bo Tay Song Han
        { 0, 1, false },   // Nguyen Luong Bang
        { 1, 2, false },   // Ton Duc Thang
        { 1, 3, false },   // Ven bien Lien Chieu
        { 2, 3, false },   // Ha Huy Tap
        { 2, 4, false },   // Dien Bien Phu
        { 3, 5, false },   // Ong Ich Khiem
        { 3, 6, false },   // Nguyen Tat Thanh
        { 4, 5, false },   // Hai Phong
        { 4, 9, false },   // Nguyen Tri Phuong
        { 5, 7, false },   // Le Duan
        { 5, 8, false },   // Hung Vuong
        { 6, 7, false },   // Dong Da - Bach Dang
        { 7, 8, false },   // Bach Dang
        { 8, 10, false },  // Phan Chau Trinh
        { 8, 11, false },  // Bach Dang - APEC
        { 9, 10, false },  // Nguyen Van Linh (Tay)
        { 9, 13, false },  // Nguyen Huu Tho (Bac)
        { 10, 11, false }, // Nguyen Van Linh (Dong)
        { 10, 12, false }, // Nui Thanh - Trung Nu Vuong
        { 11, 12, false }, // Duong 2 Thang 9 (Bac)
        { 12, 13, false }, // Tieu La - 30 Thang 4
        { 12, 14, false }, // Duong 2 Thang 9 (Nam)
        { 13, 14, false }, // 30 Thang 4
        { 13, 16, false }, // Nguyen Huu Tho (Nam)
        { 14, 15, false }, // Nai Nam - 2 Thang 9
        { 14, 16, false }, // Cach Mang Thang 8

        // 5 cay cau bac qua Song Han
        { 6, 17, true },   // Cau Thuan Phuoc
        { 7, 18, true },   // Cau Song Han
        { 11, 20, true },  // Cau Rong
        { 12, 22, true },  // Cau Tran Thi Ly
        { 15, 23, true },  // Cau Tien Son

        // Bo Dong Song Han
        { 17, 18, false }, // Ngo Quyen (Bac)
        { 17, 19, false }, // Hoang Sa - Vo Nguyen Giap
        { 18, 19, false }, // Pham Van Dong
        { 18, 20, false }, // Ngo Quyen (Giua)
        { 19, 21, false }, // Vo Nguyen Giap (My Khe)
        { 20, 21, false }, // Vo Van Kiet
        { 20, 22, false }, // Ngo Quyen (Nam)
        { 21, 24, false }, // Vo Nguyen Giap (Bac My An)
        { 22, 23, false }, // Ngu Hanh Son
        { 23, 24, false }, // Ho Xuan Huong
        { 23, 25, false }, // Le Van Hien
        { 24, 25, false }, // Truong Sa
        { 25, 26, false }  // Nam Ky Khoi Nghia -> FPT Complex
    };

    const int kRoadNodeCount = (int)(sizeof(kRoadNodes) / sizeof(kRoadNodes[0]));
    const int kRoadEdgeCount = (int)(sizeof(kRoadEdges) / sizeof(kRoadEdges[0]));

} // anonymous namespace

// =====================================================================
// CAI DAT CAC PHUONG THUC PUBLIC CUA MAP SERVICE
// =====================================================================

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
    return (lat >= 15.965 && lat <= 16.165 && lon >= 108.100 && lon <= 108.295);
}

int MapService::getRoadNodeCount() {
    return kRoadNodeCount;
}

RoadNode MapService::getRoadNode(int index) {
    if (index < 0 || index >= kRoadNodeCount) return kRoadNodes[0];
    return kRoadNodes[index];
}

int MapService::getRoadEdgeCount() {
    return kRoadEdgeCount;
}

RoadEdge MapService::getRoadEdge(int index) {
    if (index < 0 || index >= kRoadEdgeCount) return kRoadEdges[0];
    return kRoadEdges[index];
}

int MapService::findNearestRoadNode(double lat, double lon) {
    int best = 0;
    double bestKm = haversineKm(lat, lon, kRoadNodes[0].lat, kRoadNodes[0].lon);
    for (int i = 1; i < kRoadNodeCount; ++i) {
        double d = haversineKm(lat, lon, kRoadNodes[i].lat, kRoadNodes[i].lon);
        if (d < bestKm) {
            bestKm = d;
            best = i;
        }
    }
    return best;
}

void MapService::runDijkstra(int startNode, MyVector<double>& outDist, MyVector<int>& outParent) {
    const double INF = 1e18;
    outDist.clear();
    outParent.clear();
    MyVector<bool> visited;

    for (int i = 0; i < kRoadNodeCount; ++i) {
        outDist.push_back(INF);
        outParent.push_back(-1);
        visited.push_back(false);
    }
    if (startNode < 0 || startNode >= kRoadNodeCount) return;

    outDist[(size_t)startNode] = 0.0;

    // Thuat toan Dijkstra co ban O(V^2):
    // Moi buoc chon tham lam dinh u chua tham co khoang cach nho nhat, sau do thu gian cac canh ke
    for (int iter = 0; iter < kRoadNodeCount; ++iter) {
        int u = -1;
        for (int i = 0; i < kRoadNodeCount; ++i) {
            if (!visited[(size_t)i] && outDist[(size_t)i] < INF) {
                if (u == -1 || outDist[(size_t)i] < outDist[(size_t)u]) {
                    u = i;
                }
            }
        }
        if (u == -1) break;
        visited[(size_t)u] = true;

        for (int e = 0; e < kRoadEdgeCount; ++e) {
            int v = -1;
            if (kRoadEdges[e].u == u) v = kRoadEdges[e].v;
            else if (kRoadEdges[e].v == u) v = kRoadEdges[e].u;
            if (v == -1 || visited[(size_t)v]) continue;

            double w = haversineKm(kRoadNodes[u].lat, kRoadNodes[u].lon,
                                   kRoadNodes[v].lat, kRoadNodes[v].lon);
            if (outDist[(size_t)u] + w < outDist[(size_t)v]) {
                outDist[(size_t)v] = outDist[(size_t)u] + w;
                outParent[(size_t)v] = u;
            }
        }
    }
}

RouteResult MapService::findShortestPath(double fromLat, double fromLon, double toLat, double toLon) {
    RouteResult res;
    double directKm = haversineKm(fromLat, fromLon, toLat, toLon);
    int startNode = findNearestRoadNode(fromLat, fromLon);
    int endNode   = findNearestRoadNode(toLat, toLon);

    // 1. Truong hop 2 diem rat gan nhau hoac cung nut giao lo -> noi thang truc tiep
    if (directKm < 0.35 || startNode == endNode) {
        res.valid = true;
        res.distanceKm = directKm;
        res.durationMin = max(1.0, (res.distanceKm / 35.0) * 60.0);
        res.nodeCount = 1;
        res.points.push_back(GeoPoint{ fromLat, fromLon });
        res.points.push_back(GeoPoint{ toLat, toLon });
        res.pathNames = string(kRoadNodes[endNode].name) + " (Lân cận)";

        char buf[96];
        if (res.distanceKm < 1.0) {
            snprintf(buf, sizeof(buf), "%d m • %.0f phút (Dijkstra)",
                     (int)llround(res.distanceKm * 1000.0), res.durationMin);
        } else {
            snprintf(buf, sizeof(buf), "%.2f km • %.0f phút (Dijkstra)",
                     res.distanceKm, res.durationMin);
        }
        res.summary = buf;
        return res;
    }

    // 2. Chay Dijkstra tu startNode
    MyVector<double> dist;
    MyVector<int> parent;
    runDijkstra(startNode, dist, parent);

    // 3. Truy vet nguoc tu endNode -> startNode
    MyVector<int> revPath;
    for (int cur = endNode; cur != -1; cur = parent[(size_t)cur]) {
        revPath.push_back(cur);
        if (cur == startNode) break;
    }

    MyVector<int> nodePath;
    for (size_t i = revPath.size(); i > 0; --i) {
        nodePath.push_back(revPath[i - 1]);
    }

    // 4. Dung danh sach toa do ve tuyen duong & tinh tong quang duong
    double snapStartKm = haversineKm(fromLat, fromLon, kRoadNodes[startNode].lat, kRoadNodes[startNode].lon);
    double snapEndKm   = haversineKm(kRoadNodes[endNode].lat, kRoadNodes[endNode].lon, toLat, toLon);

    res.points.push_back(GeoPoint{ fromLat, fromLon });
    for (size_t i = 0; i < nodePath.size(); ++i) {
        int idx = nodePath[i];
        // Tranh trung diem neu nguoi dung/tram nam sat nut giao lo (< 40m)
        if (i == 0 && snapStartKm < 0.04) continue;
        if (i + 1 == nodePath.size() && snapEndKm < 0.04) continue;
        res.points.push_back(GeoPoint{ kRoadNodes[idx].lat, kRoadNodes[idx].lon });
    }
    res.points.push_back(GeoPoint{ toLat, toLon });

    res.valid = true;
    res.distanceKm = snapStartKm + dist[(size_t)endNode] + snapEndKm;
    res.durationMin = max(1.0, (res.distanceKm / 35.0) * 60.0);
    res.nodeCount = (int)nodePath.size();

    // 5. Ghep chuoi ten cac giao lo chinh tren duong di ngan nhat
    if (nodePath.size() <= 4) {
        for (size_t i = 0; i < nodePath.size(); ++i) {
            if (i > 0) res.pathNames += " → ";
            res.pathNames += kRoadNodes[nodePath[i]].name;
        }
    } else {
        // Hien thi: Nut dau -> Nut giua (uu tien cay cau di qua) -> Nut cuoi
        size_t midIdx = nodePath.size() / 2;
        for (size_t i = 1; i < nodePath.size(); ++i) {
            int a = nodePath[i - 1], b = nodePath[i];
            for (int e = 0; e < kRoadEdgeCount; ++e) {
                if (kRoadEdges[e].isBridge &&
                    ((kRoadEdges[e].u == a && kRoadEdges[e].v == b) ||
                     (kRoadEdges[e].u == b && kRoadEdges[e].v == a))) {
                    midIdx = (i + 1 < nodePath.size()) ? i : (i - 1);
                    break;
                }
            }
        }
        res.pathNames = string(kRoadNodes[nodePath[0]].name) + " → " +
                        string(kRoadNodes[nodePath[midIdx]].name) + " → " +
                        string(kRoadNodes[nodePath[nodePath.size() - 1]].name);
    }

    char buf[112];
    if (res.distanceKm < 1.0) {
        snprintf(buf, sizeof(buf), "%d m • %.0f phút (Dijkstra • %d nút)",
                 (int)llround(res.distanceKm * 1000.0), res.durationMin, res.nodeCount);
    } else {
        snprintf(buf, sizeof(buf), "%.2f km • %.0f phút (Dijkstra • %d nút)",
                 res.distanceKm, res.durationMin, res.nodeCount);
    }
    res.summary = buf;
    return res;
}

int MapService::getFixedPointCount() {
    return kFixedLandmarkCount;
}

FixedPoint MapService::getFixedPoint(int index) {
    int safeIdx = ((index % kFixedLandmarkCount) + kFixedLandmarkCount) % kFixedLandmarkCount;
    const LandmarkEntry& e = kFixedLandmarks[safeIdx];
    return FixedPoint{ e.name, e.address, e.lat, e.lon };
}

bool MapService::matchFixedLandmark(const string& text, bool isSwap, double& outLat, double& outLon) {
    for (int i = 0; i < kFixedLandmarkCount; ++i) {
        if (matchesEntry(text, kFixedLandmarks[i])) {
            bool useSwap = isSwap && kFixedLandmarks[i].swapLat != 0.0;
            outLat = useSwap ? kFixedLandmarks[i].swapLat : kFixedLandmarks[i].lat;
            outLon = useSwap ? kFixedLandmarks[i].swapLon : kFixedLandmarks[i].lon;
            return true;
        }
    }
    return false;
}
