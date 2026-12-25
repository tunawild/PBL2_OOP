#include "UI.h"
#include <algorithm>
#include <cmath>
#include <cstring>

using namespace std;
using namespace Theme;
using namespace UIHelpers;

// =====================================================================
// MODULE BAN DO TRAM SAC VINFAST, CHI DUONG (OSRM) & DONG BO API
// - OOP6 Da hinh StationBase: xu ly chung ChargingStation & SwapStation
// - CTDL Memoization Cache O(1): tranh chay MergeSort O(n log n) 60 FPS
// - Dieu khien 100% bang ban phim (WASD, +/-, [/], L, P, N)
// =====================================================================

void AppUI::UnloadTileCache() {
    for (size_t i = 0; i < tileCache.size(); ++i) {
        if (tileCache[i].tex.id != 0) {
            UnloadTexture(tileCache[i].tex);
            tileCache[i].tex.id = 0;
        }
    }
    tileCache.clear();
    tileCacheIndex.clear();
}

void AppUI::ensureMapEntriesCache() {
    // Dirty-Flag Cache O(1): chi thu thap & MergeSort khi danh sach tram hoac vi tri nguoi dung thay doi
    if (mapEntriesCacheReady &&
        cachedMapStationVersion == sm.getVersion() &&
        cachedMapUserLat == userLocation.lat &&
        cachedMapUserLon == userLocation.lon) {
        return;
    }

    cachedMapEntries.clear();

    // Da hinh StationBase (OOP6): 1 ham duy nhat xu ly ca Tram sac & Tu doi pin
    auto appendStation = [&](const StationBase& st) {
        if (!st.hasCoordinates() || !MapService::isInDaNang(st.getLatitude(), st.getLongitude())) return;
        MapStationEntry e;
        e.id = st.getStationId();
        e.name = st.getName();
        e.address = st.getAddress();
        e.lat = st.getLatitude();
        e.lon = st.getLongitude();
        e.distKm = MapService::haversineKm(userLocation.lat, userLocation.lon, e.lat, e.lon);
        e.isSwap = st.isSwapStation();
        e.availCount = st.getAvailableUnits();
        e.totalCount = st.getTotalUnits();
        e.statusSummary = st.getMapStatusSummary();

        int code = st.getMapStatusCode();
        if (code == 3)      e.pinColor = (e.availCount > 0) ? VIOLET_ACCENT : DANGER;
        else if (code == 0) e.pinColor = SUCCESS;
        else if (code == 1) e.pinColor = DANGER;
        else                e.pinColor = WARNING;
        cachedMapEntries.push_back(e);
    };

    const MyVector<ChargingStation>& stations = sm.getStations();
    for (size_t i = 0; i < stations.size(); ++i) appendStation(stations[i]);
    const MyVector<SwapStation>& swaps = sm.getSwapStations();
    for (size_t i = 0; i < swaps.size(); ++i) appendStation(swaps[i]);

    // Sap xep 1 lan theo khoang cach Haversine tang dan bang MergeSort O(n log n)
    cachedMapEntries.sort([](const MapStationEntry& a, const MapStationEntry& b) {
        return a.distKm < b.distKm;
    });

    mapEntriesCacheReady = true;
    cachedMapStationVersion = sm.getVersion();
    cachedMapUserLat = userLocation.lat;
    cachedMapUserLon = userLocation.lon;
    ++cachedMapEntriesSeq;
}

void AppUI::ensureMapFilterCache(const string& kw) {
    if (cachedMapFilterSeq == cachedMapEntriesSeq && cachedMapSearchKey == kw) {
        return;
    }
    cachedMapFilteredIdx.clear();
    for (int i = 0; i < (int)cachedMapEntries.size(); ++i) {
        const MapStationEntry& e = cachedMapEntries[(size_t)i];
        if (!kw.empty() &&
            !Algorithm::containsText(e.name, kw) &&
            !Algorithm::containsText(e.address, kw) &&
            !Algorithm::containsText(e.id, kw)) {
            continue;
        }
        cachedMapFilteredIdx.push_back(i);
    }
    cachedMapSearchKey = kw;
    cachedMapFilterSeq = cachedMapEntriesSeq;
}

void AppUI::PollMapAsyncEvents() {
    mapFrameCounter++;

    // 1. Nhan ket qua dinh vi IP (IP Geolocation API)
    UserLocation newLoc;
    if (MapService::pollLocationResult(newLoc)) {
        if (!mapAutoLocated) {
            mapAutoLocated = true;
            if (MapService::isInDaNang(newLoc.lat, newLoc.lon)) {
                userLocation = newLoc;
                mapCenterLat = newLoc.lat;
                mapCenterLon = newLoc.lon;
            } else {
                userLocation.lat = 16.075016;
                userLocation.lon = 108.152724;
                userLocation.label = "ĐH Bách Khoa Đà Nẵng";
                userLocation.fromApi = false;
                mapCenterLat = 16.0620;
                mapCenterLon = 108.2120;
                mapZoom = 13;
            }
        } else {
            userLocation = newLoc;
            mapCenterLat = newLoc.lat;
            mapCenterLon = newLoc.lon;
            toast.Show("Đã định vị: " + userLocation.label, UI::TOAST_INFO);
            if (!selectedMapStationId.empty()) {
                SelectMapStation(selectedMapStationId, selectedMapIsSwap, false);
            }
        }
    }

    // 2. Nhan ket qua dong bo danh sach tram VinFast tai Da Nang
    MyVector<ApiStationInfo> synced;
    string syncMsg;
    if (MapService::pollSyncResult(synced, syncMsg)) {
        int added = 0, updated = 0;
        sm.syncStationsFromApi(synced, added, updated);
        autoSave();

        if (!selectedMapStationId.empty()) {
            SelectMapStation(selectedMapStationId, selectedMapIsSwap, true);
        } else {
            mapCenterLat = 16.0605;
            mapCenterLon = 108.2150;
            mapZoom = 13;
        }

        string doneMsg = syncMsg + TextFormat(" (+%d mới, %d cập nhật)", added, updated);
        stationStatusMsg = doneMsg;
        toast.Show(doneMsg, UI::TOAST_SUCCESS, 4.5);
    }

    // 3. Nhan ket qua tim duong di thuc te (OSRM Routing API)
    RouteResult rRes;
    string rTarget;
    if (MapService::pollRouteResult(rRes, rTarget)) {
        if (rTarget == selectedMapStationId) {
            activeRoute = rRes;
            activeRouteStationId = rTarget;
        }
    }

    // 4. Nap toi da 8 o ban do (PNG/JPEG -> GPU Texture2D) moi frame de giu muot 60 FPS
    TilePayload tile;
    int uploaded = 0;
    while (uploaded < 8 && MapService::pollLoadedTile(tile)) {
        uploaded++;
        if (!tile.success || tile.pngBytes.size() < 64) continue;

        size_t existingIdx = 0;
        if (tileCacheIndex.get(tile.key, existingIdx) && existingIdx < tileCache.size()) {
            tileCache[existingIdx].lastUsedFrame = mapFrameCounter;
            continue;
        }

        bool isJpg = (tile.pngBytes[0] == 0xFF && tile.pngBytes[1] == 0xD8);
        const char* imgExt = isJpg ? ".jpg" : ".png";
        Image img = LoadImageFromMemory(imgExt, tile.pngBytes.data(), (int)tile.pngBytes.size());
        if (img.data == nullptr && !tile.diskPath.empty() && FileExists(tile.diskPath.c_str())) {
            img = LoadImage(tile.diskPath.c_str());
        }
        if (img.data == nullptr) {
            if (isJpg && !MapService::isPreferPngTiles()) {
                MapService::setPreferPngTiles(true);
                MapService::reportTileDecodeError("Chuyển sang ảnh PNG (Raylib không hỗ trợ JPG)...");
            } else {
                MapService::reportTileDecodeError(string("Lỗi giải mã ảnh ") + imgExt);
            }
            continue;
        }
        Texture2D tex = LoadTextureFromImage(img);
        UnloadImage(img);
        if (tex.id == 0) continue;
        SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);

        // Gioi han toi da 256 tile GPU theo chinh sach LRU
        if (tileCache.size() >= 256) {
            size_t victim = 0;
            unsigned int oldest = tileCache[0].lastUsedFrame;
            for (size_t i = 1; i < tileCache.size(); ++i) {
                if (tileCache[i].lastUsedFrame < oldest) {
                    oldest = tileCache[i].lastUsedFrame;
                    victim = i;
                }
            }
            if (tileCache[victim].tex.id != 0) UnloadTexture(tileCache[victim].tex);
            string evictedKey = tileCache[victim].key;
            tileCacheIndex.remove(evictedKey);
            MapService::markTileEvicted(evictedKey);
            tileCache[victim] = { tile.key, tex, mapFrameCounter };
            tileCacheIndex.put(tile.key, victim);
        } else {
            tileCache.push_back(CachedTile{ tile.key, tex, mapFrameCounter });
            tileCacheIndex.put(tile.key, tileCache.size() - 1);
        }
    }
}

void AppUI::FitMapToPoints(double lat1, double lon1, double lat2, double lon2, float mapW, float mapH) {
    mapCenterLat = (lat1 + lat2) * 0.5;
    mapCenterLon = (lon1 + lon2) * 0.5;
    for (int z = 16; z >= 11; --z) {
        double x1, y1, x2, y2;
        MapService::latLonToWorldPixel(lat1, lon1, z, x1, y1);
        MapService::latLonToWorldPixel(lat2, lon2, z, x2, y2);
        if (fabs(x2 - x1) < mapW * 0.65 && fabs(y2 - y1) < mapH * 0.65) {
            mapZoom = z;
            return;
        }
    }
    mapZoom = 11;
}

void AppUI::SelectMapStation(const string& stationId, bool isSwap, bool centerOnMap) {
    selectedMapStationId = stationId;
    selectedMapIsSwap = isSwap;

    // Da hinh StationBase* (OOP6): dung chung mot nhanh cho ca Tram sac va Tu doi pin
    const StationBase* target = isSwap
        ? (const StationBase*)sm.getSwapStationById(stationId)
        : (const StationBase*)sm.getStationById(stationId);

    if (target && target->hasCoordinates()) {
        if (centerOnMap) {
            FitMapToPoints(userLocation.lat, userLocation.lon, target->getLatitude(), target->getLongitude(),
                           (float)GetScreenWidth() * 0.52f, (float)GetScreenHeight() * 0.65f);
        }
        activeRoute = RouteResult();
        activeRouteStationId = "";
        MapService::requestRouteAsync(userLocation.lat, userLocation.lon,
                                      target->getLatitude(), target->getLongitude(), stationId);
    }
}

void AppUI::FocusNearestStation(bool requireAvailable) {
    // Tan dung danh sach da sap xep tang dan theo khoang cach (Greedy O(k) chon phan tu dau tien hop le)
    ensureMapEntriesCache();
    string bestId = "";
    bool bestIsSwap = false;

    for (size_t i = 0; i < cachedMapEntries.size(); ++i) {
        const MapStationEntry& e = cachedMapEntries[i];
        if (e.isSwap) continue;
        if (requireAvailable && e.availCount <= 0) continue;
        bestId = e.id;
        bestIsSwap = false;
        break;
    }

    if (bestId.empty() && !sm.getStations().empty()) {
        bestId = sm.getStations()[0].getStationId();
    }

    if (!bestId.empty()) {
        SelectMapStation(bestId, bestIsSwap, true);
        toast.Show("Đã tìm trạm sạc gần nhất và đang tính lộ trình OSRM...", UI::TOAST_INFO);
    } else {
        toast.Show("Chưa có trạm sạc nào. Hãy nhấn Đồng bộ API VinFast!", UI::TOAST_ERROR);
    }
}

void AppUI::DrawAdminMap() {
    DrawAdminSidebar();
    DrawAdminHeader("Bản đồ trạm sạc VinFast & Chỉ đường", "");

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

    // --- Thanh cong cu dung chung (tranh lap nut giua Admin va Customer) ---
    {
        float bGap = S(8.0f);
        float wLoc, wPick, wNear, wSync = 0.0f;
        if (isAdmin) {
            float usable = mapW - 3.0f * bGap;
            wLoc  = floorf(usable * 0.23f);
            wPick = floorf(usable * 0.20f);
            wNear = floorf(usable * 0.24f);
            wSync = usable - wLoc - wPick - wNear;
        } else {
            float btnEach = fminf(S(145.0f), floorf((mapW - 2.0f * bGap) / 3.0f));
            wLoc = wPick = wNear = btnEach;
        }

        float cx = area.x;
        if (UI::Button(Rectangle{ cx, area.y, wLoc, toolH },
                       MapService::isLocating() ? "Đang định vị..." : "Vị trí của tôi",
                       UI::BTN_SECONDARY, MapService::isLocating(), S(13.5f))) {
            MapService::requestCurrentLocationAsync();
        }
        cx += wLoc + bGap;

        if (UI::Button(Rectangle{ cx, area.y, wPick, toolH },
                       mapPickLocationMode ? "Hủy đặt điểm" : "Đặt vị trí",
                       mapPickLocationMode ? UI::BTN_WARNING : UI::BTN_SECONDARY, false, S(13.5f))) {
            mapPickLocationMode = !mapPickLocationMode;
            UI::SetArrowNavEnabled(!mapPickLocationMode);
        }
        cx += wPick + bGap;

        if (UI::Button(Rectangle{ cx, area.y, wNear, toolH }, "Trạm gần nhất", UI::BTN_PRIMARY, false, S(13.5f))) {
            FocusNearestStation(true);
        }

        if (isAdmin) {
            cx += wNear + bGap;
            bool syncing = MapService::isSyncingStations();
            if (UI::Button(Rectangle{ cx, area.y, wSync, toolH },
                           syncing ? "Đang tải API..." : "Đồng bộ API VinFast",
                           UI::BTN_SUCCESS, syncing, S(13.5f))) {
                MapService::requestVinFastStationsAsync(REGION_DANANG, userLocation.lat, userLocation.lon);
                toast.Show("Đang đồng bộ trạm sạc VinFast từ OpenStreetMap API...", UI::TOAST_INFO);
            }
        }
    }

    // --- 1. LAY DANH SACH TRAM DA SAP XEP TU BO DEM CACHE O(1) ---
    ensureMapEntriesCache();
    const MyVector<MapStationEntry>& allEntries = cachedMapEntries;

    int selectedIdx = -1;
    for (int i = 0; i < (int)allEntries.size(); ++i) {
        if (allEntries[(size_t)i].id == selectedMapStationId && allEntries[(size_t)i].isSwap == selectedMapIsSwap) {
            selectedIdx = i;
            break;
        }
    }
    if (selectedIdx < 0 && !allEntries.empty()) {
        SelectMapStation(allEntries[0].id, allEntries[0].isSwap, true);
        selectedIdx = 0;
    }

    // =================================================================
    // PHAN TRAI: KHUNG BAN DO TUONG TAC (OPENSTREETMAP + OSRM ROUTE)
    // =================================================================
    UI::Card(mapRect, RADIUS_LG, Color{ 229, 236, 245, 255 }, true);

    double centerWX = 0.0, centerWY = 0.0;
    MapService::latLonToWorldPixel(mapCenterLat, mapCenterLon, mapZoom, centerWX, centerWY);

    auto geoToScreen = [&](double lat, double lon) -> Vector2 {
        double wx, wy;
        MapService::latLonToWorldPixel(lat, lon, mapZoom, wx, wy);
        return Vector2{
            (float)(mapRect.x + mapRect.width * 0.5 + (wx - centerWX)),
            (float)(mapRect.y + mapRect.height * 0.5 + (wy - centerWY))
        };
    };

    // --- Dieu khien ban do 100% ban phim ---
    if (UI::InputEnabled() && !UI::IsAnyTextBoxFocused()) {
        float panStep = 460.0f * GetFrameTime();
        double panX = 0.0, panY = 0.0;
        if (IsKeyDown(KEY_W) || (mapPickLocationMode && IsKeyDown(KEY_UP)))    panY -= panStep;
        if (IsKeyDown(KEY_S) || (mapPickLocationMode && IsKeyDown(KEY_DOWN)))  panY += panStep;
        if (IsKeyDown(KEY_A) || (mapPickLocationMode && IsKeyDown(KEY_LEFT)))  panX -= panStep;
        if (IsKeyDown(KEY_D) || (mapPickLocationMode && IsKeyDown(KEY_RIGHT))) panX += panStep;

        if (panX != 0.0 || panY != 0.0) {
            MapService::worldPixelToLatLon(centerWX + panX, centerWY + panY, mapZoom, mapCenterLat, mapCenterLon);
            mapCenterLat = fmax(8.0, fmin(24.0, mapCenterLat));
            mapCenterLon = fmax(101.0, fmin(111.0, mapCenterLon));
            MapService::latLonToWorldPixel(mapCenterLat, mapCenterLon, mapZoom, centerWX, centerWY);
        }

        if ((IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD)) && mapZoom < 17) {
            mapZoom++;
            MapService::latLonToWorldPixel(mapCenterLat, mapCenterLon, mapZoom, centerWX, centerWY);
        }
        if ((IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT)) && mapZoom > 11) {
            mapZoom--;
            MapService::latLonToWorldPixel(mapCenterLat, mapCenterLon, mapZoom, centerWX, centerWY);
        }

        if (mapPickLocationMode) {
            if (IsKeyPressed(KEY_ESCAPE)) {
                mapPickLocationMode = false;
                UI::SetArrowNavEnabled(true);
            } else if (wasPickMode && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE))) {
                userLocation.lat = mapCenterLat;
                userLocation.lon = mapCenterLon;
                userLocation.label = TextFormat("Vị trí đã chọn (%.4f, %.4f)", mapCenterLat, mapCenterLon);
                userLocation.fromApi = false;
                mapPickLocationMode = false;
                UI::SetArrowNavEnabled(true);
                UI::ConsumeActivation();
                toast.Show("Đã đặt vị trí xuất phát mới tại tâm ngắm bản đồ!", UI::TOAST_SUCCESS);
                if (!selectedMapStationId.empty()) {
                    SelectMapStation(selectedMapStationId, selectedMapIsSwap, false);
                }
            }
        } else {
            if (IsKeyPressed(KEY_L) && !MapService::isLocating()) {
                MapService::requestCurrentLocationAsync();
            } else if (IsKeyPressed(KEY_P)) {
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

    UI::BeginClip(Rectangle{ mapRect.x + 1, mapRect.y + 1, mapRect.width - 2, mapRect.height - 2 });

    // 1. Ve cac o ban do 256x256 kem Parent-Tile Fallback
    MapService::setActiveZoom(mapZoom);
    double topLeftWX = centerWX - mapRect.width * 0.5;
    double topLeftWY = centerWY - mapRect.height * 0.5;
    int minTx = (int)floor(topLeftWX / 256.0);
    int maxTx = (int)floor((topLeftWX + mapRect.width) / 256.0);
    int minTy = (int)floor(topLeftWY / 256.0);
    int maxTy = (int)floor((topLeftWY + mapRect.height) / 256.0);
    int maxIndex = (1 << mapZoom);

    for (int ty = minTy; ty <= maxTy; ++ty) {
        if (ty < 0 || ty >= maxIndex) continue;
        for (int tx = minTx; tx <= maxTx; ++tx) {
            int wTx = ((tx % maxIndex) + maxIndex) % maxIndex;
            float sx = floorf((float)(mapRect.x + tx * 256.0 - topLeftWX));
            float sy = floorf((float)(mapRect.y + ty * 256.0 - topLeftWY));

            string key = MapService::makeTileKey(mapZoom, wTx, ty);
            size_t cacheIdx = 0;
            if (tileCacheIndex.get(key, cacheIdx) && cacheIdx < tileCache.size() && tileCache[cacheIdx].tex.id != 0) {
                tileCache[cacheIdx].lastUsedFrame = mapFrameCounter;
                DrawTexture(tileCache[cacheIdx].tex, (int)sx, (int)sy, WHITE);
            } else {
                bool drewParent = false;
                for (int dz = 1; dz <= 3 && mapZoom - dz >= 11; ++dz) {
                    int pz = mapZoom - dz;
                    int scale = (1 << dz);
                    int ptx = wTx >> dz, pty = ty >> dz;
                    size_t pIdx = 0;
                    if (tileCacheIndex.get(MapService::makeTileKey(pz, ptx, pty), pIdx) &&
                        pIdx < tileCache.size() && tileCache[pIdx].tex.id != 0) {
                        tileCache[pIdx].lastUsedFrame = mapFrameCounter;
                        float subSz = 256.0f / (float)scale;
                        Rectangle src = { (float)(wTx - (ptx << dz)) * subSz, (float)(ty - (pty << dz)) * subSz, subSz, subSz };
                        DrawTexturePro(tileCache[pIdx].tex, src, Rectangle{ sx, sy, 256.0f, 256.0f }, Vector2{ 0, 0 }, 0.0f, WHITE);
                        drewParent = true;
                        break;
                    }
                }
                if (!drewParent) {
                    DrawRectangle((int)sx, (int)sy, 256, 256, Color{ 235, 240, 247, 255 });
                    DrawRectangleLines((int)sx, (int)sy, 256, 256, Color{ 222, 230, 240, 255 });
                }
                MapService::requestTile(mapZoom, wTx, ty);
            }
        }
    }

    // 2. Ve tuyen duong di (OSRM Road Polyline / Haversine Fallback)
    if (activeRoute.valid && activeRoute.points.size() >= 2) {
        MyVector<Vector2> pts;
        for (size_t i = 0; i < activeRoute.points.size(); ++i) {
            pts.push_back(geoToScreen(activeRoute.points[i].lat, activeRoute.points[i].lon));
        }
        if (activeRoute.isRoadRoute) {
            for (size_t i = 0; i + 1 < pts.size(); ++i) {
                DrawLineEx(pts[i], pts[i + 1], S(9.2f), Color{ 255, 255, 255, 245 });
            }
            for (size_t i = 0; i + 1 < pts.size(); ++i) {
                DrawLineEx(pts[i], pts[i + 1], S(5.4f), PRIMARY);
                DrawCircleV(pts[i], S(2.7f), PRIMARY);
            }
        } else {
            Vector2 a = pts[0], b = pts[pts.size() - 1];
            int steps = max(2, (int)(hypotf(b.x - a.x, b.y - a.y) / S(14.0f)));
            for (int k = 0; k < steps; k += 2) {
                float t0 = (float)k / (float)steps;
                float t1 = fminf(1.0f, (float)(k + 1) / (float)steps);
                DrawLineEx(Vector2{ a.x + (b.x - a.x) * t0, a.y + (b.y - a.y) * t0 },
                           Vector2{ a.x + (b.x - a.x) * t1, a.y + (b.y - a.y) * t1 }, S(4.2f), PRIMARY);
            }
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
        DrawCircleV(Vector2{ pos.x, pos.y + S(2.5f) }, rad, Color{ 15, 23, 42, 75 });
        DrawCircleV(pos, rad + S(2.2f), WHITE);
        DrawCircleV(pos, rad, e.pinColor);

        string labelTxt = e.isSwap ? "P" : TextFormat("%d", e.availCount);
        Theme::TextCenteredIn(labelTxt, Rectangle{ pos.x - rad, pos.y - rad, rad * 2.0f, rad * 2.0f },
                              isSel ? S(13.5f) : S(11.5f), WHITE, BOLD);

        if (isSel) {
            string cap = Theme::TextFit(e.name, S(210.0f), S(13.0f), BOLD);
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

    // 4. Ve vi tri hien tai cua nguoi dung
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

    // 5. Ve Tam Ngam (Crosshair) khi dang o che do Dat Vi Tri bang ban phim
    if (mapPickLocationMode) {
        float cx = mapRect.x + mapRect.width * 0.5f;
        float cy = mapRect.y + mapRect.height * 0.5f;
        float pulse = 0.5f + 0.5f * sinf((float)GetTime() * 5.0f);
        float arm = S(18.0f), cGap = S(6.0f);

        DrawCircleV(Vector2{ cx, cy }, S(16.0f + 5.0f * pulse), Theme::WithAlpha(DANGER, 65));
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

    // 6. Banner tren ban do (Dat vi tri / Thong tin lo trinh OSRM)
    if (mapPickLocationMode) {
        Rectangle pickBanner = { mapRect.x + S(12.0f), mapRect.y + S(12.0f), mapRect.width - S(24.0f), S(38.0f) };
        Theme::RoundRect(pickBanner, S(10.0f), PRIMARY);
        Theme::TextCenteredIn("Dùng ↑↓←→ / WASD di chuyển tâm ngắm • +/- Zoom • Enter: Đặt vị trí • Esc: Hủy",
                              pickBanner, S(13.5f), WHITE, BOLD);
    } else if (MapService::isRouting() || activeRoute.valid) {
        string infoText = MapService::isRouting()
            ? "Đang tính lộ trình đường bộ (OSRM)..."
            : ("Lộ trình: " + activeRoute.summary);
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
        if (legW < mapRect.width - S(220.0f)) {
            Rectangle legBox = { mapRect.x + S(12.0f), mapRect.y + mapRect.height - S(34.0f), legW, S(24.0f) };
            Theme::RoundRect(legBox, S(6.0f), Color{ 255, 255, 255, 225 });
            Theme::RoundRectLines(legBox, S(6.0f), 1.0f, BORDER_SOFT);
            float lx = legBox.x + S(10.0f), ly = legBox.y + S(4.0f);
            lx += UI::LegendDot(lx, ly, SUCCESS, "Trống", 12.5f);
            lx += UI::LegendDot(lx, ly, DANGER, "Bận", 12.5f);
            if (isAdmin) lx += UI::LegendDot(lx, ly, WARNING, "Bảo trì", 12.5f);
            UI::LegendDot(lx, ly, VIOLET_ACCENT, "Đổi pin", 12.5f);
        }
    }

    // 8. Nut Zoom (+ / -) & Ban quyen goc duoi phai
    {
        float zx = mapRect.x + mapRect.width - S(48.0f);
        float zy = mapRect.y + mapRect.height - S(112.0f);
        if (UI::Button(Rectangle{ zx, zy, S(36.0f), S(34.0f) }, "+", UI::BTN_SECONDARY, mapZoom >= 17, S(19.0f))) mapZoom++;
        Rectangle zLbl = { zx, zy + S(36.0f), S(36.0f), S(22.0f) };
        Theme::RoundRect(zLbl, S(6.0f), Color{ 255, 255, 255, 230 });
        Theme::TextCenteredIn(TextFormat("Z%d", mapZoom), zLbl, S(11.5f), TEXT_SECONDARY, BOLD);
        if (UI::Button(Rectangle{ zx, zy + S(60.0f), S(36.0f), S(34.0f) }, "-", UI::BTN_SECONDARY, mapZoom <= 11, S(19.0f))) mapZoom--;

        string attr = "© Esri • OpenStreetMap • OSRM";
        float aw = Theme::TextWidth(attr, S(11.0f), REGULAR);
        Rectangle ar = { zx - aw - S(18.0f), mapRect.y + mapRect.height - S(28.0f), aw + S(12.0f), S(18.0f) };
        Theme::RoundRect(ar, S(4.0f), Color{ 255, 255, 255, 220 });
        Theme::TextCenteredIn(attr, ar, S(11.0f), TEXT_SECONDARY, REGULAR);
    }

    // 9. Thong bao chan doan + nut Thu lai neu toan bo tile chua tai duoc
    if (tileCache.empty()) {
        string tileErr = MapService::getLastTileError();
        if (!tileErr.empty()) {
            string msg = "Lỗi tải bản đồ (" + tileErr + ")";
            float retryW = S(76.0f);
            float boxW = fminf(mapRect.width - S(24.0f), Theme::TextWidth(msg, S(13.0f), BOLD) + retryW + S(32.0f));
            Rectangle eBar = { mapRect.x + mapRect.width - boxW - S(12.0f), mapRect.y + S(12.0f), boxW, S(36.0f) };
            Theme::RoundRect(eBar, S(8.0f), WARNING_SOFT);
            Theme::RoundRectLines(eBar, S(8.0f), 1.2f, WARNING);
            Theme::Text(Theme::TextFit(msg, boxW - retryW - S(22.0f), S(13.0f), BOLD),
                        eBar.x + S(10.0f), eBar.y + S(10.0f), S(13.0f), WARNING, BOLD);
            if (UI::Button(Rectangle{ eBar.x + eBar.width - retryW - S(5.0f), eBar.y + S(4.0f), retryW, S(28.0f) },
                           "Thử lại", UI::BTN_WARNING, false, S(12.5f))) {
                MapService::resetTileRequests();
            }
        }
    }

    UI::EndClip();

    // =================================================================
    // PHAN PHAI: DANH SACH TRAM GAN NHAT (LOC CACHE O(1)) + CHI TIET
    // =================================================================
    UI::Card(listPanel, RADIUS_LG, SURFACE, true);
    float px = listPanel.x + S(14.0f);
    float pw = listPanel.width - S(28.0f);
    float py = listPanel.y + S(14.0f);

    Theme::Text("Trạm sạc quanh bạn", px, py, S(17.5f), TEXT, BOLD);
    Theme::TextRightAligned(TextFormat("%d điểm", (int)allEntries.size()), px + pw, py + S(2.0f), S(14.0f), PRIMARY, BOLD);
    py += S(24.0f);

    Theme::Text(Theme::TextFit("Xuất phát: " + userLocation.label, pw, S(13.0f), REGULAR),
                px, py, S(13.0f), TEXT_SECONDARY, REGULAR);
    py += S(22.0f);

    UI::TextBox(Rectangle{ px, py, pw, S(36.0f) }, mapSearch, sizeof(mapSearch),
                "Tìm trạm theo tên, địa chỉ...", UI::TB_NONE, false, false, S(14.0f));
    py += S(44.0f);

    ensureMapFilterCache(string(mapSearch));
    const MyVector<int>& filteredIdx = cachedMapFilteredIdx;

    float detailH = (selectedIdx >= 0) ? S(168.0f) : 0.0f;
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

        string routeLine = MapService::isRouting()
            ? "Đang tìm lộ trình thực tế (OSRM)..."
            : (activeRoute.valid ? activeRoute.summary : TextFormat("GPS: %.5f, %.5f", sel.lat, sel.lon));
        Theme::Text(Theme::TextFit(routeLine, dw, S(13.0f), BOLD), dx, dy, S(13.0f), SUCCESS, BOLD);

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
