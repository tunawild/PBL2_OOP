#pragma once
#include "Models.h"
#include <string>

using namespace std;

// =====================================================================
// DICH VU BAN DO OFFLINE DA NANG & TIM DUONG DI NGAN NHAT (DIJKSTRA)
// - Khong dung API ngoai, khong dung da luong, khong phu thuoc Internet
// - Do thi duong bo TP. Da Nang voi cac diem moc co dinh & 5 cay cau
// - Thuat toan Dijkstra co ban O(V^2) (Lectures 20-21, Lecture 23)
// =====================================================================

struct GeoPoint {
    double lat;
    double lon;
};

struct FixedPoint {
    const char* name;
    const char* address;
    double lat;
    double lon;
};

struct RoadNode {
    const char* name;
    double lat;
    double lon;
};

struct RoadEdge {
    int u;
    int v;
    bool isBridge;
};

struct RouteResult {
    bool valid;
    double distanceKm;          // Tong quang duong ngan nhat theo Dijkstra (km)
    double durationMin;         // Thoi gian di chuyen uoc luong (~35 km/h)
    int nodeCount;              // So giao lo di qua tren do thi
    MyVector<GeoPoint> points;  // Danh sach diem ve tuyen duong ngan nhat
    string summary;             // VD: "5.42 km • 9 phút (Dijkstra)"
    string pathNames;           // Chuoi ten cac giao lo / cau di qua

    RouteResult() : valid(false), distanceKm(0.0), durationMin(0.0), nodeCount(0) {}
};

struct UserLocation {
    double lat;
    double lon;
    string label;

    UserLocation() : lat(16.075016), lon(108.152724), label("ĐH Bách Khoa Đà Nẵng") {}
};

class MapService {
public:
    // --- Toan hoc dia ly: Haversine & pham vi TP. Da Nang ---
    static double haversineKm(double lat1, double lon1, double lat2, double lon2);
    static bool isInDaNang(double lat, double lon);

    // --- Do thi mang luoi duong chinh TP. Da Nang ---
    static int getRoadNodeCount();
    static RoadNode getRoadNode(int index);
    static int getRoadEdgeCount();
    static RoadEdge getRoadEdge(int index);
    static int findNearestRoadNode(double lat, double lon);

    // --- Thuat toan Dijkstra O(V^2) tim duong di ngan nhat tu 1 dinh nguon ---
    static void runDijkstra(int startNode, MyVector<double>& outDist, MyVector<int>& outParent);
    static RouteResult findShortestPath(double fromLat, double fromLon, double toLat, double toLon);

    // --- Danh sach cac diem moc co dinh tai TP. Da Nang ---
    static int getFixedPointCount();
    static FixedPoint getFixedPoint(int index);

    // --- Gan toa do co dinh cho tram theo ten / dia chi dia danh Da Nang ---
    static bool matchFixedLandmark(const string& text, bool isSwap, double& outLat, double& outLon);
};
