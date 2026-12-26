#include "UI.h"
#include <algorithm>
#include <cmath>
#include <cstring>

using namespace std;
using namespace Theme;
using namespace UIHelpers;

// =====================================================================
// MODULE BAN DO OFFLINE TP. DA NANG (DIEM CO DINH & KHOANG CACH HAVERSINE)
// - Khong goi API ngoai, khong tai tile, khong da luong -> on dinh 100%
// - OOP6 Da hinh StationBase: xu ly chung ChargingStation & SwapStation
// - CTDL & GT: MergeSort sap xep theo khoang cach + Greedy tim tram gan nhat
// - Dieu khien 100% bang ban phim (WASD, +/-, [/], L, P, N)
// =====================================================================

namespace {

    // 1 do vi do ~ 111.32 km, 1 do kinh do tai vi do Da Nang (~16.05N) ~ 106.98 km
    const double KM_PER_LAT = 111.32;
    const double KM_PER_LON = 106.98;

    // Ve tam giac dung chieu nguoc kim dong ho (CCW) trong he toa do man hinh Raylib (+Y xuong)
    void drawSafeTriangle(Vector2 a, Vector2 b, Vector2 c, Color col) {
        float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
        if (cross > 0.0f) {
            Vector2 tmp = b;
            b = c;
            c = tmp;
        }
        DrawTriangle(a, b, c, col);
    }

    void drawSafeQuad(Vector2 a, Vector2 b, Vector2 c, Vector2 d, Color col) {
        drawSafeTriangle(a, b, c, col);
        drawSafeTriangle(a, c, d, col);
    }

    // Ve ban do nen TP. Da Nang (Bien Dong, Vinh Da Nang, Song Han, truc duong chinh & ten quan)
    template <typename GeoFn>
    void drawDaNangCanvas(Rectangle mapRect, float pxPerKm, GeoFn geoToScreen) {
        const Color LAND_BG     = { 242, 246, 250, 255 };
        const Color GRID_COL    = { 226, 232, 240, 160 };
        const Color SEA_COL     = { 199, 227, 248, 255 };
        const Color COAST_COL   = { 147, 197, 235, 255 };
        const Color RIVER_COL   = { 182, 219, 246, 255 };
        const Color ROAD_BORDER = { 203, 213, 225, 235 };
        const Color ROAD_FILL   = { 255, 255, 255, 250 };
        const Color BRIDGE_COL  = { 245, 158, 11, 220 };
        const Color LABEL_LAND  = { 100, 116, 139, 170 };
        const Color LABEL_WATER = { 37, 99, 165, 175 };

        DrawRectangleRec(mapRect, LAND_BG);

        // 1. Luoi toa do nhe moi 0.02 do (~2.2 km)
        for (double lat = 15.96; lat <= 16.16; lat += 0.02) {
            Vector2 p1 = geoToScreen(lat, 108.08);
            Vector2 p2 = geoToScreen(lat, 108.32);
            DrawLineEx(p1, p2, 1.0f, GRID_COL);
        }
        for (double lon = 108.10; lon <= 108.30; lon += 0.02) {
            Vector2 p1 = geoToScreen(15.94, lon);
            Vector2 p2 = geoToScreen(16.16, lon);
            DrawLineEx(p1, p2, 1.0f, GRID_COL);
        }

        auto drawPath = [&](const GeoPoint* pts, int n, float width, Color col) {
            for (int i = 0; i + 1 < n; ++i) {
                Vector2 a = geoToScreen(pts[i].lat, pts[i].lon);
                Vector2 b = geoToScreen(pts[i + 1].lat, pts[i + 1].lon);
                DrawLineEx(a, b, width, col);
                DrawCircleV(a, width * 0.5f, col);
            }
            if (n > 0) {
                DrawCircleV(geoToScreen(pts[n - 1].lat, pts[n - 1].lon), width * 0.5f, col);
            }
        };

        // 2. Bien Dong (phia Dong)
        const GeoPoint eastCoast[] = {
            { 16.250, 108.250 }, { 16.118, 108.250 }, { 16.112, 108.272 },
            { 16.092, 108.252 }, { 16.074, 108.249 }, { 16.058, 108.250 },
            { 16.036, 108.255 }, { 16.008, 108.268 }, { 15.950, 108.295 },
            { 15.860, 108.315 }
        };
        const int eastN = (int)(sizeof(eastCoast) / sizeof(eastCoast[0]));
        float farRight = mapRect.x + mapRect.width + 240.0f;
        for (int i = 0; i + 1 < eastN; ++i) {
            Vector2 a = geoToScreen(eastCoast[i].lat, eastCoast[i].lon);
            Vector2 b = geoToScreen(eastCoast[i + 1].lat, eastCoast[i + 1].lon);
            drawSafeQuad(a, b, Vector2{ farRight, b.y }, Vector2{ farRight, a.y }, SEA_COL);
        }
        drawPath(eastCoast + 1, eastN - 2, 2.0f, COAST_COL);

        // 3. Vinh Da Nang (phia Bac)
        const GeoPoint northBay[] = {
            { 16.165, 108.020 }, { 16.135, 108.100 }, { 16.110, 108.132 },
            { 16.093, 108.152 }, { 16.082, 108.173 }, { 16.079, 108.198 },
            { 16.096, 108.221 }, { 16.108, 108.234 }, { 16.118, 108.250 }
        };
        const int bayN = (int)(sizeof(northBay) / sizeof(northBay[0]));
        float farTop = mapRect.y - 240.0f;
        for (int i = 0; i + 1 < bayN; ++i) {
            Vector2 a = geoToScreen(northBay[i].lat, northBay[i].lon);
            Vector2 b = geoToScreen(northBay[i + 1].lat, northBay[i + 1].lon);
            drawSafeQuad(Vector2{ a.x, farTop }, a, b, Vector2{ b.x, farTop }, SEA_COL);
        }
        drawPath(northBay + 1, bayN - 1, 2.0f, COAST_COL);

        // 4. Song Han & Song Cam Le
        float riverW = fmaxf(6.0f, pxPerKm * 0.40f);
        const GeoPoint hanRiver[] = {
            { 16.104, 108.221 }, { 16.092, 108.221 }, { 16.072, 108.225 },
            { 16.061, 108.227 }, { 16.050, 108.229 }, { 16.033, 108.233 },
            { 16.021, 108.236 }, { 16.004, 108.248 }, { 15.978, 108.268 },
            { 15.955, 108.280 }
        };
        const GeoPoint camLeRiver[] = {
            { 16.021, 108.236 }, { 16.017, 108.214 }, { 16.010, 108.192 },
            { 16.002, 108.160 }
        };
        drawPath(hanRiver, (int)(sizeof(hanRiver) / sizeof(hanRiver[0])), riverW, RIVER_COL);
        drawPath(camLeRiver, (int)(sizeof(camLeRiver) / sizeof(camLeRiver[0])), riverW * 0.72f, RIVER_COL);

        // 5. Ve mang luoi duong chinh & 5 cay cau tu do thi MapService
        float roadOuter = fmaxf(4.6f, pxPerKm * 0.24f);
        float roadInner = fmaxf(2.6f, roadOuter - 2.0f);
        float bridgeW   = fmaxf(4.2f, roadInner + 1.4f);
        int edgeCount   = MapService::getRoadEdgeCount();
        int nodeCount   = MapService::getRoadNodeCount();

        // Lop 1: Vien duong (duong thuong)
        for (int i = 0; i < edgeCount; ++i) {
            RoadEdge e = MapService::getRoadEdge(i);
            if (e.isBridge) continue;
            RoadNode a = MapService::getRoadNode(e.u);
            RoadNode b = MapService::getRoadNode(e.v);
            DrawLineEx(geoToScreen(a.lat, a.lon), geoToScreen(b.lat, b.lon), roadOuter, ROAD_BORDER);
        }
        // Lop 2: Loi duong trang
        for (int i = 0; i < edgeCount; ++i) {
            RoadEdge e = MapService::getRoadEdge(i);
            if (e.isBridge) continue;
            RoadNode a = MapService::getRoadNode(e.u);
            RoadNode b = MapService::getRoadNode(e.v);
            Vector2 pa = geoToScreen(a.lat, a.lon);
            Vector2 pb = geoToScreen(b.lat, b.lon);
            DrawLineEx(pa, pb, roadInner, ROAD_FILL);
            DrawCircleV(pa, roadInner * 0.5f, ROAD_FILL);
            DrawCircleV(pb, roadInner * 0.5f, ROAD_FILL);
        }
        // Lop 3: 5 cay cau noi bat bac qua Song Han
        for (int i = 0; i < edgeCount; ++i) {
            RoadEdge e = MapService::getRoadEdge(i);
            if (!e.isBridge) continue;
            RoadNode a = MapService::getRoadNode(e.u);
            RoadNode b = MapService::getRoadNode(e.v);
            DrawLineEx(geoToScreen(a.lat, a.lon), geoToScreen(b.lat, b.lon), bridgeW, BRIDGE_COL);
        }
        // Lop 4: Cham giao lo nho tren do thi duong bo
        for (int i = 0; i < nodeCount; ++i) {
            RoadNode nd = MapService::getRoadNode(i);
            DrawCircleV(geoToScreen(nd.lat, nd.lon), S(2.6f), Color{ 148, 163, 184, 150 });
        }

        // 6. Nhan cac quan & vung bien/song
        auto drawAreaLabel = [&](double lat, double lon, const char* txt, Color col, float fs) {
            Vector2 p = geoToScreen(lat, lon);
            float tw = Theme::TextWidth(txt, fs, BOLD);
            Theme::Text(txt, p.x - tw * 0.5f, p.y - fs * 0.5f, fs, col, BOLD);
        };

        float distFs = S(11.5f);
        drawAreaLabel(16.078, 108.145, "LIÊN CHIỂU",    LABEL_LAND, distFs);
        drawAreaLabel(16.067, 108.186, "THANH KHÊ",     LABEL_LAND, distFs);
        drawAreaLabel(16.046, 108.216, "HẢI CHÂU",      LABEL_LAND, distFs);
        drawAreaLabel(16.082, 108.241, "SƠN TRÀ",       LABEL_LAND, distFs);
        drawAreaLabel(16.014, 108.192, "CẨM LỆ",        LABEL_LAND, distFs);
        drawAreaLabel(15.998, 108.250, "NGŨ HÀNH SƠN",  LABEL_LAND, distFs);

        drawAreaLabel(16.106, 108.178, "VỊNH ĐÀ NẴNG",  LABEL_WATER, S(12.5f));
        drawAreaLabel(16.048, 108.273, "BIỂN ĐÔNG",     LABEL_WATER, S(12.5f));
        drawAreaLabel(16.042, 108.231, "Sông Hàn",      LABEL_WATER, S(10.5f));
    }

} // anonymous namespace

// =====================================================================
// THU THAP & SAP XEP TRAM THEO KHOANG CACH (OOP6 DA HINH + MERGESORT)
// =====================================================================

void AppUI::BuildSortedMapEntries(MyVector<MapStationEntry>& outEntries) {
    outEntries.clear();

    // Chay Dijkstra 1 lan tu nut gan vi tri nguoi dung -> tra cuu khoang cach ngan nhat O(1) moi tram
    int startNode = MapService::findNearestRoadNode(userLocation.lat, userLocation.lon);
    RoadNode sn = MapService::getRoadNode(startNode);
    double snapStartKm = MapService::haversineKm(userLocation.lat, userLocation.lon, sn.lat, sn.lon);
    MyVector<double> distFromStart;
    MyVector<int> parent;
    MapService::runDijkstra(startNode, distFromStart, parent);

    // Da hinh StationBase (OOP6): dung chung 1 ham cho ca Tram sac va Tu doi pin
    auto appendStation = [&](const StationBase& st) {
        if (!st.hasCoordinates() || !MapService::isInDaNang(st.getLatitude(), st.getLongitude())) return;
        MapStationEntry e;
        e.id = st.getStationId();
        e.name = st.getName();
        e.address = st.getAddress();
        e.lat = st.getLatitude();
        e.lon = st.getLongitude();

        double directKm = MapService::haversineKm(userLocation.lat, userLocation.lon, e.lat, e.lon);
        int endNode = MapService::findNearestRoadNode(e.lat, e.lon);
        if (directKm < 0.35 || startNode == endNode) {
            e.distKm = directKm;
        } else {
            RoadNode en = MapService::getRoadNode(endNode);
            double snapEndKm = MapService::haversineKm(en.lat, en.lon, e.lat, e.lon);
            e.distKm = snapStartKm + distFromStart[(size_t)endNode] + snapEndKm;
        }

        e.isSwap = st.isSwapStation();
        e.availCount = st.getAvailableUnits();
        e.totalCount = st.getTotalUnits();
        e.statusSummary = st.getMapStatusSummary();

        int code = st.getMapStatusCode();
        if (code == 3)      e.pinColor = (e.availCount > 0) ? VIOLET_ACCENT : DANGER;
        else if (code == 0) e.pinColor = SUCCESS;
        else if (code == 1) e.pinColor = DANGER;
        else                e.pinColor = WARNING;
        outEntries.push_back(e);
    };

    const MyVector<ChargingStation>& stations = sm.getStations();
    for (size_t i = 0; i < stations.size(); ++i) appendStation(stations[i]);
    const MyVector<SwapStation>& swaps = sm.getSwapStations();
    for (size_t i = 0; i < swaps.size(); ++i) appendStation(swaps[i]);

    // Sap xep theo do dai duong di ngan nhat (Dijkstra) tang dan bang MergeSort O(n log n)
    outEntries.sort([](const MapStationEntry& a, const MapStationEntry& b) {
        return a.distKm < b.distKm;
    });
}

void AppUI::FitMapToPoints(double lat1, double lon1, double lat2, double lon2) {
    mapCenterLat = (lat1 + lat2) * 0.5;
    mapCenterLon = (lon1 + lon2) * 0.5;
    double spanLatKm = fabs(lat2 - lat1) * KM_PER_LAT;
    double spanLonKm = fabs(lon2 - lon1) * KM_PER_LON;
    double spanKm = fmax(spanLatKm, spanLonKm);
    if (spanKm < 1.0) {
        mapZoom = 2.2f;
    } else {
        float targetZoom = (float)(11.5 / spanKm);
        mapZoom = fmaxf(0.85f, fminf(2.6f, targetZoom));
    }
}

void AppUI::SelectMapStation(const string& stationId, bool isSwap, bool centerOnMap) {
    selectedMapStationId = stationId;
    selectedMapIsSwap = isSwap;

    const StationBase* target = isSwap
        ? (const StationBase*)sm.getSwapStationById(stationId)
        : (const StationBase*)sm.getStationById(stationId);

    if (target && target->hasCoordinates()) {
        if (centerOnMap) {
            FitMapToPoints(userLocation.lat, userLocation.lon, target->getLatitude(), target->getLongitude());
        }
        activeRoute = MapService::findShortestPath(userLocation.lat, userLocation.lon,
                                                   target->getLatitude(), target->getLongitude());
    } else {
        activeRoute = RouteResult();
    }
}

void AppUI::FocusNearestStation(bool requireAvailable) {
    // Thuat toan Tham lam (Greedy): chon tram dau tien hop le trong danh sach da sap xep gan nhat
    MyVector<MapStationEntry> entries;
    BuildSortedMapEntries(entries);

    string bestId = "";
    for (size_t i = 0; i < entries.size(); ++i) {
        if (entries[i].isSwap) continue;
        if (requireAvailable && entries[i].availCount <= 0) continue;
        bestId = entries[i].id;
        break;
    }
    if (bestId.empty() && !sm.getStations().empty()) {
        bestId = sm.getStations()[0].getStationId();
    }

    if (!bestId.empty()) {
        SelectMapStation(bestId, false, true);
        toast.Show("Đã chọn trạm sạc gần nhất từ " + userLocation.label, UI::TOAST_INFO);
    } else {
        toast.Show("Chưa có trạm sạc nào trong hệ thống!", UI::TOAST_ERROR);
    }
}

void AppUI::DrawAdminMap() {
    DrawAdminSidebar();
    DrawAdminHeader("Bản đồ trạm sạc Đà Nẵng", "");

    float startX = S(SIDEBAR_W) + S(24.0f);
    float contentW = (float)GetScreenWidth() - startX - S(24.0f);
    float topY = S(HEADER_H) + S(16.0f);
    float contentH = (float)GetScreenHeight() - UI::HelpBarHeight() - topY - S(12.0f);

    DrawStationMapPanel(Rectangle{ startX, topY, contentW, contentH }, true);
}

void AppUI::DrawStationMapPanel(Rectangle area, bool isAdmin) {
    bool wasPickMode = mapPickLocationMode;
    auto fmtDist = [](double km) -> string {
        if (km < 1.0) return TextFormat("%d m", (int)llround(km * 1000.0));
        if (km < 10.0) return TextFormat("%.2f km", km);
        return TextFormat("%.1f km", km);
    };

    float gap = S(16.0f);
    float sidePanelW = fminf(S(348.0f), area.width * 0.30f);
    if (sidePanelW < S(290.0f)) sidePanelW = S(290.0f);
    float mapW = area.width - sidePanelW - gap;

    float toolH = S(40.0f);
    float toolGap = S(10.0f);
    Rectangle mapRect = { area.x, area.y + toolH + toolGap, mapW, area.height - toolH - toolGap };
    Rectangle listPanel = { area.x + mapW + gap, area.y, sidePanelW, area.height };

    // --- Thanh cong cu 2 nut don gian dung chung cho Admin va Khach hang ---
    {
        float bGap = S(10.0f);
        float btnEach = fminf(S(210.0f), floorf((mapW - bGap) / 2.0f));
        float cx = area.x;

        if (UI::Button(Rectangle{ cx, area.y, btnEach, toolH },
                       mapPickLocationMode ? "Đang đặt vị trí (Esc hủy)" : "Đặt vị trí (P)",
                       mapPickLocationMode ? UI::BTN_WARNING : UI::BTN_SECONDARY, false, S(13.5f))) {
            mapPickLocationMode = true;
            UI::SetArrowNavEnabled(false);
        }
        cx += btnEach + bGap;

        if (UI::Button(Rectangle{ cx, area.y, btnEach, toolH }, "Trạm gần nhất (N)", UI::BTN_PRIMARY, false, S(13.5f))) {
            FocusNearestStation(true);
        }
    }

    // --- Thu thap & sap xep danh sach tram theo khoang cach ---
    MyVector<MapStationEntry> allEntries;
    BuildSortedMapEntries(allEntries);

    int selectedIdx = -1;
    for (int i = 0; i < (int)allEntries.size(); ++i) {
        if (allEntries[(size_t)i].id == selectedMapStationId && allEntries[(size_t)i].isSwap == selectedMapIsSwap) {
            selectedIdx = i;
            break;
        }
    }
    if (selectedIdx < 0 && !allEntries.empty()) {
        SelectMapStation(allEntries[0].id, allEntries[0].isSwap, false);
        selectedIdx = 0;
    }

    // =================================================================
    // PHAN TRAI: KHUNG BAN DO OFFLINE TP. DA NANG
    // =================================================================
    UI::Card(mapRect, RADIUS_LG, Color{ 235, 241, 248, 255 }, true);

    float pxPerKm = (fminf(mapRect.width, mapRect.height) / 16.0f) * mapZoom;
    auto geoToScreen = [&](double lat, double lon) -> Vector2 {
        float dx = (float)((lon - mapCenterLon) * KM_PER_LON * pxPerKm);
        float dy = (float)((mapCenterLat - lat) * KM_PER_LAT * pxPerKm);
        return Vector2{ mapRect.x + mapRect.width * 0.5f + dx,
                        mapRect.y + mapRect.height * 0.5f + dy };
    };

    // --- Dieu khien ban do bang ban phim ---
    bool canUseMapKeys = mapPickLocationMode || (UI::InputEnabled() && !UI::IsAnyTextBoxFocused());
    if (canUseMapKeys) {
        float panPx = 380.0f * GetFrameTime();
        double panX = 0.0, panY = 0.0;
        if (IsKeyDown(KEY_W) || (mapPickLocationMode && IsKeyDown(KEY_UP)))    panY -= panPx;
        if (IsKeyDown(KEY_S) || (mapPickLocationMode && IsKeyDown(KEY_DOWN)))  panY += panPx;
        if (IsKeyDown(KEY_A) || (mapPickLocationMode && IsKeyDown(KEY_LEFT)))  panX -= panPx;
        if (IsKeyDown(KEY_D) || (mapPickLocationMode && IsKeyDown(KEY_RIGHT))) panX += panPx;

        if (panX != 0.0 || panY != 0.0) {
            mapCenterLon += panX / (KM_PER_LON * pxPerKm);
            mapCenterLat -= panY / (KM_PER_LAT * pxPerKm);
            mapCenterLat = fmax(15.965, fmin(16.140, mapCenterLat));
            mapCenterLon = fmax(108.110, fmin(108.285, mapCenterLon));
        }

        if (IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD)) {
            mapZoom = fminf(3.5f, mapZoom * 1.25f);
        }
        if (IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT)) {
            mapZoom = fmaxf(0.75f, mapZoom / 1.25f);
        }

        if (mapPickLocationMode) {
            if (IsKeyPressed(KEY_ESCAPE)) {
                mapPickLocationMode = false;
                UI::SetArrowNavEnabled(true);
                UI::ConsumeActivation();
            } else if (wasPickMode && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE))) {
                userLocation.lat = mapCenterLat;
                userLocation.lon = mapCenterLon;
                userLocation.label = TextFormat("Điểm chọn (%.4f, %.4f)", mapCenterLat, mapCenterLon);
                mapPickLocationMode = false;
                UI::SetArrowNavEnabled(true);
                UI::ConsumeActivation();
                toast.Show("Đã đặt điểm xuất phát mới trên bản đồ!", UI::TOAST_SUCCESS);
                if (!selectedMapStationId.empty()) {
                    SelectMapStation(selectedMapStationId, selectedMapIsSwap, false);
                }
            }
        } else {
            if (IsKeyPressed(KEY_P)) {
                mapPickLocationMode = true;
                UI::SetArrowNavEnabled(false);
                UI::ConsumeActivation();
            } else if (IsKeyPressed(KEY_N)) {
                FocusNearestStation(true);
            } else if (!allEntries.empty() && (IsKeyPressed(KEY_LEFT_BRACKET) || IsKeyPressed(KEY_RIGHT_BRACKET))) {
                int nEnt = (int)allEntries.size();
                int curS = (selectedIdx >= 0) ? selectedIdx : 0;
                int nextS = IsKeyPressed(KEY_RIGHT_BRACKET) ? (curS + 1) % nEnt : (curS - 1 + nEnt) % nEnt;
                SelectMapStation(allEntries[(size_t)nextS].id, allEntries[(size_t)nextS].isSwap, true);
                selectedIdx = nextS;
            }
        }
    }

    // Cap nhat lai pxPerKm neu vua doi zoom trong frame
    pxPerKm = (fminf(mapRect.width, mapRect.height) / 16.0f) * mapZoom;

    UI::BeginClip(Rectangle{ mapRect.x + 1, mapRect.y + 1, mapRect.width - 2, mapRect.height - 2 });

    // 1. Ve nen ban do offline TP. Da Nang
    drawDaNangCanvas(mapRect, pxPerKm, geoToScreen);

    // 2. Ve tuyen duong di ngan nhat theo thuat toan Dijkstra (bam sat do thi duong bo)
    if (selectedIdx >= 0 && activeRoute.valid && activeRoute.points.size() >= 2) {
        MyVector<Vector2> pts;
        for (size_t i = 0; i < activeRoute.points.size(); ++i) {
            pts.push_back(geoToScreen(activeRoute.points[i].lat, activeRoute.points[i].lon));
        }

        // Lop vien trang tao do tuong phan
        for (size_t i = 0; i + 1 < pts.size(); ++i) {
            DrawLineEx(pts[i], pts[i + 1], S(8.6f), Color{ 255, 255, 255, 245 });
            DrawCircleV(pts[i], S(4.3f), Color{ 255, 255, 255, 245 });
        }
        // Lop tuyen duong ngan nhat mau xanh duong dam
        for (size_t i = 0; i + 1 < pts.size(); ++i) {
            DrawLineEx(pts[i], pts[i + 1], S(4.8f), PRIMARY);
            DrawCircleV(pts[i], S(2.4f), PRIMARY);
        }
        // Ve cac nut giao lo trung gian tren duong di ngan nhat
        for (size_t i = 1; i + 1 < pts.size(); ++i) {
            DrawCircleV(pts[i], S(5.2f), PRIMARY);
            DrawCircleV(pts[i], S(2.6f), WHITE);
        }

        // Nhan tong quang duong tai doan giua cua lo trinh
        size_t midSeg = (pts.size() - 1) / 2;
        Vector2 mid = {
            (pts[midSeg].x + pts[midSeg + 1].x) * 0.5f,
            (pts[midSeg].y + pts[midSeg + 1].y) * 0.5f
        };
        float totalScreenLen = hypotf(pts[pts.size() - 1].x - pts[0].x, pts[pts.size() - 1].y - pts[0].y);
        if (totalScreenLen > S(60.0f)) {
            string midTxt = fmtDist(activeRoute.distanceKm);
            float mw = Theme::TextWidth(midTxt, S(12.0f), BOLD) + S(14.0f);
            Rectangle mr = { mid.x - mw * 0.5f, mid.y - S(11.0f), mw, S(22.0f) };
            Theme::RoundRect(mr, S(11.0f), SURFACE);
            Theme::RoundRectLines(mr, S(11.0f), 1.4f, PRIMARY);
            Theme::TextCenteredIn(midTxt, mr, S(12.0f), PRIMARY, BOLD);
        }
    }

    // 3. Ve cac ghim (Markers) tram sac & tu doi pin
    auto drawStationMarker = [&](int idx, bool isSel) {
        const MapStationEntry& e = allEntries[(size_t)idx];
        Vector2 pos = geoToScreen(e.lat, e.lon);
        if (pos.x < mapRect.x - 40 || pos.x > mapRect.x + mapRect.width + 40 ||
            pos.y < mapRect.y - 40 || pos.y > mapRect.y + mapRect.height + 40) return;

        float rad = isSel ? S(16.5f) : S(12.5f);
        if (isSel) {
            float pulse = 0.5f + 0.5f * sinf((float)GetTime() * 4.0f);
            DrawCircleV(pos, rad + S(6.5f + 3.5f * pulse), Theme::WithAlpha(e.pinColor, 75));
        }
        DrawCircleV(Vector2{ pos.x, pos.y + S(2.5f) }, rad, Color{ 15, 23, 42, 70 });
        DrawCircleV(pos, rad + S(2.2f), WHITE);
        DrawCircleV(pos, rad, e.pinColor);

        string labelTxt = e.isSwap ? "P" : TextFormat("%d", e.availCount);
        Theme::TextCenteredIn(labelTxt, Rectangle{ pos.x - rad, pos.y - rad, rad * 2.0f, rad * 2.0f },
                              isSel ? S(13.5f) : S(11.5f), WHITE, BOLD);

        if (isSel) {
            string cap = Theme::TextFit(e.name, S(220.0f), S(13.0f), BOLD);
            float tw = Theme::TextWidth(cap, S(13.0f), BOLD);
            Rectangle tagR = { pos.x - (tw + S(16.0f)) * 0.5f, pos.y - rad - S(32.0f), tw + S(16.0f), S(25.0f) };
            Theme::RoundRect(Rectangle{ tagR.x, tagR.y + 2, tagR.width, tagR.height }, S(6.0f), Color{ 15, 23, 42, 65 });
            Theme::RoundRect(tagR, S(6.0f), SURFACE);
            Theme::RoundRectLines(tagR, S(6.0f), 1.5f, e.pinColor);
            Theme::TextCenteredIn(cap, tagR, S(13.0f), TEXT, BOLD);
        }
    };

    for (int i = 0; i < (int)allEntries.size(); ++i) {
        if (i != selectedIdx) drawStationMarker(i, false);
    }
    if (selectedIdx >= 0) drawStationMarker(selectedIdx, true);

    // 4. Ve diem xuat phat cua nguoi dung
    {
        Vector2 uPos = geoToScreen(userLocation.lat, userLocation.lon);
        float pulse = 0.5f + 0.5f * sinf((float)GetTime() * 3.0f);
        DrawCircleV(uPos, S(15.0f + 7.0f * pulse), Theme::WithAlpha(PRIMARY, (unsigned char)(85 - 45 * pulse)));
        DrawCircleV(uPos, S(9.5f), WHITE);
        DrawCircleV(uPos, S(6.5f), PRIMARY);

        string uTag = "Bạn ở đây";
        float utw = Theme::TextWidth(uTag, S(12.0f), BOLD);
        Rectangle ur = { uPos.x - (utw + S(14.0f)) * 0.5f, uPos.y + S(12.0f), utw + S(14.0f), S(21.0f) };
        Theme::RoundRect(ur, S(10.5f), SIDEBAR);
        Theme::TextCenteredIn(uTag, ur, S(12.0f), WHITE, BOLD);
    }

    // 5. Ve Tam Ngam (Crosshair) khi dang dat vi tri bang ban phim
    if (mapPickLocationMode) {
        float cx = mapRect.x + mapRect.width * 0.5f;
        float cy = mapRect.y + mapRect.height * 0.5f;
        float arm = S(18.0f), cGap = S(6.0f);

        DrawCircleLines((int)cx, (int)cy, S(13.0f), DANGER);
        DrawLineEx(Vector2{ cx - arm, cy }, Vector2{ cx - cGap, cy }, S(2.4f), DANGER);
        DrawLineEx(Vector2{ cx + cGap, cy }, Vector2{ cx + arm, cy }, S(2.4f), DANGER);
        DrawLineEx(Vector2{ cx, cy - arm }, Vector2{ cx, cy - cGap }, S(2.4f), DANGER);
        DrawLineEx(Vector2{ cx, cy + cGap }, Vector2{ cx, cy + arm }, S(2.4f), DANGER);
        DrawCircleV(Vector2{ cx, cy }, S(3.2f), DANGER);

        string gpsTag = TextFormat("%.4f, %.4f", mapCenterLat, mapCenterLon);
        float gw = Theme::TextWidth(gpsTag, S(12.0f), BOLD) + S(14.0f);
        Rectangle gr = { cx - gw * 0.5f, cy + S(22.0f), gw, S(22.0f) };
        Theme::RoundRect(gr, S(6.0f), Color{ 15, 23, 42, 225 });
        Theme::TextCenteredIn(gpsTag, gr, S(12.0f), WHITE, BOLD);
    }

    // 6. Banner thong tin khoang cach / che do dat diem
    if (mapPickLocationMode) {
        Rectangle pickBanner = { mapRect.x + S(12.0f), mapRect.y + S(12.0f), mapRect.width - S(24.0f), S(38.0f) };
        Theme::RoundRect(pickBanner, S(10.0f), PRIMARY);
        Theme::TextCenteredIn("Dùng ↑↓←→ / WASD di chuyển tâm ngắm • +/- Zoom • Enter: Đặt vị trí • Esc: Hủy",
                              pickBanner, S(13.5f), WHITE, BOLD);
    } else if (activeRoute.valid) {
        string infoText = "Đường đi ngắn nhất: " + activeRoute.summary;
        float barW = fminf(mapRect.width - S(24.0f), Theme::TextWidth(infoText, S(14.0f), BOLD) + S(32.0f));
        Rectangle rBar = { mapRect.x + S(12.0f), mapRect.y + S(12.0f), barW, S(38.0f) };
        Theme::Shadow(rBar, S(10.0f), 1.0f);
        Theme::RoundRect(rBar, S(10.0f), Color{ 255, 255, 255, 245 });
        Theme::RoundRectLines(rBar, S(10.0f), 1.3f, PRIMARY);
        Theme::Text(Theme::TextFit(infoText, barW - S(24.0f), S(14.0f), BOLD),
                    rBar.x + S(14.0f), rBar.y + S(10.0f), S(14.0f), PRIMARY, BOLD);
    }

    // 7. Chu thich mau goc duoi trai
    {
        float legW = isAdmin ? S(282.0f) : S(205.0f);
        if (legW < mapRect.width - S(200.0f)) {
            Rectangle legBox = { mapRect.x + S(12.0f), mapRect.y + mapRect.height - S(34.0f), legW, S(24.0f) };
            Theme::RoundRect(legBox, S(6.0f), Color{ 255, 255, 255, 230 });
            Theme::RoundRectLines(legBox, S(6.0f), 1.0f, BORDER_SOFT);
            float lx = legBox.x + S(10.0f), ly = legBox.y + S(4.0f);
            lx += UI::LegendDot(lx, ly, SUCCESS, "Trống", 12.5f);
            lx += UI::LegendDot(lx, ly, DANGER, "Bận", 12.5f);
            if (isAdmin) lx += UI::LegendDot(lx, ly, WARNING, "Bảo trì", 12.5f);
            UI::LegendDot(lx, ly, VIOLET_ACCENT, "Đổi pin", 12.5f);
        }
    }

    // 8. Nut Zoom (+ / -) & nhan ban do goc duoi phai
    {
        float zx = mapRect.x + mapRect.width - S(48.0f);
        float zy = mapRect.y + mapRect.height - S(112.0f);
        if (UI::Button(Rectangle{ zx, zy, S(36.0f), S(34.0f) }, "+", UI::BTN_SECONDARY, mapZoom >= 3.5f, S(19.0f))) {
            mapZoom = fminf(3.5f, mapZoom * 1.25f);
        }
        Rectangle zLbl = { zx, zy + S(36.0f), S(36.0f), S(22.0f) };
        Theme::RoundRect(zLbl, S(6.0f), Color{ 255, 255, 255, 235 });
        Theme::TextCenteredIn(TextFormat("%.1fx", mapZoom), zLbl, S(11.0f), TEXT_SECONDARY, BOLD);
        if (UI::Button(Rectangle{ zx, zy + S(60.0f), S(36.0f), S(34.0f) }, "-", UI::BTN_SECONDARY, mapZoom <= 0.75f, S(19.0f))) {
            mapZoom = fmaxf(0.75f, mapZoom / 1.25f);
        }

        string attr = "Bản đồ Đà Nẵng (Offline • Dijkstra)";
        float aw = Theme::TextWidth(attr, S(11.0f), REGULAR);
        Rectangle ar = { zx - aw - S(18.0f), mapRect.y + mapRect.height - S(28.0f), aw + S(12.0f), S(18.0f) };
        Theme::RoundRect(ar, S(4.0f), Color{ 255, 255, 255, 225 });
        Theme::TextCenteredIn(attr, ar, S(11.0f), TEXT_SECONDARY, REGULAR);
    }

    UI::EndClip();

    // =================================================================
    // PHAN PHAI: DANH SACH TRAM GAN NHAT + CARD CHI TIET
    // =================================================================
    UI::Card(listPanel, RADIUS_LG, SURFACE, true);
    float px = listPanel.x + S(14.0f);
    float pw = listPanel.width - S(28.0f);
    float py = listPanel.y + S(14.0f);

    Theme::Text("Trạm sạc tại Đà Nẵng", px, py, S(17.5f), TEXT, BOLD);
    Theme::TextRightAligned(TextFormat("%d điểm", (int)allEntries.size()), px + pw, py + S(2.0f), S(14.0f), PRIMARY, BOLD);
    py += S(24.0f);

    Theme::Text(Theme::TextFit("Xuất phát: " + userLocation.label, pw, S(13.0f), REGULAR),
                px, py, S(13.0f), TEXT_SECONDARY, REGULAR);
    py += S(22.0f);

    UI::TextBox(Rectangle{ px, py, pw, S(36.0f) }, mapSearch, sizeof(mapSearch),
                "Tìm trạm theo tên, địa chỉ...", UI::TB_NONE, false, false, S(14.0f));
    py += S(44.0f);

    // Loc theo tu khoa tim kiem tieng Viet khong dau
    string kw(mapSearch);
    MyVector<int> filteredIdx;
    for (int i = 0; i < (int)allEntries.size(); ++i) {
        const MapStationEntry& e = allEntries[(size_t)i];
        if (!kw.empty() &&
            !Algorithm::containsText(e.name, kw) &&
            !Algorithm::containsText(e.address, kw) &&
            !Algorithm::containsText(e.id, kw)) {
            continue;
        }
        filteredIdx.push_back(i);
    }

    float detailH = (selectedIdx >= 0) ? S(186.0f) : 0.0f;
    float listAreaH = (listPanel.y + listPanel.height - S(12.0f)) - py - (detailH > 0.0f ? (detailH + S(10.0f)) : 0.0f);
    if (listAreaH < S(120.0f)) listAreaH = S(120.0f);

    Rectangle scrollView = { px, py, pw, listAreaH };
    float itemH = S(62.0f), itemGap = S(7.0f);
    UI::ScrollArea(scrollView, (float)filteredIdx.size() * (itemH + itemGap) + S(6.0f), scrollMapList);

    UI::BeginClip(Rectangle{ scrollView.x, scrollView.y, scrollView.width - S(10.0f), scrollView.height });
    float itemW = scrollView.width - S(12.0f);

    if (filteredIdx.empty()) {
        Theme::TextCenteredIn("Không có trạm phù hợp.", Rectangle{ scrollView.x, scrollView.y, itemW, S(80.0f) },
                              S(14.5f), TEXT_MUTED, BOLD);
    } else {
        for (int k = 0; k < (int)filteredIdx.size(); ++k) {
            float iy = scrollView.y + k * (itemH + itemGap) - scrollMapList;
            if (iy + itemH < scrollView.y - itemH * 1.5f || iy > scrollView.y + scrollView.height + itemH * 1.5f) continue;

            int idx = filteredIdx[(size_t)k];
            const MapStationEntry& e = allEntries[(size_t)idx];
            bool isSel = (idx == selectedIdx);

            Rectangle card = { scrollView.x, iy, itemW, itemH };
            bool cardFocused = UI::IsItemFocused(card, "item");
            Theme::RoundRect(card, S(9.0f), isSel ? PRIMARY_SOFT : (cardFocused ? SURFACE_ALT : SURFACE));
            Theme::RoundRectLines(card, S(9.0f), isSel ? 1.8f : 1.0f, isSel ? PRIMARY : BORDER);
            Theme::RoundRect(Rectangle{ card.x, card.y + S(2.0f), S(4.5f), card.height - S(4.0f) }, S(2.5f), e.pinColor);

            string distStr = fmtDist(e.distKm);
            float distW = Theme::TextWidth(distStr, S(13.0f), BOLD);
            Theme::Text(Theme::TextFit(e.name, itemW - distW - S(26.0f), S(14.0f), BOLD),
                        card.x + S(12.0f), card.y + S(8.0f), S(14.0f), TEXT, BOLD);
            Theme::TextRightAligned(distStr, card.x + itemW - S(8.0f), card.y + S(8.0f), S(13.0f), PRIMARY, BOLD);

            Theme::Text(Theme::TextFit(e.address, itemW - S(22.0f), S(12.0f), REGULAR),
                        card.x + S(12.0f), card.y + S(27.0f), S(12.0f), TEXT_SECONDARY, REGULAR);
            Theme::Text(e.statusSummary, card.x + S(12.0f), card.y + S(43.0f), S(12.0f), e.pinColor, BOLD);

            if (UI::Clicked(card)) {
                SelectMapStation(e.id, e.isSwap, true);
            }
        }
    }
    UI::EndClip();

    // --- Card chi tiet & hanh dong cho tram dang chon ---
    if (selectedIdx >= 0) {
        const MapStationEntry& sel = allEntries[(size_t)selectedIdx];
        Rectangle dCard = { px, listPanel.y + listPanel.height - detailH - S(12.0f), pw, detailH };
        Theme::RoundRect(dCard, S(12.0f), SURFACE_ALT);
        Theme::RoundRectLines(dCard, S(12.0f), 1.4f, PRIMARY);

        float dx = dCard.x + S(12.0f), dw = dCard.width - S(24.0f), dy = dCard.y + S(10.0f);

        float b1 = UI::Badge(dx, dy, sel.isSwap ? "Tủ đổi pin" : ("Trạm " + sel.id),
                             sel.isSwap ? VIOLET_ACCENT : PRIMARY,
                             sel.isSwap ? VIOLET_SOFT : PRIMARY_SOFT, S(12.0f));
        string availTag = sel.isSwap
            ? TextFormat("%d/%d pin", sel.availCount, sel.totalCount)
            : TextFormat("%d/%d trống", sel.availCount, sel.totalCount);
        UI::Badge(dx + b1, dy, availTag, sel.pinColor, sel.availCount > 0 ? SUCCESS_SOFT : DANGER_SOFT, S(12.0f));
        Theme::TextRightAligned(fmtDist(activeRoute.valid ? activeRoute.distanceKm : sel.distKm),
                                dx + dw, dy + S(3.0f), S(14.0f), PRIMARY, BOLD);
        dy += S(28.0f);

        Theme::Text(Theme::TextFit(sel.name, dw, S(15.0f), BOLD), dx, dy, S(15.0f), TEXT, BOLD);
        dy += S(21.0f);
        Theme::Text(Theme::TextFit(sel.address, dw, S(12.5f), REGULAR), dx, dy, S(12.5f), TEXT_SECONDARY, REGULAR);
        dy += S(20.0f);

        string routeLine = activeRoute.valid
            ? activeRoute.summary
            : TextFormat("Tọa độ: %.4f, %.4f", sel.lat, sel.lon);
        Theme::Text(Theme::TextFit(routeLine, dw, S(13.0f), BOLD), dx, dy, S(13.0f), SUCCESS, BOLD);
        dy += S(19.0f);
        if (activeRoute.valid && !activeRoute.pathNames.empty()) {
            Theme::Text(Theme::TextFit("Tuyến: " + activeRoute.pathNames, dw, S(12.0f), REGULAR),
                        dx, dy, S(12.0f), PRIMARY, REGULAR);
        }

        float actY = dCard.y + dCard.height - S(46.0f);

        if (isAdmin) {
            if (UI::Button(Rectangle{ dx, actY, dw, S(36.0f) }, "Quản lý trạm & cổng sạc", UI::BTN_PRIMARY, false, S(14.0f))) {
                UI::ResetFocus();
                currentState = STATE_ADMIN_STATIONS;
            }
        } else {
            Customer* cust = (Customer*)um.getLoggedInUser();
            if (!sel.isSwap) {
                ChargingStation* stObj = sm.getStationById(sel.id);
                string freePortId = "";
                if (stObj) {
                    for (const auto& p : stObj->getPorts()) {
                        if (p.getStatus() == AVAILABLE) { freePortId = p.getPortId(); break; }
                    }
                }
                if (UI::Button(Rectangle{ dx, actY, dw, S(36.0f) },
                               freePortId.empty() ? "Hiện đã hết cổng trống" : ("Bắt đầu sạc ngay (" + freePortId + ")"),
                               UI::BTN_SUCCESS, freePortId.empty(), S(14.0f))) {
                    if (cust && !freePortId.empty()) {
                        if (cust->getBatteryPercent() >= 99.9f) {
                            toast.Show("Pin xe của bạn đã đầy 100%!", UI::TOAST_ERROR);
                        } else if (cust->getBalance() < 10000.0f) {
                            toast.Show("Số dư ví tối thiểu 10.000 VND để sạc!", UI::TOAST_ERROR);
                        } else if (sem.startSession(cust->getId(), sel.id, freePortId, sm, um)) {
                            autoSave();
                            UI::ResetFocus();
                            currentState = STATE_CUSTOMER_CHARGING;
                            return;
                        }
                    }
                }
            } else {
                if (UI::Button(Rectangle{ dx, actY, dw, S(36.0f) }, "Đổi pin ngay tại tủ này",
                               UI::BTN_ACCENT, sel.availCount <= 0, S(14.0f))) {
                    if (cust) {
                        string swapMsg;
                        float swKWh = 0.0f, swCost = 0.0f;
                        if (sem.swapBattery(cust->getId(), sel.id, sm, um, swapMsg, swKWh, swCost)) {
                            Invoice* lastInv = sem.getLastInvoice(cust->getId());
                            receiptInvoiceId = lastInv ? lastInv->getInvoiceId() : "INV_SWAP";
                            receiptStationName = sel.name;
                            receiptPortId = "Tủ đổi pin (" + sel.id + ")";
                            receiptKWh = swKWh;
                            receiptCost = swCost;
                            receiptRemainingBal = cust->getBalance();
                            receiptFinalBatPct = cust->getBatteryPercent();
                            receiptStopReason = swapMsg;
                            autoSave();
                            toast.Show("Đổi pin xe máy điện thành công!", UI::TOAST_SUCCESS);
                            UI::ResetFocus();
                            currentState = STATE_CUSTOMER_RECEIPT;
                            return;
                        } else {
                            toast.Show(swapMsg, UI::TOAST_ERROR);
                        }
                    }
                }
            }
        }
    }
}
