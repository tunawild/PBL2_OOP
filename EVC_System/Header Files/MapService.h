#pragma once
#include "Models.h"
#include <string>
#include <vector>

using namespace std;

// =====================================================================
// DICH VU BAN DO, DINH VI, CHI DUONG & DONG BO TRAM SAC VINFAST (API)
// Su dung WinHTTP (Windows native), OpenStreetMap, CartoDB Tiles, OSRM
// =====================================================================

struct GeoPoint {
    double lat;
    double lon;
};

struct ApiStationInfo {
    string name;
    string address;
    double lat;
    double lon;
    int suggestedPorts;     // So cong sac goi y (2 - 4 cong)
    float maxPowerKW;       // Cong suat cuc dai (22 / 60 / 150 / 250 kW)
    string sourceTag;       // "OpenStreetMap API" hoac "VinFast / V-Green"
};

struct RouteResult {
    bool valid;
    bool isRoadRoute;       // true = tuyen duong bo tu OSRM API, false = Haversine du phong
    double distanceKm;
    double durationMin;
    MyVector<GeoPoint> points;
    string summary;
    string errorMsg;

    RouteResult() : valid(false), isRoadRoute(false), distanceKm(0.0), durationMin(0.0) {}
};

struct UserLocation {
    double lat;
    double lon;
    string label;
    bool fromApi;

    UserLocation() : lat(16.0738), lon(108.1499), label("ĐH Bách Khoa Đà Nẵng"), fromApi(false) {}
};

struct TilePayload {
    int z;
    int x;
    int y;
    string key;
    string diskPath;
    vector<unsigned char> pngBytes;
    bool success;

    TilePayload() : z(0), x(0), y(0), success(false) {}
};

enum SyncRegion {
    REGION_DANANG = 0,
    REGION_NEARBY = 1,
    REGION_HANOI  = 2,
    REGION_HCM    = 3
};

class MapService {
public:
    // --- Khoi tao & giai phong luong nen (Worker Threads) ---
    static void init();
    static void shutdown();

    // --- Toan hoc ban do: Haversine, Pham vi Da Nang & Web Mercator (EPSG:3857) ---
    static double haversineKm(double lat1, double lon1, double lat2, double lon2);
    static bool isInDaNang(double lat, double lon);
    static void latLonToWorldPixel(double lat, double lon, int zoom, double& outX, double& outY);
    static void worldPixelToLatLon(double px, double py, int zoom, double& outLat, double& outLon);

    // --- Dinh vi vi tri hien tai (IP Geolocation API - bat dong bo) ---
    static void requestCurrentLocationAsync();
    static bool isLocating();
    static bool pollLocationResult(UserLocation& outLoc);

    // --- Dong bo danh sach tram sac VinFast / V-Green tu OpenStreetMap API ---
    static void requestVinFastStationsAsync(SyncRegion region, double refLat, double refLon);
    static bool isSyncingStations();
    static bool pollSyncResult(MyVector<ApiStationInfo>& outStations, string& outStatusMsg);

    // --- Tim duong di thuc te bang OSRM Routing API (bat dong bo) ---
    static void requestRouteAsync(double fromLat, double fromLon,
                                  double toLat, double toLon,
                                  const string& targetStationId);
    static bool isRouting();
    static bool pollRouteResult(RouteResult& outRoute, string& outTargetStationId);

    // --- Tai o ban do (Map Tiles) bat dong bo + Cache o cung ---
    static string makeTileKey(int z, int x, int y);
    static void setActiveZoom(int zoom);
    static void setPreferPngTiles(bool preferPng);
    static bool isPreferPngTiles();
    static void requestTile(int z, int x, int y);
    static void markTileEvicted(const string& key);
    static bool pollLoadedTile(TilePayload& outTile);
    static void resetTileRequests();
    static string getLastTileError();
    static void reportTileDecodeError(const string& err);
};
