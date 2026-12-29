#include "UIMap.h"
#include <algorithm>
#include <cmath>
#include <cstring>

using namespace std;
using namespace Theme;
using namespace UIHelpers;

// =====================================================================
// MODULE BẢN ĐỒ OFFLINE TP. ĐÀ NẴNG (ĐỒ THỊ ĐƯỜNG BỘ & DIJKSTRA)
// - OOP6 Đa hình StationBase: xử lý chung ChargingStation & SwapStation
// - CTDL & GT: MergeSort theo quãng đường Dijkstra + Greedy chọn trạm gần nhất
// - Điều khiển 100% bàn phím (WASD, +/-, [/], P, N, T)
// =====================================================================

namespace {

    // 1 độ vĩ độ ~ 111.32 km, 1 độ kinh độ tại vĩ độ Đà Nẵng (~16.05N) ~ 106.98 km
    const double KM_PER_LAT = 111.32;
    const double KM_PER_LON = 106.98;

    /**
     * @brief Chức năng: Vẽ tam giác đảm bảo đúng chiều ngược kim đồng hồ (CCW) trong hệ tọa độ Raylib.
     *        Nhiệm vụ: Tránh bị loại mặt (back-face culling) khi tô vùng biển và vịnh Đà Nẵng.
     */
    void drawSafeTriangle(Vector2 a, Vector2 b, Vector2 c, Color col) {
        float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
        if (cross > 0.0f) {
            Vector2 tmp = b;
            b = c;
            c = tmp;
        }
        DrawTriangle(a, b, c, col);
    }

    /**
     * @brief Chức năng: Vẽ tứ giác tô đặc bằng cách chia thành 2 tam giác an toàn.
     *        Nhiệm vụ: Phục vụ tô mảng Biển Đông và Vịnh Đà Nẵng dọc theo đường bờ biển.
     */
    void drawSafeQuad(Vector2 a, Vector2 b, Vector2 c, Vector2 d, Color col) {
        drawSafeTriangle(a, b, c, col);
        drawSafeTriangle(a, c, d, col);
    }

    /**
     * @brief Chức năng: Vẽ toàn bộ lớp nền bản đồ offline TP. Đà Nẵng.
     *        Nhiệm vụ: Kết xuất lưới tọa độ, Biển Đông, Vịnh Đà Nẵng, Sông Hàn, Sông Cẩm Lệ,
     *        mạng lưới 43 đoạn đường chính, 5 cây cầu nổi bật và nhãn các quận trung tâm.
     */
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

        // Biển Đông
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

        // Vịnh Đà Nẵng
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

        // Sông Hàn & Sông Cẩm Lệ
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

        // Mạng lưới đường bộ & 5 cây cầu từ MapService
        float roadOuter = fmaxf(4.6f, pxPerKm * 0.24f);
        float roadInner = fmaxf(2.6f, roadOuter - 2.0f);
        float bridgeW   = fmaxf(4.2f, roadInner + 1.4f);
        int edgeCount   = MapService::getRoadEdgeCount();
        int nodeCount   = MapService::getRoadNodeCount();

        for (int i = 0; i < edgeCount; ++i) {
            RoadEdge e = MapService::getRoadEdge(i);
            if (e.isBridge) continue;
            RoadNode a = MapService::getRoadNode(e.u);
            RoadNode b = MapService::getRoadNode(e.v);
            DrawLineEx(geoToScreen(a.lat, a.lon), geoToScreen(b.lat, b.lon), roadOuter, ROAD_BORDER);
        }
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
        for (int i = 0; i < edgeCount; ++i) {
            RoadEdge e = MapService::getRoadEdge(i);
            if (!e.isBridge) continue;
            RoadNode a = MapService::getRoadNode(e.u);
            RoadNode b = MapService::getRoadNode(e.v);
            DrawLineEx(geoToScreen(a.lat, a.lon), geoToScreen(b.lat, b.lon), bridgeW, BRIDGE_COL);
        }
        for (int i = 0; i < nodeCount; ++i) {
            RoadNode nd = MapService::getRoadNode(i);
            DrawCircleV(geoToScreen(nd.lat, nd.lon), S(2.6f), Color{ 148, 163, 184, 150 });
        }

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
// CÀI ĐẶT MÀN HÌNH BẢN ĐỒ QUẢN TRỊ VIÊN (ADMIN MAP SCREEN)
// =====================================================================

/**
 * @brief Chức năng: Khởi tạo màn hình Bản đồ của Quản trị viên.
 *        Nhiệm vụ: Truyền tham chiếu AppUI lên lớp cơ sở AdminScreenBase.
 */
AdminMapScreen::AdminMapScreen(AppUI& a) : AdminScreenBase(a) {}

/**
 * @brief Chức năng: Vẽ màn hình Bản đồ dành cho Quản trị viên.
 *        Nhiệm vụ: Gọi UIMap::DrawAdminMap(app).
 */
void AdminMapScreen::draw() {
    UIMap::DrawAdminMap(app);
}

/**
 * @brief Chức năng: Xác nhận màn hình Bản đồ Admin dùng phím điều khiển bản đồ.
 *        Nhiệm vụ: Trả về true để kích hoạt tâm ngắm và phím tắt bản đồ.
 */
bool AdminMapScreen::usesMapKeyboard() const {
    return true;
}

/**
 * @brief Chức năng: Cung cấp chuỗi hướng dẫn phím tắt động cho màn hình Bản đồ Admin.
 *        Nhiệm vụ: Thay đổi hướng dẫn tùy theo chế độ xem bản đồ, đặt vị trí người dùng hay đặt vị trí trạm.
 */
string AdminMapScreen::getHelpText() const {
    if (app.mapPickMode == MAP_PICK_USER_LOC) {
        return "↑↓←→ / WASD: Di chuyển tâm ngắm  •  +/-: Zoom  •  Enter / Space: Đặt vị trí xuất phát  •  Esc: Hủy";
    }
    if (app.mapPickMode != MAP_PICK_NONE) {
        return "↑↓←→ / WASD: Di chuyển tâm ngắm chọn vị trí trạm  •  +/-: Zoom  •  Enter / Space: Chọn vị trí này  •  Esc: Hủy";
    }
    return "WASD: Di chuyển bản đồ  •  +/-: Zoom  •  [/]: Đổi trạm  •  P: Đặt vị trí  •  N: Gần nhất  •  T: Thêm trạm";
}

// =====================================================================
// CÀI ĐẶT CÁC PHƯƠNG THỨC CỦA UI MAP
// =====================================================================

/**
 * @brief Chức năng: Gom toàn bộ trạm sạc & tủ đổi pin tại Đà Nẵng và sắp xếp tăng dần theo độ dài đường đi Dijkstra.
 *        Nhiệm vụ: Chạy Dijkstra 1 lần từ vị trí xuất phát, thu thập đa hình StationBase và gọi MergeSort O(n log n).
 */
void UIMap::BuildSortedMapEntries(AppUI& app, MyVector<MapStationEntry>& outEntries) {
    outEntries.clear();

    int startNode = MapService::findNearestRoadNode(app.userLocation.lat, app.userLocation.lon);
    RoadNode sn = MapService::getRoadNode(startNode);
    double snapStartKm = MapService::haversineKm(app.userLocation.lat, app.userLocation.lon, sn.lat, sn.lon);
    MyVector<double> distFromStart;
    MyVector<int> parent;
    MapService::runDijkstra(startNode, distFromStart, parent);

    auto appendStation = [&](const StationBase& st) {
        if (!st.hasCoordinates() || !MapService::isInDaNang(st.getLatitude(), st.getLongitude())) return;
        MapStationEntry e;
        e.id = st.getStationId();
        e.name = st.getName();
        e.address = st.getAddress();
        e.lat = st.getLatitude();
        e.lon = st.getLongitude();

        double directKm = MapService::haversineKm(app.userLocation.lat, app.userLocation.lon, e.lat, e.lon);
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

    const MyVector<ChargingStation>& stations = app.sm.getStations();
    for (size_t i = 0; i < stations.size(); ++i) appendStation(stations[i]);
    const MyVector<SwapStation>& swaps = app.sm.getSwapStations();
    for (size_t i = 0; i < swaps.size(); ++i) appendStation(swaps[i]);

    outEntries.sort([](const MapStationEntry& a, const MapStationEntry& b) {
        return a.distKm < b.distKm;
    });
}

/**
 * @brief Chức năng: Căn giữa khung nhìn bản đồ và tính mức zoom phù hợp bao trọn hai tọa độ.
 *        Nhiệm vụ: Đặt tâm bản đồ tại trung điểm và kẹp hệ số mapZoom trong [0.85, 2.6].
 */
void UIMap::FitMapToPoints(AppUI& app, double lat1, double lon1, double lat2, double lon2) {
    app.mapCenterLat = (lat1 + lat2) * 0.5;
    app.mapCenterLon = (lon1 + lon2) * 0.5;
    double spanLatKm = fabs(lat2 - lat1) * KM_PER_LAT;
    double spanLonKm = fabs(lon2 - lon1) * KM_PER_LON;
    double spanKm = fmax(spanLatKm, spanLonKm);
    if (spanKm < 1.0) {
        app.mapZoom = 2.2f;
    } else {
        float targetZoom = (float)(11.5 / spanKm);
        app.mapZoom = fmaxf(0.85f, fminf(2.6f, targetZoom));
    }
}

/**
 * @brief Chức năng: Chọn một trạm trên bản đồ và tính lộ trình đường bộ ngắn nhất tới trạm đó.
 *        Nhiệm vụ: Lưu ID/loại trạm đang chọn, căn khung bản đồ (nếu yêu cầu) và gọi MapService::findShortestPath.
 */
void UIMap::SelectMapStation(AppUI& app, const string& stationId, bool isSwap, bool centerOnMap) {
    app.selectedMapStationId = stationId;
    app.selectedMapIsSwap = isSwap;

    const StationBase* target = isSwap
        ? (const StationBase*)app.sm.getSwapStationById(stationId)
        : (const StationBase*)app.sm.getStationById(stationId);

    if (target && target->hasCoordinates()) {
        if (centerOnMap) {
            FitMapToPoints(app, app.userLocation.lat, app.userLocation.lon, target->getLatitude(), target->getLongitude());
        }
        app.activeRoute = MapService::findShortestPath(app.userLocation.lat, app.userLocation.lon,
                                                       target->getLatitude(), target->getLongitude());
    } else {
        app.activeRoute = RouteResult();
    }
}

/**
 * @brief Chức năng: Tìm và chọn nhanh trạm sạc gần nhất theo giải thuật Tham lam (Greedy).
 *        Nhiệm vụ: Lấy phần tử hợp lệ đầu tiên từ danh sách đã sắp xếp tăng dần theo Dijkstra và vẽ chỉ đường.
 */
void UIMap::FocusNearestStation(AppUI& app, bool requireAvailable) {
    MyVector<MapStationEntry> entries;
    BuildSortedMapEntries(app, entries);

    string bestId = "";
    for (size_t i = 0; i < entries.size(); ++i) {
        if (entries[i].isSwap) continue;
        if (requireAvailable && entries[i].availCount <= 0) continue;
        bestId = entries[i].id;
        break;
    }
    if (bestId.empty() && !app.sm.getStations().empty()) {
        bestId = app.sm.getStations()[0].getStationId();
    }

    if (!bestId.empty()) {
        SelectMapStation(app, bestId, false, true);
        app.toast.Show("Đã chọn trạm sạc gần nhất từ " + app.userLocation.label, UI::TOAST_INFO);
    } else {
        app.toast.Show("Chưa có trạm sạc nào trong hệ thống!", UI::TOAST_ERROR);
    }
}

/**
 * @brief Chức năng: Vẽ màn hình Bản đồ trạm sạc Đà Nẵng dành cho Quản trị viên.
 *        Nhiệm vụ: Kết hợp Sidebar Admin, Header và bảng bản đồ tương tác với quyền quản trị.
 */
void UIMap::DrawAdminMap(AppUI& app) {
    UIAdmin::DrawSidebar(app);
    UIAdmin::DrawHeader(app, "Bản đồ trạm sạc Đà Nẵng", "");

    float startX = S(SIDEBAR_W) + S(24.0f);
    float contentW = (float)GetScreenWidth() - startX - S(24.0f);
    float topY = S(HEADER_H) + S(16.0f);
    float contentH = (float)GetScreenHeight() - UI::HelpBarHeight() - topY - S(12.0f);

    DrawStationMapPanel(app, Rectangle{ startX, topY, contentW, contentH }, true);
}

/**
 * @brief Chức năng: Vẽ và xử lý toàn bộ bảng điều khiển Bản đồ tương tác dùng chung cho Admin và Khách hàng.
 *        Nhiệm vụ: Điều khiển di chuyển/zoom/tâm ngắm bằng bàn phím, vẽ nền bản đồ Đà Nẵng, lộ trình Dijkstra,
 *        các ghim trạm, danh sách tìm kiếm bên phải và thẻ chi tiết trạm kèm hành động tức thì.
 */
void UIMap::DrawStationMapPanel(AppUI& app, Rectangle area, bool isAdmin) {
    bool wasPickMode = (app.mapPickMode != MAP_PICK_NONE);
    auto fmtDist = [](double km) -> string {
        if (km < 1.0) return TextFormat("%d m", (int)llround(km * 1000.0));
        if (km < 10.0) return TextFormat("%.2f km", km);
        return TextFormat("%.1f km", km);
    };

    auto startMapQuickAdd = [&]() {
        memset(app.newStationName, 0, sizeof(app.newStationName));
        memset(app.newStationAddress, 0, sizeof(app.newStationAddress));
        strcpy(app.swapStationSlots, "10");
        strcpy(app.swapStationFee, "25000");
        app.errStationName = app.errStationAddress = app.errStationLocation = "";
        app.errSwapSlots = app.errSwapFee = "";
        app.newStationHasCoords = false;
        app.mapAddIsSwap = false;
        app.BeginPickStationLocation(MAP_PICK_ADD_STATION, false, false);
        app.toast.Show("Di chuyển tâm ngắm chọn vị trí đặt trạm mới rồi nhấn Enter!", UI::TOAST_INFO);
    };

    float gap = S(16.0f);
    float sidePanelW = fminf(S(348.0f), area.width * 0.30f);
    if (sidePanelW < S(290.0f)) sidePanelW = S(290.0f);
    float mapW = area.width - sidePanelW - gap;

    float toolH = S(40.0f);
    float toolGap = S(10.0f);
    Rectangle mapRect = { area.x, area.y + toolH + toolGap, mapW, area.height - toolH - toolGap };
    Rectangle listPanel = { area.x + mapW + gap, area.y, sidePanelW, area.height };

    // --- Thanh công cụ bản đồ ---
    {
        float bGap = S(8.0f);
        int nBtns = isAdmin ? 3 : 2;
        float btnEach = isAdmin
            ? floorf((mapW - (float)(nBtns - 1) * bGap) / (float)nBtns)
            : fminf(S(210.0f), floorf((mapW - bGap) / 2.0f));
        float cx = area.x;
        bool isPickingUser = (app.mapPickMode == MAP_PICK_USER_LOC);
        bool isPickingStation = (app.mapPickMode != MAP_PICK_NONE && app.mapPickMode != MAP_PICK_USER_LOC);

        if (UI::Button(Rectangle{ cx, area.y, btnEach, toolH },
                       isPickingUser ? "Đang đặt vị trí (Esc)" : "Đặt vị trí (P)",
                       isPickingUser ? UI::BTN_WARNING : UI::BTN_SECONDARY, false, S(13.5f))) {
            app.mapPickMode = MAP_PICK_USER_LOC;
            UI::SetArrowNavEnabled(false);
            UI::ConsumeActivation();
        }
        cx += btnEach + bGap;

        if (UI::Button(Rectangle{ cx, area.y, btnEach, toolH }, "Trạm gần nhất (N)",
                       isAdmin ? UI::BTN_SECONDARY : UI::BTN_PRIMARY, false, S(13.5f))) {
            FocusNearestStation(app, true);
        }
        cx += btnEach + bGap;

        if (isAdmin) {
            float lastW = (area.x + mapW) - cx;
            if (UI::Button(Rectangle{ cx, area.y, lastW, toolH },
                           isPickingStation ? "Đang đặt trạm (Esc)" : "+ Thêm trạm (T)",
                           isPickingStation ? UI::BTN_WARNING : UI::BTN_PRIMARY, false, S(13.5f))) {
                startMapQuickAdd();
            }
        }
    }

    // --- Thu thập & sắp xếp danh sách trạm ---
    MyVector<MapStationEntry> allEntries;
    BuildSortedMapEntries(app, allEntries);

    int selectedIdx = -1;
    for (int i = 0; i < (int)allEntries.size(); ++i) {
        if (allEntries[(size_t)i].id == app.selectedMapStationId && allEntries[(size_t)i].isSwap == app.selectedMapIsSwap) {
            selectedIdx = i;
            break;
        }
    }
    if (selectedIdx < 0 && !allEntries.empty()) {
        SelectMapStation(app, allEntries[0].id, allEntries[0].isSwap, false);
        selectedIdx = 0;
    }

    // --- Khung bản đồ bên trái ---
    UI::Card(mapRect, RADIUS_LG, Color{ 235, 241, 248, 255 }, true);

    float pxPerKm = (fminf(mapRect.width, mapRect.height) / 16.0f) * app.mapZoom;
    auto geoToScreen = [&](double lat, double lon) -> Vector2 {
        float dx = (float)((lon - app.mapCenterLon) * KM_PER_LON * pxPerKm);
        float dy = (float)((app.mapCenterLat - lat) * KM_PER_LAT * pxPerKm);
        return Vector2{ mapRect.x + mapRect.width * 0.5f + dx,
                        mapRect.y + mapRect.height * 0.5f + dy };
    };

    // --- Điều khiển bản đồ bằng bàn phím ---
    bool isPicking = (app.mapPickMode != MAP_PICK_NONE);
    bool canUseMapKeys = isPicking || (UI::InputEnabled() && !UI::IsAnyTextBoxFocused());
    if (canUseMapKeys) {
        float panPx = 380.0f * GetFrameTime();
        double panX = 0.0, panY = 0.0;
        if (IsKeyDown(KEY_W) || (isPicking && IsKeyDown(KEY_UP)))    panY -= panPx;
        if (IsKeyDown(KEY_S) || (isPicking && IsKeyDown(KEY_DOWN)))  panY += panPx;
        if (IsKeyDown(KEY_A) || (isPicking && IsKeyDown(KEY_LEFT)))  panX -= panPx;
        if (IsKeyDown(KEY_D) || (isPicking && IsKeyDown(KEY_RIGHT))) panX += panPx;

        if (panX != 0.0 || panY != 0.0) {
            app.mapCenterLon += panX / (KM_PER_LON * pxPerKm);
            app.mapCenterLat -= panY / (KM_PER_LAT * pxPerKm);
            app.mapCenterLat = fmax(15.965, fmin(16.140, app.mapCenterLat));
            app.mapCenterLon = fmax(108.110, fmin(108.285, app.mapCenterLon));
        }

        if (IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD)) {
            app.mapZoom = fminf(3.5f, app.mapZoom * 1.25f);
        }
        if (IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT)) {
            app.mapZoom = fmaxf(0.75f, app.mapZoom / 1.25f);
        }

        if (isPicking) {
            if (IsKeyPressed(KEY_ESCAPE)) {
                MapPickMode prevMode = app.mapPickMode;
                app.mapPickMode = MAP_PICK_NONE;
                UI::SetArrowNavEnabled(true);
                UI::ConsumeActivation();
                while (GetKeyPressed() != 0) {}
                while (GetCharPressed() != 0) {}

                if (prevMode == MAP_PICK_ADD_STATION && !app.mapPickReturnToStations && app.mapPickOpenedFromForm) {
                    app.showMapAddStationModal = true;
                    UI::ResetFocus();
                    UI::FocusTextBox(app.newStationName);
                } else if (prevMode != MAP_PICK_USER_LOC && app.mapPickReturnToStations) {
                    app.currentState = STATE_ADMIN_STATIONS;
                    if (app.mapPickOpenedFromForm) {
                        if (prevMode == MAP_PICK_ADD_STATION) { app.showAddStationForm = true; UI::FocusTextBox(app.newStationName); }
                        else if (prevMode == MAP_PICK_EDIT_STATION) { app.showEditStationForm = true; UI::FocusTextBox(app.editStationName); }
                        else if (prevMode == MAP_PICK_ADD_SWAP) { app.showAddSwapForm = true; UI::FocusTextBox(app.swapStationName); }
                        else if (prevMode == MAP_PICK_EDIT_SWAP) { app.showEditSwapForm = true; UI::FocusTextBox(app.swapStationName); }
                    } else {
                        app.ClearStationForms();
                        UI::ResetFocus();
                    }
                }
            } else if (wasPickMode && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE))) {
                MapPickMode prevMode = app.mapPickMode;
                app.mapPickMode = MAP_PICK_NONE;
                UI::SetArrowNavEnabled(true);
                UI::ConsumeActivation();
                while (GetKeyPressed() != 0) {}
                while (GetCharPressed() != 0) {}

                RoadNode nearNd = MapService::getRoadNode(MapService::findNearestRoadNode(app.mapCenterLat, app.mapCenterLon));
                if (prevMode == MAP_PICK_USER_LOC) {
                    app.userLocation.lat = app.mapCenterLat;
                    app.userLocation.lon = app.mapCenterLon;
                    app.userLocation.label = TextFormat("Điểm chọn (%.4f, %.4f)", app.mapCenterLat, app.mapCenterLon);
                    app.toast.Show("Đã đặt điểm xuất phát mới trên bản đồ!", UI::TOAST_SUCCESS);
                    if (!app.selectedMapStationId.empty()) {
                        SelectMapStation(app, app.selectedMapStationId, app.selectedMapIsSwap, false);
                    }
                } else if (prevMode == MAP_PICK_ADD_STATION) {
                    app.newStationLat = app.mapCenterLat;
                    app.newStationLon = app.mapCenterLon;
                    app.newStationHasCoords = true;
                    app.errStationLocation = "";
                    if (strlen(app.newStationAddress) == 0 || strncmp(app.newStationAddress, "Khu vực ", strlen("Khu vực ")) == 0) {
                        snprintf(app.newStationAddress, sizeof(app.newStationAddress), "Khu vực %s, TP. Đà Nẵng", nearNd.name);
                    }
                    if (app.mapPickReturnToStations) {
                        app.currentState = STATE_ADMIN_STATIONS;
                        app.showAddStationForm = true;
                        UI::ResetFocus();
                        UI::FocusTextBox(strlen(app.newStationName) == 0 ? app.newStationName : app.newStationAddress);
                        app.toast.Show("Đã đặt vị trí trạm sạc! Nhập tên trạm và nhấn Xác nhận thêm.", UI::TOAST_SUCCESS);
                    } else {
                        app.showMapAddStationModal = true;
                        UI::ResetFocus();
                        UI::FocusTextBox(strlen(app.newStationName) == 0 ? app.newStationName : app.newStationAddress);
                        app.toast.Show("Đã đặt vị trí! Nhập thông tin để hoàn tất thêm trạm.", UI::TOAST_SUCCESS);
                    }
                } else if (prevMode == MAP_PICK_EDIT_STATION) {
                    app.editStationLat = app.mapCenterLat;
                    app.editStationLon = app.mapCenterLon;
                    app.editStationHasCoords = true;
                    app.errStationLocation = "";
                    app.currentState = STATE_ADMIN_STATIONS;
                    app.showEditStationForm = true;
                    UI::ResetFocus();
                    UI::FocusTextBox(app.editStationName);
                    app.toast.Show("Đã cập nhật vị trí mới cho trạm " + app.editStationId + "! Nhấn Lưu cập nhật.", UI::TOAST_SUCCESS);
                } else if (prevMode == MAP_PICK_ADD_SWAP) {
                    app.swapStationLat = app.mapCenterLat;
                    app.swapStationLon = app.mapCenterLon;
                    app.swapStationHasCoords = true;
                    app.errSwapLocation = "";
                    if (strlen(app.swapStationAddress) == 0 || strncmp(app.swapStationAddress, "Khu vực ", strlen("Khu vực ")) == 0) {
                        snprintf(app.swapStationAddress, sizeof(app.swapStationAddress), "Khu vực %s, TP. Đà Nẵng", nearNd.name);
                    }
                    app.currentState = STATE_ADMIN_STATIONS;
                    app.showAddSwapForm = true;
                    UI::ResetFocus();
                    UI::FocusTextBox(strlen(app.swapStationName) == 0 ? app.swapStationName : app.swapStationAddress);
                    app.toast.Show("Đã đặt vị trí tủ đổi pin! Nhập tên tủ và nhấn Xác nhận thêm.", UI::TOAST_SUCCESS);
                } else if (prevMode == MAP_PICK_EDIT_SWAP) {
                    app.swapStationLat = app.mapCenterLat;
                    app.swapStationLon = app.mapCenterLon;
                    app.swapStationHasCoords = true;
                    app.errSwapLocation = "";
                    app.currentState = STATE_ADMIN_STATIONS;
                    app.showEditSwapForm = true;
                    UI::ResetFocus();
                    UI::FocusTextBox(app.swapStationName);
                    app.toast.Show("Đã cập nhật vị trí mới cho tủ " + app.editSwapStationId + "! Nhấn Lưu cập nhật.", UI::TOAST_SUCCESS);
                }
            }
        } else {
            if (IsKeyPressed(KEY_P)) {
                app.mapPickMode = MAP_PICK_USER_LOC;
                UI::SetArrowNavEnabled(false);
                UI::ConsumeActivation();
            } else if (IsKeyPressed(KEY_N)) {
                FocusNearestStation(app, true);
            } else if (isAdmin && IsKeyPressed(KEY_T)) {
                startMapQuickAdd();
            } else if (!allEntries.empty() && (IsKeyPressed(KEY_LEFT_BRACKET) || IsKeyPressed(KEY_RIGHT_BRACKET))) {
                int nEnt = (int)allEntries.size();
                int curS = (selectedIdx >= 0) ? selectedIdx : 0;
                int nextS = IsKeyPressed(KEY_RIGHT_BRACKET) ? (curS + 1) % nEnt : (curS - 1 + nEnt) % nEnt;
                SelectMapStation(app, allEntries[(size_t)nextS].id, allEntries[(size_t)nextS].isSwap, true);
                selectedIdx = nextS;
            }
        }
    }

    pxPerKm = (fminf(mapRect.width, mapRect.height) / 16.0f) * app.mapZoom;

    UI::BeginClip(Rectangle{ mapRect.x + 1, mapRect.y + 1, mapRect.width - 2, mapRect.height - 2 });

    // 1. Nền bản đồ offline TP. Đà Nẵng
    drawDaNangCanvas(mapRect, pxPerKm, geoToScreen);

    // 2. Tuyến đường ngắn nhất Dijkstra
    if (selectedIdx >= 0 && app.activeRoute.valid && app.activeRoute.points.size() >= 2) {
        MyVector<Vector2> pts;
        for (size_t i = 0; i < app.activeRoute.points.size(); ++i) {
            pts.push_back(geoToScreen(app.activeRoute.points[i].lat, app.activeRoute.points[i].lon));
        }

        for (size_t i = 0; i + 1 < pts.size(); ++i) {
            DrawLineEx(pts[i], pts[i + 1], S(8.6f), Color{ 255, 255, 255, 245 });
            DrawCircleV(pts[i], S(4.3f), Color{ 255, 255, 255, 245 });
        }
        for (size_t i = 0; i + 1 < pts.size(); ++i) {
            DrawLineEx(pts[i], pts[i + 1], S(4.8f), PRIMARY);
            DrawCircleV(pts[i], S(2.4f), PRIMARY);
        }
        for (size_t i = 1; i + 1 < pts.size(); ++i) {
            DrawCircleV(pts[i], S(5.2f), PRIMARY);
            DrawCircleV(pts[i], S(2.6f), WHITE);
        }

        size_t midSeg = (pts.size() - 1) / 2;
        Vector2 mid = {
            (pts[midSeg].x + pts[midSeg + 1].x) * 0.5f,
            (pts[midSeg].y + pts[midSeg + 1].y) * 0.5f
        };
        float totalScreenLen = hypotf(pts[pts.size() - 1].x - pts[0].x, pts[pts.size() - 1].y - pts[0].y);
        if (totalScreenLen > S(60.0f)) {
            string midTxt = fmtDist(app.activeRoute.distanceKm);
            float mw = Theme::TextWidth(midTxt, S(12.0f), BOLD) + S(14.0f);
            Rectangle mr = { mid.x - mw * 0.5f, mid.y - S(11.0f), mw, S(22.0f) };
            Theme::RoundRect(mr, S(11.0f), SURFACE);
            Theme::RoundRectLines(mr, S(11.0f), 1.4f, PRIMARY);
            Theme::TextCenteredIn(midTxt, mr, S(12.0f), PRIMARY, BOLD);
        }
    }

    // 3. Các ghim trạm sạc & tủ đổi pin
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

    // 4. Điểm xuất phát người dùng
    {
        Vector2 uPos = geoToScreen(app.userLocation.lat, app.userLocation.lon);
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

    // 4B. Ghim xem trước khi mở hộp thoại thêm trạm tại vị trí đã đặt
    if (isAdmin && app.showMapAddStationModal && app.newStationHasCoords) {
        Vector2 pPos = geoToScreen(app.newStationLat, app.newStationLon);
        Color pCol = app.mapAddIsSwap ? VIOLET_ACCENT : SUCCESS;
        float pulse = 0.5f + 0.5f * sinf((float)GetTime() * 4.5f);
        DrawCircleV(pPos, S(20.0f + 6.0f * pulse), Theme::WithAlpha(pCol, 85));
        DrawCircleV(pPos, S(16.0f), WHITE);
        DrawCircleV(pPos, S(13.5f), pCol);
        Theme::TextCenteredIn("+", Rectangle{ pPos.x - S(13.5f), pPos.y - S(13.5f), S(27.0f), S(27.0f) }, S(18.0f), WHITE, BOLD);
    }

    // 5. Tâm ngắm chọn vị trí
    if (app.mapPickMode != MAP_PICK_NONE) {
        float cx = mapRect.x + mapRect.width * 0.5f;
        float cy = mapRect.y + mapRect.height * 0.5f;
        float arm = S(18.0f), cGap = S(6.0f);
        bool isUserPick = (app.mapPickMode == MAP_PICK_USER_LOC);
        bool isSwapPick = (app.mapPickMode == MAP_PICK_ADD_SWAP || app.mapPickMode == MAP_PICK_EDIT_SWAP);
        Color crossCol = isUserPick ? DANGER : (isSwapPick ? VIOLET_ACCENT : SUCCESS);

        if (!isUserPick) {
            float pulse = 0.5f + 0.5f * sinf((float)GetTime() * 4.5f);
            DrawCircleV(Vector2{ cx, cy }, S(20.0f + 5.0f * pulse), Theme::WithAlpha(crossCol, 55));
        }
        DrawCircleLines((int)cx, (int)cy, S(14.0f), crossCol);
        DrawLineEx(Vector2{ cx - arm, cy }, Vector2{ cx - cGap, cy }, S(2.4f), crossCol);
        DrawLineEx(Vector2{ cx + cGap, cy }, Vector2{ cx + arm, cy }, S(2.4f), crossCol);
        DrawLineEx(Vector2{ cx, cy - arm }, Vector2{ cx, cy - cGap }, S(2.4f), crossCol);
        DrawLineEx(Vector2{ cx, cy + cGap }, Vector2{ cx, cy + arm }, S(2.4f), crossCol);
        DrawCircleV(Vector2{ cx, cy }, S(3.5f), crossCol);

        RoadNode nearNd = MapService::getRoadNode(MapService::findNearestRoadNode(app.mapCenterLat, app.mapCenterLon));
        string gpsTag = isUserPick
            ? TextFormat("%.4f, %.4f", app.mapCenterLat, app.mapCenterLon)
            : TextFormat("Gần %s • %.4f, %.4f", nearNd.name, app.mapCenterLat, app.mapCenterLon);
        float gw = Theme::TextWidth(gpsTag, S(12.0f), BOLD) + S(16.0f);
        Rectangle gr = { cx - gw * 0.5f, cy + S(24.0f), gw, S(24.0f) };
        Theme::RoundRect(gr, S(6.0f), Color{ 15, 23, 42, 232 });
        Theme::RoundRectLines(gr, S(6.0f), 1.2f, crossCol);
        Theme::TextCenteredIn(gpsTag, gr, S(12.0f), WHITE, BOLD);
    }

    // 6. Banner chỉ đường hoặc hướng dẫn tâm ngắm
    if (app.mapPickMode != MAP_PICK_NONE) {
        Rectangle pickBanner = { mapRect.x + S(12.0f), mapRect.y + S(12.0f), mapRect.width - S(24.0f), S(38.0f) };
        Color bannerCol = PRIMARY;
        string bannerTxt = "Dùng ↑↓←→ / WASD di chuyển tâm ngắm • +/- Zoom • Enter: Đặt vị trí • Esc: Hủy";
        if (app.mapPickMode == MAP_PICK_ADD_STATION) {
            bannerCol = SUCCESS;
            bannerTxt = "ĐẶT VỊ TRÍ TRẠM SẠC MỚI: ↑↓←→ / WASD di chuyển • +/- Zoom • Enter: Đặt tại đây • Esc: Hủy";
        } else if (app.mapPickMode == MAP_PICK_EDIT_STATION) {
            bannerCol = PRIMARY;
            bannerTxt = "ĐỔI VỊ TRÍ TRẠM SẠC: ↑↓←→ / WASD di chuyển • +/- Zoom • Enter: Chọn vị trí mới • Esc: Hủy";
        } else if (app.mapPickMode == MAP_PICK_ADD_SWAP) {
            bannerCol = VIOLET_ACCENT;
            bannerTxt = "ĐẶT VỊ TRÍ TỦ ĐỔI PIN MỚI: ↑↓←→ / WASD di chuyển • +/- Zoom • Enter: Đặt tại đây • Esc: Hủy";
        } else if (app.mapPickMode == MAP_PICK_EDIT_SWAP) {
            bannerCol = VIOLET_ACCENT;
            bannerTxt = "ĐỔI VỊ TRÍ TỦ ĐỔI PIN: ↑↓←→ / WASD di chuyển • +/- Zoom • Enter: Chọn vị trí mới • Esc: Hủy";
        }
        Theme::RoundRect(pickBanner, S(10.0f), bannerCol);
        Theme::TextCenteredIn(Theme::TextFit(bannerTxt, pickBanner.width - S(18.0f), S(13.0f), BOLD),
                              pickBanner, S(13.0f), WHITE, BOLD);
    } else if (app.activeRoute.valid) {
        string infoText = "Đường đi ngắn nhất: " + app.activeRoute.summary;
        float barW = fminf(mapRect.width - S(24.0f), Theme::TextWidth(infoText, S(14.0f), BOLD) + S(32.0f));
        Rectangle rBar = { mapRect.x + S(12.0f), mapRect.y + S(12.0f), barW, S(38.0f) };
        Theme::Shadow(rBar, S(10.0f), 1.0f);
        Theme::RoundRect(rBar, S(10.0f), Color{ 255, 255, 255, 245 });
        Theme::RoundRectLines(rBar, S(10.0f), 1.3f, PRIMARY);
        Theme::Text(Theme::TextFit(infoText, barW - S(24.0f), S(14.0f), BOLD),
                    rBar.x + S(14.0f), rBar.y + S(10.0f), S(14.0f), PRIMARY, BOLD);
    }

    // 7. Chú thích màu góc dưới trái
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

    // 8. Nút Zoom & nhãn bản đồ góc dưới phải
    {
        float zx = mapRect.x + mapRect.width - S(48.0f);
        float zy = mapRect.y + mapRect.height - S(112.0f);
        if (UI::Button(Rectangle{ zx, zy, S(36.0f), S(34.0f) }, "+", UI::BTN_SECONDARY, app.mapZoom >= 3.5f, S(19.0f))) {
            app.mapZoom = fminf(3.5f, app.mapZoom * 1.25f);
        }
        Rectangle zLbl = { zx, zy + S(36.0f), S(36.0f), S(22.0f) };
        Theme::RoundRect(zLbl, S(6.0f), Color{ 255, 255, 255, 235 });
        Theme::TextCenteredIn(TextFormat("%.1fx", app.mapZoom), zLbl, S(11.0f), TEXT_SECONDARY, BOLD);
        if (UI::Button(Rectangle{ zx, zy + S(60.0f), S(36.0f), S(34.0f) }, "-", UI::BTN_SECONDARY, app.mapZoom <= 0.75f, S(19.0f))) {
            app.mapZoom = fmaxf(0.75f, app.mapZoom / 1.25f);
        }

        string attr = "Bản đồ Đà Nẵng (Offline • Dijkstra)";
        float aw = Theme::TextWidth(attr, S(11.0f), REGULAR);
        Rectangle ar = { zx - aw - S(18.0f), mapRect.y + mapRect.height - S(28.0f), aw + S(12.0f), S(18.0f) };
        Theme::RoundRect(ar, S(4.0f), Color{ 255, 255, 255, 225 });
        Theme::TextCenteredIn(attr, ar, S(11.0f), TEXT_SECONDARY, REGULAR);
    }

    UI::EndClip();

    // --- Bảng danh sách trạm gần nhất & thẻ chi tiết bên phải ---
    UI::Card(listPanel, RADIUS_LG, SURFACE, true);
    float px = listPanel.x + S(14.0f);
    float pw = listPanel.width - S(28.0f);
    float py = listPanel.y + S(14.0f);

    Theme::Text("Trạm sạc tại Đà Nẵng", px, py, S(17.5f), TEXT, BOLD);
    Theme::TextRightAligned(TextFormat("%d điểm", (int)allEntries.size()), px + pw, py + S(2.0f), S(14.0f), PRIMARY, BOLD);
    py += S(24.0f);

    Theme::Text(Theme::TextFit("Xuất phát: " + app.userLocation.label, pw, S(13.0f), REGULAR),
                px, py, S(13.0f), TEXT_SECONDARY, REGULAR);
    py += S(22.0f);

    UI::TextBox(Rectangle{ px, py, pw, S(36.0f) }, app.mapSearch, sizeof(app.mapSearch),
                "Tìm trạm theo tên, địa chỉ...", UI::TB_NONE, false, false, S(14.0f));
    py += S(44.0f);

    string kw(app.mapSearch);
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
    UI::ScrollArea(scrollView, (float)filteredIdx.size() * (itemH + itemGap) + S(6.0f), app.scrollMapList);

    UI::BeginClip(Rectangle{ scrollView.x, scrollView.y, scrollView.width - S(10.0f), scrollView.height });
    float itemW = scrollView.width - S(12.0f);

    if (filteredIdx.empty()) {
        Theme::TextCenteredIn("Không có trạm phù hợp.", Rectangle{ scrollView.x, scrollView.y, itemW, S(80.0f) },
                              S(14.5f), TEXT_MUTED, BOLD);
    } else {
        for (int k = 0; k < (int)filteredIdx.size(); ++k) {
            float iy = scrollView.y + k * (itemH + itemGap) - app.scrollMapList;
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
                SelectMapStation(app, e.id, e.isSwap, true);
            }
        }
    }
    UI::EndClip();

    // --- Thẻ chi tiết & hành động cho trạm đang chọn ---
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
        Theme::TextRightAligned(fmtDist(app.activeRoute.valid ? app.activeRoute.distanceKm : sel.distKm),
                                dx + dw, dy + S(3.0f), S(14.0f), PRIMARY, BOLD);
        dy += S(28.0f);

        Theme::Text(Theme::TextFit(sel.name, dw, S(15.0f), BOLD), dx, dy, S(15.0f), TEXT, BOLD);
        dy += S(21.0f);
        Theme::Text(Theme::TextFit(sel.address, dw, S(12.5f), REGULAR), dx, dy, S(12.5f), TEXT_SECONDARY, REGULAR);
        dy += S(20.0f);

        string routeLine = app.activeRoute.valid
            ? app.activeRoute.summary
            : TextFormat("Tọa độ: %.4f, %.4f", sel.lat, sel.lon);
        Theme::Text(Theme::TextFit(routeLine, dw, S(13.0f), BOLD), dx, dy, S(13.0f), SUCCESS, BOLD);
        dy += S(19.0f);
        if (app.activeRoute.valid && !app.activeRoute.pathNames.empty()) {
            Theme::Text(Theme::TextFit("Tuyến: " + app.activeRoute.pathNames, dw, S(12.0f), REGULAR),
                        dx, dy, S(12.0f), PRIMARY, REGULAR);
        }

        float actY = dCard.y + dCard.height - S(46.0f);

        if (isAdmin) {
            if (UI::Button(Rectangle{ dx, actY, dw, S(36.0f) }, "Quản lý trạm & cổng sạc", UI::BTN_PRIMARY, false, S(14.0f))) {
                UI::ResetFocus();
                app.currentState = STATE_ADMIN_STATIONS;
            }
        } else {
            Customer* cust = (Customer*)app.um.getLoggedInUser();
            if (!sel.isSwap) {
                ChargingStation* stObj = app.sm.getStationById(sel.id);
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
                        if (cust->getBalance() < 10000.0f) {
                            app.toast.Show("Số dư ví tối thiểu 10.000 VND để sạc!", UI::TOAST_ERROR);
                        } else {
                            app.OpenStartChargeModal(sel.id, freePortId);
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
                        if (app.sem.swapBattery(cust->getId(), sel.id, app.sm, app.um, swapMsg, swKWh, swCost)) {
                            Invoice* lastInv = app.sem.getLastInvoice(cust->getId());
                            app.receiptInvoiceId = lastInv ? lastInv->getInvoiceId() : "INV_SWAP";
                            app.receiptStationName = sel.name;
                            app.receiptPortId = "Tủ đổi pin (" + sel.id + ")";
                            app.receiptKWh = swKWh;
                            app.receiptCost = swCost;
                            app.receiptRemainingBal = cust->getBalance();
                            app.receiptFinalBatPct = cust->getBatteryPercent();
                            app.receiptStopReason = swapMsg;
                            app.autoSave();
                            app.toast.Show("Đổi pin xe máy điện thành công!", UI::TOAST_SUCCESS);
                            UI::ResetFocus();
                            app.currentState = STATE_CUSTOMER_RECEIPT;
                            return;
                        } else {
                            app.toast.Show(swapMsg, UI::TOAST_ERROR);
                        }
                    }
                }
            }
        }
    }
}
