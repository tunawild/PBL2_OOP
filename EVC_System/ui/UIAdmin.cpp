#include "UI.h"
#include <cstring>
#include <algorithm>
#include <ctime>
#include <cmath>
#include <cstdlib>

using namespace std;
using namespace Theme;
using namespace UIHelpers;

// =====================================================================
// SIDEBAR & HEADER CHUNG CHO ADMIN (GIONG MAU THAM CHIEU)
// =====================================================================

void AppUI::DrawAdminSidebar() {
    float sideW = S(SIDEBAR_W);
    float screenH = (float)GetScreenHeight() - UI::HelpBarHeight();

    DrawRectangle(0, 0, (int)sideW, (int)screenH, SIDEBAR);

    // Tieu de thuong hieu o dinh Sidebar
    Theme::Text("EVC BÁCH KHOA", S(22.0f), S(24.0f), S(20.0f), WHITE, BOLD);
    Theme::Text("54 Nguyễn Lương Bằng, ĐN", S(22.0f), S(50.0f), S(13.0f), Color{ 120, 138, 165, 255 }, REGULAR);
    DrawRectangle((int)S(18.0f), (int)S(82.0f), (int)(sideW - S(36.0f)), 1, Color{ 30, 41, 59, 255 });

    float navY = S(100.0f);
    float navH = S(44.0f);
    float navGap = S(8.0f);
    float padX = S(16.0f);

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Tổng quan", currentState == STATE_ADMIN_DASHBOARD)) {
        currentState = STATE_ADMIN_DASHBOARD;
    }
    navY += navH + navGap;

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Trạm sạc & Đổi pin", currentState == STATE_ADMIN_STATIONS)) {
        currentState = STATE_ADMIN_STATIONS;
        ClearStationForms();
        stationStatusMsg = "";
    }
    navY += navH + navGap;

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Bản đồ trạm sạc", currentState == STATE_ADMIN_MAP)) {
        currentState = STATE_ADMIN_MAP;
    }
    navY += navH + navGap;

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Khách hàng", currentState == STATE_ADMIN_CUSTOMERS)) {
        currentState = STATE_ADMIN_CUSTOMERS;
        showAddCustomerForm = false;
        showEditCustomerForm = false;
        customerStatusMsg = "";
    }
    navY += navH + navGap;

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Hóa đơn & TT", currentState == STATE_ADMIN_INVOICES)) {
        currentState = STATE_ADMIN_INVOICES;
    }
}

void AppUI::DrawAdminHeader(const string& pageTitle, const string& subtitle) {
    (void)subtitle;
    float startX = S(SIDEBAR_W);
    float headerW = (float)GetScreenWidth() - startX;
    float headerH = S(HEADER_H);

    DrawRectangle((int)startX, 0, (int)headerW, (int)headerH, SURFACE);
    DrawRectangle((int)startX, (int)headerH - 1, (int)headerW, 1, BORDER_SOFT);

    Theme::Text(pageTitle, startX + S(28.0f), (headerH - S(23.0f)) / 2.0f - 1.0f, S(23.0f), TEXT, BOLD);

    User* u = um.getLoggedInUser();
    string uname = u ? ("Quản trị viên (" + u->getUsername() + ")") : "Quản trị viên";
    float rightEdge = (float)GetScreenWidth() - S(28.0f);

    float btnW = S(112.0f);
    float btnH = S(38.0f);
    Rectangle logoutBtn = { rightEdge - btnW, (headerH - btnH) / 2.0f, btnW, btnH };
    if (UI::Button(logoutBtn, "Đăng xuất", UI::BTN_SECONDARY, false, S(15.5f))) {
        AskConfirm(CONFIRM_LOGOUT, "Xác nhận đăng xuất",
                   "Bạn có chắc chắn muốn đăng xuất khỏi tài khoản Quản trị viên không?",
                   "Đăng xuất");
    }

    float badgeFs = S(14.0f);
    float badgeW = UI::BadgeWidth("Quản lý", badgeFs);
    float badgeH = badgeFs + S(10.0f);
    float badgeX = logoutBtn.x - badgeW - S(14.0f);
    UI::Badge(badgeX, (headerH - badgeH) / 2.0f, "Quản lý", PRIMARY, PRIMARY_SOFT, badgeFs);

    Theme::TextRightAligned(uname, badgeX - S(12.0f), (headerH - S(16.5f)) / 2.0f - 1.0f, S(16.5f), TEXT, BOLD);
}

// =====================================================================
// 2. ADMIN DASHBOARD ("TỔNG QUAN" - 4 CARD THONG KE + GRID TRANG THAI HIEN TAI)
// =====================================================================

void AppUI::DrawAdminDashboard() {
    DrawAdminSidebar();
    DrawAdminHeader("Tổng quan", "");

    float startX = S(SIDEBAR_W) + S(26.0f);
    float contentW = (float)GetScreenWidth() - startX - S(26.0f);
    float topY = S(HEADER_H) + S(22.0f);

    int totalPorts = sm.getTotalPorts();
    int avail = sm.getPortsByStatus(AVAILABLE);
    int occ = sm.getPortsByStatus(OCCUPIED);
    int totalCust = (int)um.getCustomers().size();
    float revenue = sem.getTotalRevenue();

    // --- Hang 1: 4 Card Thong ke co thanh mau doc ben trai (giong mau tham chieu) ---
    float gap = S(18.0f);
    float cardW = (contentW - 3.0f * gap) / 4.0f;
    float cardH = S(112.0f);

    auto drawSummaryCard = [&](float x, const string& label, const string& val, Color barColor) {
        Rectangle r = { x, topY, cardW, cardH };
        Theme::AccentCard(r, barColor, 12.0f);
        Theme::Text(label, x + S(22.0f), topY + S(22.0f), S(16.5f), TEXT_SECONDARY, REGULAR);
        Theme::Text(Theme::TextFit(val, cardW - S(34.0f), S(30.0f), BOLD),
                    x + S(22.0f), topY + S(54.0f), S(30.0f), TEXT, BOLD);
    };

    drawSummaryCard(startX, "Cổng sạc trống", TextFormat("%d / %d", avail, totalPorts), SUCCESS);
    drawSummaryCard(startX + (cardW + gap), "Đang sạc", TextFormat("%d", occ), DANGER);
    drawSummaryCard(startX + 2.0f * (cardW + gap), "Khách hàng", TextFormat("%d", totalCust), PRIMARY);
    drawSummaryCard(startX + 3.0f * (cardW + gap), "Tổng doanh thu", formatMoney(revenue), WARNING);

    // --- Tieu de "Trạng thái cổng sạc & tủ đổi pin hiện tại" + Chu thich mau ---
    float secY = topY + cardH + S(26.0f);
    Theme::Text("Trạng thái cổng sạc & tủ đổi pin hiện tại", startX, secY, S(20.5f), TEXT, BOLD);

    float legX = startX + S(415.0f);
    float legY = secY + S(3.0f);
    legX += UI::LegendDot(legX, legY, SUCCESS, "Trống", 15.5f);
    legX += UI::LegendDot(legX, legY, DANGER, "Đang sạc", 15.5f);
    UI::LegendDot(legX, legY, WARNING, "Bảo trì", 15.5f);

    // --- Luoi Card (4 cot) hien thi tung Cong sac & Tu doi pin ---
    float gridY = secY + S(38.0f);
    float gridH = (float)GetScreenHeight() - UI::HelpBarHeight() - gridY - S(14.0f);
    Rectangle viewArea = { startX, gridY, contentW, gridH };

    struct GridTile {
        string code;
        string subTitle;
        string bottomText;
        string badgeText;
        Color barColor;
        Color badgeFg;
        Color badgeBg;
        Color bottomColor;
    };
    MyVector<GridTile> tiles;

    for (auto& st : sm.getStations()) {
        for (auto& p : st.getPorts()) {
            GridTile t;
            t.code = p.getPortId() + " • " + st.getStationId();
            string typeStr = (p.getType() == AC_STANDARD) ? "AC Standard" : ((p.getType() == DC_FAST) ? "DC Fast" : "Supercharge");
            t.subTitle = TextFormat("%s (%.0f kW)", typeStr.c_str(), p.getPowerKW());
            t.barColor = portStatusColor(p.getStatus());

            if (p.getStatus() == AVAILABLE) {
                t.badgeText = "Trống";
                t.badgeFg = SUCCESS;
                t.badgeBg = SUCCESS_SOFT;
                t.bottomText = formatMoney(p.getPricePerKWh()) + "/kWh";
                t.bottomColor = TEXT;
            } else if (p.getStatus() == OCCUPIED) {
                t.badgeText = "Đang sạc";
                t.badgeFg = DANGER;
                t.badgeBg = DANGER_SOFT;
                ChargingSession* ses = sem.getSessionById(p.getCurrentSessionId());
                Customer* cust = ses ? um.getCustomerById(ses->getCustomerId()) : nullptr;
                t.bottomText = cust ? cust->getName() : "Đang phục vụ khách";
                t.bottomColor = DANGER;
            } else {
                t.badgeText = "Bảo trì";
                t.badgeFg = WARNING;
                t.badgeBg = WARNING_SOFT;
                t.bottomText = formatMoney(p.getPricePerKWh()) + "/kWh";
                t.bottomColor = TEXT_SECONDARY;
            }
            tiles.push_back(t);
        }
    }

    for (auto& sw : sm.getSwapStations()) {
        GridTile t;
        t.code = sw.getStationId();
        t.subTitle = sw.getName();
        int av = sw.getAvailableBatteries();
        t.barColor = (av > 0) ? SUCCESS : DANGER;
        t.badgeText = TextFormat("Pin %d/%d", av, sw.getTotalSlots());
        t.badgeFg = (av > 0) ? SUCCESS : DANGER;
        t.badgeBg = (av > 0) ? SUCCESS_SOFT : DANGER_SOFT;
        t.bottomText = formatMoney(sw.getSwapFee()) + "/lần đổi";
        t.bottomColor = TEXT;
        tiles.push_back(t);
    }

    int cols = 4;
    int numRows = ((int)tiles.size() + cols - 1) / cols;
    float tileH = S(128.0f);
    float tileGap = S(18.0f);
    float totalH = numRows * (tileH + tileGap) + S(12.0f);

    UI::ScrollArea(viewArea, totalH, scrollAdminDashboard);
    float usableW = contentW - ((totalH > gridH) ? S(14.0f) : 0.0f);
    float tileW = (usableW - (cols - 1) * tileGap) / (float)cols;

    UI::BeginClip(viewArea);
    for (int i = 0; i < (int)tiles.size(); ++i) {
        int r = i / cols;
        int c = i % cols;
        float tx = startX + c * (tileW + tileGap);
        float ty = gridY + r * (tileH + tileGap) - scrollAdminDashboard;

        Rectangle tr = { tx, ty, tileW, tileH };
        Theme::AccentCard(tr, tiles[(size_t)i].barColor, 12.0f);

        Theme::Text(tiles[(size_t)i].code, tx + S(20.0f), ty + S(18.0f), S(20.0f), TEXT, BOLD);

        float bFs = S(13.5f);
        float bw = UI::BadgeWidth(tiles[(size_t)i].badgeText, bFs);
        UI::Badge(tx + tileW - bw - S(14.0f), ty + S(16.0f),
                  tiles[(size_t)i].badgeText, tiles[(size_t)i].badgeFg, tiles[(size_t)i].badgeBg, bFs);

        Theme::Text(Theme::TextFit(tiles[(size_t)i].subTitle, tileW - S(34.0f), S(15.0f), REGULAR),
                    tx + S(20.0f), ty + S(56.0f), S(15.0f), TEXT_SECONDARY, REGULAR);

        Theme::Text(Theme::TextFit(tiles[(size_t)i].bottomText, tileW - S(34.0f), S(16.0f), BOLD),
                    tx + S(20.0f), ty + S(88.0f), S(16.0f), tiles[(size_t)i].bottomColor, BOLD);
    }
    UI::EndClip();
}

// =====================================================================
// 3. ADMIN: QUAN LY TRAM SAC DIEN & TU DOI PIN XE MAY
// =====================================================================

void AppUI::DrawAdminStations() {
    DrawAdminSidebar();
    DrawAdminHeader("Trạm sạc & Tủ đổi pin", "");

    float startX = S(SIDEBAR_W) + S(26.0f);
    float contentW = (float)GetScreenWidth() - startX - S(26.0f);
    float barY = S(HEADER_H) + S(18.0f);

    float btnW = S(172.0f);
    float apiBtnW = S(196.0f);
    float btnH = S(42.0f);
    float btnGap = S(10.0f);
    float addStX = startX + contentW - btnW;
    float addSwX = addStX - btnGap - btnW;
    float apiBtnX = addSwX - btnGap - apiBtnW;

    string sysSummary = TextFormat("Đang vận hành: %d Trạm (%d Cổng) • %d Tủ pin",
                                   sm.getTotalStations(), sm.getTotalPorts(), sm.getTotalSwapStations());
    float maxSumW = apiBtnX - startX - S(14.0f);
    if (maxSumW > S(80.0f)) {
        Theme::Text(Theme::TextFit(sysSummary, maxSumW, S(15.5f), BOLD),
                    startX, barY + S(11.0f), S(15.5f), TEXT_SECONDARY, BOLD);
    }

    bool isSyncing = MapService::isSyncingStations();
    if (UI::Button(Rectangle{ apiBtnX, barY, apiBtnW, btnH },
                   isSyncing ? "Đang đồng bộ API..." : (showApiSyncPanel ? "Đóng đồng bộ API" : "Đồng bộ API VinFast"),
                   showApiSyncPanel ? UI::BTN_SECONDARY : UI::BTN_SUCCESS, isSyncing, S(15.0f))) {
        bool next = !showApiSyncPanel;
        ClearStationForms();
        showApiSyncPanel = next;
    }
    if (UI::Button(Rectangle{ addSwX, barY, btnW, btnH },
                   showAddSwapForm ? "Đóng form tủ pin" : "+ Thêm tủ đổi pin",
                   showAddSwapForm ? UI::BTN_SECONDARY : UI::BTN_ACCENT, false, S(15.0f))) {
        bool next = !showAddSwapForm;
        ClearStationForms();
        showApiSyncPanel = false;
        showAddSwapForm = next;
        memset(swapStationName, 0, sizeof(swapStationName));
        memset(swapStationAddress, 0, sizeof(swapStationAddress));
        strcpy(swapStationSlots, "10");
        strcpy(swapStationFee, "25000");
        stationStatusMsg = "";
        if (next) UI::FocusTextBox(swapStationName);
    }
    if (UI::Button(Rectangle{ addStX, barY, btnW, btnH },
                   showAddStationForm ? "Đóng form trạm" : "+ Thêm trạm sạc",
                   showAddStationForm ? UI::BTN_SECONDARY : UI::BTN_PRIMARY, false, S(15.0f))) {
        bool next = !showAddStationForm;
        ClearStationForms();
        showApiSyncPanel = false;
        showAddStationForm = next;
        memset(newStationName, 0, sizeof(newStationName));
        memset(newStationAddress, 0, sizeof(newStationAddress));
        stationStatusMsg = "";
        if (next) UI::FocusTextBox(newStationName);
    }

    float curY = barY + btnH + S(14.0f);

    // --- PANEL DONG BO TRAM SAC VINFAST TAI DA NANG TU OPENSTREETMAP API ---
    if (showApiSyncPanel) {
        float panelH = S(104.0f);
        Rectangle pRect = { startX, curY, contentW, panelH };
        Theme::AccentCard(pRect, SUCCESS, 12.0f);

        Theme::Text("ĐỒNG BỘ TRẠM SẠC VINFAST / V-GREEN TẠI TP. ĐÀ NẴNG (OPENSTREETMAP API)",
                    startX + S(22.0f), curY + S(16.0f), S(16.5f), SUCCESS, BOLD);
        Theme::Text("Tự động cập nhật chính xác tọa độ GPS trên bản đồ Đà Nẵng, loại bỏ trạm ngoài khu vực và khởi tạo trụ sạc AC/DC/Supercharge.",
                    startX + S(22.0f), curY + S(44.0f), S(14.0f), TEXT_SECONDARY, REGULAR);

        float ry = curY + S(52.0f);
        if (UI::Button(Rectangle{ startX + contentW - S(305.0f), ry, S(190.0f), S(38.0f) },
                       isSyncing ? "Đang đồng bộ..." : "Đồng bộ Đà Nẵng ngay",
                       UI::BTN_SUCCESS, isSyncing, S(14.5f))) {
            MapService::requestVinFastStationsAsync(REGION_DANANG, userLocation.lat, userLocation.lon);
            toast.Show("Đang đồng bộ danh sách trạm sạc VinFast tại Đà Nẵng...", UI::TOAST_INFO);
        }
        if (UI::Button(Rectangle{ startX + contentW - S(105.0f), ry, S(85.0f), S(38.0f) }, "Xem Map", UI::BTN_SECONDARY, false, S(14.5f))) {
            currentState = STATE_ADMIN_MAP;
        }
        curY += panelH + S(14.0f);
    }

    // --- FORM THEM / SUA TRAM SAC DIEN ---
    if (showAddStationForm || showEditStationForm) {
        float formH = S(138.0f);
        Rectangle formRect = { startX, curY, contentW, formH };
        Theme::AccentCard(formRect, PRIMARY, 12.0f);

        string fTitle = showAddStationForm
            ? "THÊM TRẠM SẠC ĐIỆN MỚI"
            : ("CẬP NHẬT THÔNG TIN TRẠM SẠC: " + editStationId);
        Theme::Text(fTitle, startX + S(22.0f), curY + S(14.0f), S(17.0f), PRIMARY, BOLD);

        float col1W = (contentW - S(320.0f)) * 0.42f;
        float col2W = (contentW - S(320.0f)) * 0.58f;
        float f1X = startX + S(22.0f);
        float f2X = f1X + col1W + S(16.0f);
        float btnX = f2X + col2W + S(16.0f);

        UI::FieldLabel(f1X, curY + S(42.0f), "Tên trạm sạc", true);
        UI::FieldLabel(f2X, curY + S(42.0f), "Địa chỉ trạm sạc", true);

        char* nameBuf = showAddStationForm ? newStationName : editStationName;
        char* addrBuf = showAddStationForm ? newStationAddress : editStationAddress;

        UI::TextBox(Rectangle{ f1X, curY + S(66.0f), col1W, S(42.0f) }, nameBuf, 128, "VD: Trạm Sạc Bách Khoa...", UI::TB_NONE, false, !errStationName.empty(), S(16.0f));
        UI::TextBox(Rectangle{ f2X, curY + S(66.0f), col2W, S(42.0f) }, addrBuf, 128, "VD: 54 Nguyễn Lương Bằng, Đà Nẵng...", UI::TB_NONE, false, !errStationAddress.empty(), S(16.0f));

        UI::FieldError(f1X, curY + S(112.0f), errStationName);
        UI::FieldError(f2X, curY + S(112.0f), errStationAddress);

        if (UI::Button(Rectangle{ btnX, curY + S(66.0f), S(145.0f), S(42.0f) }, showAddStationForm ? "Xác nhận thêm" : "Lưu cập nhật", UI::BTN_PRIMARY, false, S(15.5f))) {
            errStationName = (strlen(nameBuf) == 0) ? "Vui lòng nhập tên trạm!" : "";
            errStationAddress = (strlen(addrBuf) == 0) ? "Vui lòng nhập địa chỉ!" : "";
            if (errStationName.empty() && errStationAddress.empty()) {
                if (showAddStationForm) {
                    string newId = sm.generateNextStationId();
                    sm.addStation(ChargingStation(newId, nameBuf, addrBuf));
                    autoSave();
                    stationStatusMsg = "Thêm trạm sạc " + newId + " thành công!";
                } else {
                    sm.updateStation(editStationId, nameBuf, addrBuf);
                    autoSave();
                    stationStatusMsg = "Cập nhật thông tin trạm " + editStationId + " thành công!";
                }
                toast.Show(stationStatusMsg, UI::TOAST_SUCCESS);
                ClearStationForms();
            }
        }
        if (UI::Button(Rectangle{ btnX + S(155.0f), curY + S(66.0f), S(90.0f), S(42.0f) }, "Hủy", UI::BTN_SECONDARY, false, S(15.5f))) {
            ClearStationForms();
        }
        curY += formH + S(14.0f);
    }

    // --- FORM THEM / SUA TU DOI PIN XE MAY ---
    if (showAddSwapForm || showEditSwapForm) {
        float formH = S(138.0f);
        Rectangle formRect = { startX, curY, contentW, formH };
        Theme::AccentCard(formRect, VIOLET_ACCENT, 12.0f);

        string fTitle = showAddSwapForm
            ? "THÊM TỦ ĐỔI PIN XE MÁY ĐIỆN MỚI"
            : ("CẬP NHẬT TỦ ĐỔI PIN: " + editSwapStationId);
        Theme::Text(fTitle, startX + S(22.0f), curY + S(14.0f), S(17.0f), VIOLET_ACCENT, BOLD);

        float availW = contentW - S(320.0f);
        float wName = availW * 0.30f;
        float wAddr = availW * 0.38f;
        float wSlot = availW * 0.14f;
        float wFee  = availW * 0.18f;

        float x1 = startX + S(22.0f);
        float x2 = x1 + wName + S(12.0f);
        float x3 = x2 + wAddr + S(12.0f);
        float x4 = x3 + wSlot + S(12.0f);
        float xBtn = x4 + wFee + S(14.0f);

        UI::FieldLabel(x1, curY + S(42.0f), "Tên tủ đổi pin", true);
        UI::FieldLabel(x2, curY + S(42.0f), "Địa chỉ", true);
        UI::FieldLabel(x3, curY + S(42.0f), "Số ngăn", true);
        UI::FieldLabel(x4, curY + S(42.0f), "Phí đổi (VND)", true);

        UI::TextBox(Rectangle{ x1, curY + S(66.0f), wName, S(42.0f) }, swapStationName, 128, "Tên tủ...", UI::TB_NONE, false, !errSwapName.empty(), S(16.0f));
        UI::TextBox(Rectangle{ x2, curY + S(66.0f), wAddr, S(42.0f) }, swapStationAddress, 128, "Địa chỉ tủ...", UI::TB_NONE, false, !errSwapAddress.empty(), S(16.0f));
        UI::TextBox(Rectangle{ x3, curY + S(66.0f), wSlot, S(42.0f) }, swapStationSlots, 32, "10", UI::TB_NUMERIC, false, !errSwapSlots.empty(), S(16.0f));
        UI::TextBox(Rectangle{ x4, curY + S(66.0f), wFee,  S(42.0f) }, swapStationFee, 32, "25000", UI::TB_NUMERIC, false, !errSwapFee.empty(), S(16.0f));

        UI::FieldError(x1, curY + S(112.0f), errSwapName);
        UI::FieldError(x2, curY + S(112.0f), errSwapAddress);
        UI::FieldError(x3, curY + S(112.0f), errSwapSlots);
        UI::FieldError(x4, curY + S(112.0f), errSwapFee);

        if (UI::Button(Rectangle{ xBtn, curY + S(66.0f), S(140.0f), S(42.0f) }, showAddSwapForm ? "Xác nhận thêm" : "Lưu cập nhật", UI::BTN_PRIMARY, false, S(15.5f))) {
            int slots = atoi(swapStationSlots);
            float fee = (float)atof(swapStationFee);
            errSwapName = (strlen(swapStationName) == 0) ? "Nhập tên tủ!" : "";
            errSwapAddress = (strlen(swapStationAddress) == 0) ? "Nhập địa chỉ!" : "";
            errSwapSlots = (slots <= 0) ? "Số ngăn > 0!" : "";
            errSwapFee = (fee <= 0.0f) ? "Phí > 0!" : "";

            if (errSwapName.empty() && errSwapAddress.empty() && errSwapSlots.empty() && errSwapFee.empty()) {
                if (showAddSwapForm) {
                    string newSwId = sm.generateNextSwapStationId();
                    sm.addSwapStation(SwapStation(newSwId, swapStationName, swapStationAddress, slots, slots, fee, 0.0f));
                    autoSave();
                    stationStatusMsg = "Thêm tủ đổi pin " + newSwId + " thành công!";
                } else {
                    sm.updateSwapStation(editSwapStationId, swapStationName, swapStationAddress, slots, fee);
                    autoSave();
                    stationStatusMsg = "Cập nhật tủ đổi pin " + editSwapStationId + " thành công!";
                }
                toast.Show(stationStatusMsg, UI::TOAST_SUCCESS);
                ClearStationForms();
            }
        }
        if (UI::Button(Rectangle{ xBtn + S(148.0f), curY + S(66.0f), S(86.0f), S(42.0f) }, "Hủy", UI::BTN_SECONDARY, false, S(15.5f))) {
            ClearStationForms();
        }
        curY += formH + S(14.0f);
    }

    // --- FORM THEM CONG SAC VAO TRAM ---
    if (showAddPortForm) {
        float formH = S(138.0f);
        Rectangle formRect = { startX, curY, contentW, formH };
        Theme::AccentCard(formRect, ACCENT, 12.0f);

        Theme::Text("THÊM CỔNG SẠC MỚI VÀO TRẠM: " + targetStationIdForPort, startX + S(22.0f), curY + S(14.0f), S(17.0f), ACCENT_TEXT, BOLD);

        UI::FieldLabel(startX + S(22.0f), curY + S(42.0f), "Loại cổng sạc", true);
        if (UI::Button(Rectangle{ startX + S(22.0f), curY + S(66.0f), S(128.0f), S(42.0f) }, "AC Standard",
                       selectedPortType == 0 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(15.0f))) {
            selectedPortType = 0;
            strcpy(newPortPower, "22");
            strcpy(newPortPrice, "3500");
        }
        if (UI::Button(Rectangle{ startX + S(156.0f), curY + S(66.0f), S(112.0f), S(42.0f) }, "DC Fast",
                       selectedPortType == 1 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(15.0f))) {
            selectedPortType = 1;
            strcpy(newPortPower, "60");
            strcpy(newPortPrice, "4500");
        }
        if (UI::Button(Rectangle{ startX + S(274.0f), curY + S(66.0f), S(145.0f), S(42.0f) }, "Supercharge",
                       selectedPortType == 2 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(15.0f))) {
            selectedPortType = 2;
            strcpy(newPortPower, "150");
            strcpy(newPortPrice, "5500");
        }

        float pwrX = startX + S(438.0f);
        float prcX = startX + S(590.0f);
        UI::FieldLabel(pwrX, curY + S(42.0f), "Công suất (kW)", true);
        UI::FieldLabel(prcX, curY + S(42.0f), "Đơn giá (đ/kWh)", true);

        UI::TextBox(Rectangle{ pwrX, curY + S(66.0f), S(138.0f), S(42.0f) }, newPortPower, 32, "22", UI::TB_NUMERIC, false, !errPortPower.empty(), S(16.0f));
        UI::TextBox(Rectangle{ prcX, curY + S(66.0f), S(150.0f), S(42.0f) }, newPortPrice, 32, "3500", UI::TB_NUMERIC, false, !errPortPrice.empty(), S(16.0f));

        UI::FieldError(pwrX, curY + S(112.0f), errPortPower);
        UI::FieldError(prcX, curY + S(112.0f), errPortPrice);

        if (UI::Button(Rectangle{ startX + contentW - S(255.0f), curY + S(66.0f), S(145.0f), S(42.0f) }, "Xác nhận thêm", UI::BTN_PRIMARY, false, S(15.5f))) {
            float pwr = (float)atof(newPortPower);
            float prc = (float)atof(newPortPrice);
            errPortPower = (pwr <= 0.0f) ? "Công suất > 0!" : "";
            errPortPrice = (prc <= 0.0f) ? "Đơn giá > 0!" : "";
            if (errPortPower.empty() && errPortPrice.empty()) {
                string portId = sm.generateNextPortId(targetStationIdForPort);
                ChargingPort cp(portId, (PortType)selectedPortType, pwr, prc, AVAILABLE, "");
                sm.addPortToStation(targetStationIdForPort, cp);
                autoSave();
                stationStatusMsg = "Thêm cổng " + portId + " vào trạm " + targetStationIdForPort + " thành công!";
                toast.Show(stationStatusMsg, UI::TOAST_SUCCESS);
                ClearStationForms();
            }
        }
        if (UI::Button(Rectangle{ startX + contentW - S(100.0f), curY + S(66.0f), S(84.0f), S(42.0f) }, "Hủy", UI::BTN_SECONDARY, false, S(15.5f))) {
            ClearStationForms();
        }
        curY += formH + S(14.0f);
    }

    // --- FORM SUA DON GIA CONG SAC ---
    if (showEditPortPriceForm) {
        float formH = S(132.0f);
        Rectangle formRect = { startX, curY, contentW, formH };
        Theme::AccentCard(formRect, SUCCESS, 12.0f);

        Theme::Text("CẬP NHẬT ĐƠN GIÁ ĐIỆN CHO CỔNG " + editPortId + " (TRẠM " + editPortStationId + ")",
                    startX + S(22.0f), curY + S(14.0f), S(17.0f), SUCCESS, BOLD);

        UI::FieldLabel(startX + S(22.0f), curY + S(42.0f), "Đơn giá điện mới (VND/kWh)", true);
        UI::TextBox(Rectangle{ startX + S(22.0f), curY + S(66.0f), S(240.0f), S(42.0f) }, editPortPriceBuf, 32, "Nhập đơn giá > 0...", UI::TB_NUMERIC, false, !errPortPrice.empty(), S(16.0f));
        UI::FieldError(startX + S(22.0f), curY + S(110.0f), errPortPrice);

        if (UI::Button(Rectangle{ startX + S(276.0f), curY + S(66.0f), S(150.0f), S(42.0f) }, "Lưu đơn giá", UI::BTN_SUCCESS, false, S(15.5f))) {
            float newPrc = (float)atof(editPortPriceBuf);
            if (newPrc <= 0.0f) {
                errPortPrice = "Đơn giá điện phải lớn hơn 0!";
            } else {
                sm.updatePortPrice(editPortStationId, editPortId, newPrc);
                autoSave();
                stationStatusMsg = "Cập nhật đơn giá cổng " + editPortId + " thành công!";
                toast.Show(stationStatusMsg, UI::TOAST_SUCCESS);
                ClearStationForms();
            }
        }
        if (UI::Button(Rectangle{ startX + S(436.0f), curY + S(66.0f), S(90.0f), S(42.0f) }, "Hủy", UI::BTN_SECONDARY, false, S(15.5f))) {
            ClearStationForms();
        }
        curY += formH + S(14.0f);
    }

    // --- VUNG CUON DANH SACH TRAM SAC & TU DOI PIN ---
    float listH = (float)GetScreenHeight() - UI::HelpBarHeight() - curY - S(14.0f);
    Rectangle viewArea = { startX, curY, contentW, listH };

    float totalContentH = S(36.0f);
    for (auto& st : sm.getStations()) {
        totalContentH += S(58.0f);
        if (st.getPorts().empty()) totalContentH += S(44.0f);
        else totalContentH += (float)st.getPorts().size() * S(48.0f);
        totalContentH += S(14.0f);
    }
    totalContentH += S(50.0f) + (float)sm.getSwapStations().size() * S(58.0f) + S(20.0f);

    UI::ScrollArea(viewArea, totalContentH, scrollAdminStations);
    float listW = contentW - S(14.0f);

    UI::BeginClip(Rectangle{ viewArea.x, viewArea.y, viewArea.width - S(10.0f), viewArea.height });
    float y = curY - scrollAdminStations;

    Theme::Text("I. Danh sách trạm sạc điện (Ô tô điện & Xe máy điện)", startX, y + S(4.0f), S(18.0f), PRIMARY, BOLD);
    y += S(32.0f);

    for (auto& st : sm.getStations()) {
        Rectangle stHeader = { startX, y, listW, S(52.0f) };
        Theme::AccentCard(stHeader, PRIMARY, 10.0f);

        float stationKWh = fmaxf(st.getTotalKWh(), sem.getStationTotalKWh(st.getStationId()));
        Theme::Text(TextFormat("[%s] %s", st.getStationId().c_str(), st.getName().c_str()),
                    startX + S(18.0f), y + S(7.0f), S(17.5f), TEXT, BOLD);
        Theme::Text(TextFormat("Địa chỉ: %s   •   Đồng hồ điện: %.2f kWh", st.getAddress().c_str(), stationKWh),
                    startX + S(18.0f), y + S(29.0f), S(14.5f), TEXT_SECONDARY, REGULAR);

        float bx = startX + listW - S(338.0f);
        if (UI::Button(Rectangle{ bx, y + S(9.0f), S(96.0f), S(34.0f) }, "Sửa trạm", UI::BTN_SECONDARY, false, S(14.5f))) {
            ClearStationForms();
            editStationId = st.getStationId();
            strncpy(editStationName, st.getName().c_str(), sizeof(editStationName) - 1);
            strncpy(editStationAddress, st.getAddress().c_str(), sizeof(editStationAddress) - 1);
            showEditStationForm = true;
            UI::FocusTextBox(editStationName);
        }
        if (UI::Button(Rectangle{ bx + S(104.0f), y + S(9.0f), S(122.0f), S(34.0f) }, "+ Thêm cổng", UI::BTN_PRIMARY, false, S(14.5f))) {
            ClearStationForms();
            targetStationIdForPort = st.getStationId();
            showAddPortForm = true;
            UI::FocusTextBox(newPortPower);
        }
        if (UI::Button(Rectangle{ bx + S(234.0f), y + S(9.0f), S(92.0f), S(34.0f) }, "Xóa trạm", UI::BTN_DANGER, false, S(14.5f))) {
            AskConfirm(CONFIRM_DELETE_STATION, "Xác nhận xóa trạm sạc",
                       "Bạn có chắc chắn muốn xóa trạm sạc [" + st.getStationId() + "] " + st.getName() + " không?",
                       "Xóa trạm", st.getStationId());
        }
        y += S(58.0f);

        if (st.getPorts().empty()) {
            Rectangle emptyPort = { startX + S(22.0f), y, listW - S(22.0f), S(38.0f) };
            Theme::RoundRect(emptyPort, S(8.0f), SURFACE_ALT);
            Theme::Text("Trạm chưa có cổng sạc nào. Nhấn '+ Thêm cổng' để bổ sung.", startX + S(36.0f), y + S(10.0f), S(15.0f), TEXT_MUTED, REGULAR);
            y += S(44.0f);
        } else {
            for (auto& p : st.getPorts()) {
                Rectangle portRow = { startX + S(22.0f), y, listW - S(22.0f), S(42.0f) };
                Theme::AccentCard(portRow, portStatusColor(p.getStatus()), 8.0f);

                string typeStr = (p.getType() == AC_STANDARD) ? "AC Standard" : ((p.getType() == DC_FAST) ? "DC Fast" : "Supercharge");
                Theme::Text(TextFormat("Cổng %s  •  %s", p.getPortId().c_str(), typeStr.c_str()),
                            portRow.x + S(18.0f), y + S(12.0f), S(16.0f), TEXT, BOLD);
                Theme::Text(TextFormat("%.1f kW   •   %s/kWh", p.getPowerKW(), formatMoney(p.getPricePerKWh()).c_str()),
                            portRow.x + S(210.0f), y + S(12.0f), S(15.5f), TEXT_SECONDARY, REGULAR);

                float pbx = portRow.x + portRow.width - S(298.0f);
                string stText = (p.getStatus() == AVAILABLE) ? "Trống" : ((p.getStatus() == OCCUPIED) ? "Đang sạc" : "Bảo trì");
                float stBadgeW = UI::BadgeWidth(stText, S(13.5f));
                drawPortStatusBadge(pbx - stBadgeW - S(14.0f), y + S(9.0f), p.getStatus());

                if (p.getStatus() != OCCUPIED) {
                    if (UI::Button(Rectangle{ pbx, y + S(5.0f), S(82.0f), S(32.0f) }, "Sửa giá", UI::BTN_SECONDARY, false, S(14.0f))) {
                        ClearStationForms();
                        editPortStationId = st.getStationId();
                        editPortId = p.getPortId();
                        snprintf(editPortPriceBuf, sizeof(editPortPriceBuf), "%.0f", p.getPricePerKWh());
                        showEditPortPriceForm = true;
                        UI::FocusTextBox(editPortPriceBuf);
                    }
                    bool isAvail = (p.getStatus() == AVAILABLE);
                    if (UI::Button(Rectangle{ pbx + S(90.0f), y + S(5.0f), S(120.0f), S(32.0f) },
                                   isAvail ? "Đặt bảo trì" : "Mở hoạt động",
                                   isAvail ? UI::BTN_WARNING : UI::BTN_SUCCESS, false, S(14.0f))) {
                        PortStatus newSt = isAvail ? MAINTENANCE : AVAILABLE;
                        sm.updatePortStatus(st.getStationId(), p.getPortId(), newSt);
                        autoSave();
                        toast.Show(string("Đã chuyển cổng ") + p.getPortId() + (isAvail ? " sang Bảo trì." : " sang Trống."), UI::TOAST_INFO);
                    }
                    if (UI::Button(Rectangle{ pbx + S(218.0f), y + S(5.0f), S(68.0f), S(32.0f) }, "Xóa", UI::BTN_DANGER, false, S(14.0f))) {
                        AskConfirm(CONFIRM_DELETE_PORT, "Xác nhận xóa cổng sạc",
                                   "Bạn có chắc chắn muốn xóa cổng sạc " + p.getPortId() + " khỏi trạm " + st.getStationId() + " không?",
                                   "Xóa cổng", st.getStationId(), p.getPortId());
                    }
                } else {
                    Theme::TextRightAligned("Đang phục vụ phiên sạc", portRow.x + portRow.width - S(16.0f), y + S(12.0f), S(15.0f), DANGER, BOLD);
                }
                y += S(48.0f);
            }
        }
        y += S(12.0f);
    }

    y += S(8.0f);
    Theme::Text("II. Danh sách tủ đổi pin nhanh (Dành riêng cho xe máy điện)", startX, y + S(4.0f), S(18.0f), VIOLET_ACCENT, BOLD);
    y += S(32.0f);

    for (auto& sw : sm.getSwapStations()) {
        int availBat = sw.getAvailableBatteries();
        Rectangle swCard = { startX, y, listW, S(52.0f) };
        Theme::AccentCard(swCard, availBat > 0 ? SUCCESS : DANGER, 10.0f);

        float sbx = startX + listW - S(315.0f);
        string batBadge = TextFormat("Pin đầy: %d/%d", availBat, sw.getTotalSlots());
        float batBadgeW = UI::BadgeWidth(batBadge, S(13.5f));
        float badgePosX = sbx - batBadgeW - S(14.0f);

        float swKWh = fmaxf(sw.getTotalKWh(), sem.getStationTotalKWh(sw.getStationId()));
        Theme::Text(TextFormat("[%s] %s", sw.getStationId().c_str(), sw.getName().c_str()),
                    startX + S(18.0f), y + S(7.0f), S(17.5f), TEXT, BOLD);
        string swSub = TextFormat("Địa chỉ: %s  •  Phí đổi: %s/lần  •  Đồng hồ: %.2f kWh",
                                  sw.getAddress().c_str(), formatMoney(sw.getSwapFee()).c_str(), swKWh);
        Theme::Text(Theme::TextFit(swSub, badgePosX - (startX + S(28.0f)), S(14.5f), REGULAR),
                    startX + S(18.0f), y + S(29.0f), S(14.5f), TEXT_SECONDARY, REGULAR);

        UI::Badge(badgePosX, y + S(13.0f), batBadge,
                  availBat > 0 ? SUCCESS : DANGER, availBat > 0 ? SUCCESS_SOFT : DANGER_SOFT, S(13.5f));
        if (UI::Button(Rectangle{ sbx, y + S(9.0f), S(112.0f), S(34.0f) }, "Nạp đầy pin", UI::BTN_SUCCESS, false, S(14.5f))) {
            sm.restockSwapStation(sw.getStationId());
            autoSave();
            stationStatusMsg = "Đã nạp đầy toàn bộ pin cho tủ " + sw.getStationId() + "!";
            toast.Show(stationStatusMsg, UI::TOAST_SUCCESS);
        }
        if (UI::Button(Rectangle{ sbx + S(120.0f), y + S(9.0f), S(90.0f), S(34.0f) }, "Sửa tủ", UI::BTN_SECONDARY, false, S(14.5f))) {
            ClearStationForms();
            editSwapStationId = sw.getStationId();
            strncpy(swapStationName, sw.getName().c_str(), sizeof(swapStationName) - 1);
            strncpy(swapStationAddress, sw.getAddress().c_str(), sizeof(swapStationAddress) - 1);
            snprintf(swapStationSlots, sizeof(swapStationSlots), "%d", sw.getTotalSlots());
            snprintf(swapStationFee, sizeof(swapStationFee), "%.0f", sw.getSwapFee());
            showEditSwapForm = true;
            UI::FocusTextBox(swapStationName);
        }
        if (UI::Button(Rectangle{ sbx + S(218.0f), y + S(9.0f), S(85.0f), S(34.0f) }, "Xóa tủ", UI::BTN_DANGER, false, S(14.5f))) {
            AskConfirm(CONFIRM_DELETE_SWAP, "Xác nhận xóa tủ đổi pin",
                       "Bạn có chắc chắn muốn xóa tủ đổi pin [" + sw.getStationId() + "] " + sw.getName() + " không?",
                       "Xóa tủ", sw.getStationId());
        }
        y += S(58.0f);
    }

    UI::EndClip();
}

// =====================================================================
// 4. ADMIN: QUAN LY KHACH HANG & PHAN LOAI XE
// =====================================================================

void AppUI::DrawAdminCustomers() {
    DrawAdminSidebar();
    DrawAdminHeader("Khách hàng", "");

    float startX = S(SIDEBAR_W) + S(26.0f);
    float contentW = (float)GetScreenWidth() - startX - S(26.0f);
    float barY = S(HEADER_H) + S(18.0f);

    float addBtnW = S(186.0f);
    float sortBtnW = S(132.0f);
    float btnGap = S(10.0f);
    float addBtnX = startX + contentW - addBtnW;
    float sort2X = addBtnX - btnGap - sortBtnW;
    float sort1X = sort2X - btnGap - sortBtnW;

    bool hasFilter = (strlen(customerSearch) > 0);
    float clearBtnW = hasFilter ? S(82.0f) : 0.0f;
    float searchW = sort1X - startX - btnGap - (hasFilter ? (clearBtnW + S(8.0f)) : 0.0f);
    if (searchW < S(180.0f)) searchW = S(180.0f);

    Rectangle searchBox = { startX, barY, searchW, S(42.0f) };
    UI::TextBox(searchBox, customerSearch, sizeof(customerSearch), "Tìm theo tên, SĐT hoặc biển số xe...", UI::TB_NONE, false, false, S(15.5f));

    if (hasFilter) {
        if (UI::Button(Rectangle{ startX + searchW + S(8.0f), barY, clearBtnW, S(42.0f) }, "Xóa lọc", UI::BTN_SECONDARY, false, S(14.5f))) {
            memset(customerSearch, 0, sizeof(customerSearch));
        }
    }

    if (UI::SortButton(Rectangle{ sort1X, barY, sortBtnW, S(42.0f) }, "Số dư tăng", customerBalanceSortState == 1 ? 1 : 0)) {
        um.sortCustomersByBalance(true);
        customerBalanceSortState = 1;
    }
    if (UI::SortButton(Rectangle{ sort2X, barY, sortBtnW, S(42.0f) }, "Số dư giảm", customerBalanceSortState == -1 ? -1 : 0)) {
        um.sortCustomersByBalance(false);
        customerBalanceSortState = -1;
    }

    if (UI::Button(Rectangle{ addBtnX, barY, addBtnW, S(42.0f) },
                   showAddCustomerForm ? "Đóng biểu mẫu" : "+ Thêm khách hàng",
                   showAddCustomerForm ? UI::BTN_SECONDARY : UI::BTN_PRIMARY, false, S(15.5f))) {
        showAddCustomerForm = !showAddCustomerForm;
        showEditCustomerForm = false;
        errCustUsername = errCustPassword = errCustName = errCustBattery = errCustBalance = "";
        customerStatusMsg = "";
        if (showAddCustomerForm) UI::FocusTextBox(newCustUsername);
    }

    float curY = barY + S(54.0f);

    // --- FORM THEM TAI KHOAN KHACH HANG MOI ---
    if (showAddCustomerForm) {
        float formH = S(254.0f);
        Rectangle formRect = { startX, curY, contentW, formH };
        Theme::AccentCard(formRect, PRIMARY, 12.0f);
        Theme::Text("THÊM TÀI KHOẢN KHÁCH HÀNG MỚI", startX + S(22.0f), curY + S(14.0f), S(17.0f), PRIMARY, BOLD);

        float colW = (contentW - S(44.0f) - S(42.0f)) / 4.0f;
        float c1 = startX + S(22.0f);
        float c2 = c1 + colW + S(14.0f);
        float c3 = c2 + colW + S(14.0f);
        float c4 = c3 + colW + S(14.0f);

        UI::FieldLabel(c1, curY + S(42.0f), "Tên đăng nhập", true);
        UI::FieldLabel(c2, curY + S(42.0f), "Mật khẩu", true);
        UI::FieldLabel(c3, curY + S(42.0f), "Họ và tên", true);
        UI::FieldLabel(c4, curY + S(42.0f), "Số điện thoại", false);

        UI::TextBox(Rectangle{ c1, curY + S(64.0f), colW, S(40.0f) }, newCustUsername, 64, "VD: khach4", UI::TB_NONE, false, !errCustUsername.empty(), S(15.5f));
        UI::TextBox(Rectangle{ c2, curY + S(64.0f), colW, S(40.0f) }, newCustPassword, 64, "Nhập mật khẩu...", UI::TB_NONE, false, !errCustPassword.empty(), S(15.5f));
        UI::TextBox(Rectangle{ c3, curY + S(64.0f), colW, S(40.0f) }, newCustName, 64, "VD: Nguyễn Văn D", UI::TB_NONE, false, !errCustName.empty(), S(15.5f));
        UI::TextBox(Rectangle{ c4, curY + S(64.0f), colW, S(40.0f) }, newCustPhone, 32, "VD: 0905123456", UI::TB_NONE, false, false, S(15.5f));

        UI::FieldError(c1, curY + S(106.0f), errCustUsername);
        UI::FieldError(c2, curY + S(106.0f), errCustPassword);
        UI::FieldError(c3, curY + S(106.0f), errCustName);

        float r2Y = curY + S(124.0f);
        UI::FieldLabel(c1, r2Y, "Biển số xe", false);
        UI::FieldLabel(c2, r2Y, "Dòng xe", false);
        UI::FieldLabel(c3, r2Y, "Pin (kWh) & Số dư (VND)", true);
        UI::FieldLabel(c4, r2Y, "Loại phương tiện", true);

        UI::TextBox(Rectangle{ c1, r2Y + S(22.0f), colW, S(40.0f) }, newCustPlate, 32, "VD: 43A-88888", UI::TB_NONE, false, false, S(15.5f));
        UI::TextBox(Rectangle{ c2, r2Y + S(22.0f), colW, S(40.0f) }, newCustCarModel, 32, "VD: VinFast VF8 / Feliz S", UI::TB_NONE, false, false, S(15.5f));

        float halfW = (colW - S(8.0f)) / 2.0f;
        UI::TextBox(Rectangle{ c3, r2Y + S(22.0f), halfW, S(40.0f) }, newCustBattery, 32, "Pin kWh", UI::TB_NUMERIC, false, !errCustBattery.empty(), S(15.5f));
        UI::TextBox(Rectangle{ c3 + halfW + S(8.0f), r2Y + S(22.0f), halfW, S(40.0f) }, newCustBalance, 32, "Số dư", UI::TB_NUMERIC, false, !errCustBalance.empty(), S(15.5f));
        UI::FieldError(c3, r2Y + S(64.0f), !errCustBattery.empty() ? errCustBattery : errCustBalance);

        float vtGap = S(6.0f);
        float vtCarW = floorf((colW - vtGap) * 0.47f);
        float vtMotoW = (colW - vtGap) - vtCarW;
        if (UI::Button(Rectangle{ c4, r2Y + S(22.0f), vtCarW, S(40.0f) }, "Ô tô điện",
                       newCustVehicleType == 0 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(13.5f))) {
            newCustVehicleType = 0;
            strcpy(newCustBattery, "80");
        }
        if (UI::Button(Rectangle{ c4 + vtCarW + vtGap, r2Y + S(22.0f), vtMotoW, S(40.0f) }, "Xe máy điện",
                       newCustVehicleType == 1 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(13.5f))) {
            newCustVehicleType = 1;
            strcpy(newCustBattery, "3.5");
        }

        float r3Y = curY + S(198.0f);
        if (UI::Button(Rectangle{ startX + contentW - S(150.0f), r3Y, S(128.0f), S(40.0f) }, "Tạo mới", UI::BTN_SUCCESS, false, S(15.0f))) {
            errCustUsername = (strlen(newCustUsername) == 0) ? "Nhập tài khoản!" : (um.usernameExists(newCustUsername) ? "Đã tồn tại!" : "");
            errCustPassword = (strlen(newCustPassword) == 0) ? "Nhập mật khẩu!" : "";
            errCustName     = (strlen(newCustName) == 0) ? "Nhập họ tên!" : "";
            float bat = (float)atof(newCustBattery);
            float bal = (float)atof(newCustBalance);
            errCustBattery  = (bat <= 0.0f) ? "Pin > 0!" : "";
            errCustBalance  = (bal < 0.0f) ? "Số dư >= 0!" : "";

            if (errCustUsername.empty() && errCustPassword.empty() && errCustName.empty() && errCustBattery.empty() && errCustBalance.empty()) {
                string nextId = um.generateNextCustomerId();
                Customer c(nextId, newCustUsername, newCustPassword, newCustName,
                           newCustPhone, newCustPlate, newCustCarModel, bat, bal, 30.0f,
                           (VehicleType)newCustVehicleType);
                um.addCustomer(c);
                autoSave();
                customerStatusMsg = "Tạo tài khoản " + string(newCustUsername) + " (Mã: " + nextId + ") thành công!";
                toast.Show(customerStatusMsg, UI::TOAST_SUCCESS);
                showAddCustomerForm = false;
                memset(newCustUsername, 0, sizeof(newCustUsername));
                memset(newCustPassword, 0, sizeof(newCustPassword));
                memset(newCustName, 0, sizeof(newCustName));
                memset(newCustPhone, 0, sizeof(newCustPhone));
                memset(newCustPlate, 0, sizeof(newCustPlate));
                memset(newCustCarModel, 0, sizeof(newCustCarModel));
            }
        }
        curY += formH + S(14.0f);
    }

    // --- FORM SUA THONG TIN KHACH HANG ---
    if (showEditCustomerForm) {
        float formH = S(205.0f);
        Rectangle formRect = { startX, curY, contentW, formH };
        Theme::AccentCard(formRect, INFO, 12.0f);
        Theme::Text("CHỈNH SỬA THÔNG TIN KHÁCH HÀNG: " + editCustId, startX + S(22.0f), curY + S(14.0f), S(17.0f), INFO, BOLD);

        float colW = (contentW - S(44.0f) - S(42.0f)) / 4.0f;
        float c1 = startX + S(22.0f);
        float c2 = c1 + colW + S(14.0f);
        float c3 = c2 + colW + S(14.0f);
        float c4 = c3 + colW + S(14.0f);

        UI::FieldLabel(c1, curY + S(42.0f), "Họ và tên", true);
        UI::FieldLabel(c2, curY + S(42.0f), "Số điện thoại", false);
        UI::FieldLabel(c3, curY + S(42.0f), "Mật khẩu mới (để trống nếu giữ)", false);
        UI::FieldLabel(c4, curY + S(42.0f), "Biển số xe", false);

        UI::TextBox(Rectangle{ c1, curY + S(64.0f), colW, S(40.0f) }, editCustName, 64, "Họ tên...", UI::TB_NONE, false, !errCustName.empty(), S(15.5f));
        UI::TextBox(Rectangle{ c2, curY + S(64.0f), colW, S(40.0f) }, editCustPhone, 32, "Số điện thoại...", UI::TB_NONE, false, false, S(15.5f));
        UI::TextBox(Rectangle{ c3, curY + S(64.0f), colW, S(40.0f) }, editCustPassword, 64, "Mật khẩu mới...", UI::TB_NONE, false, false, S(15.5f));
        UI::TextBox(Rectangle{ c4, curY + S(64.0f), colW, S(40.0f) }, editCustPlate, 32, "Biển số...", UI::TB_NONE, false, false, S(15.5f));
        UI::FieldError(c1, curY + S(106.0f), errCustName);

        float r2Y = curY + S(122.0f);
        UI::FieldLabel(c1, r2Y, "Dòng xe", false);
        UI::FieldLabel(c2, r2Y, "Pin tối đa (kWh) & % Pin", true);
        UI::FieldLabel(c3, r2Y, "Loại phương tiện", true);

        UI::TextBox(Rectangle{ c1, r2Y + S(22.0f), colW, S(40.0f) }, editCustCarModel, 32, "Dòng xe...", UI::TB_NONE, false, false, S(15.5f));
        float halfW = (colW - S(8.0f)) / 2.0f;
        UI::TextBox(Rectangle{ c2, r2Y + S(22.0f), halfW, S(40.0f) }, editCustBattery, 32, "kWh", UI::TB_NUMERIC, false, false, S(15.5f));
        UI::TextBox(Rectangle{ c2 + halfW + S(8.0f), r2Y + S(22.0f), halfW, S(40.0f) }, editCustBatPct, 32, "%", UI::TB_NUMERIC, false, false, S(15.5f));

        float evtGap = S(6.0f);
        float evtCarW = floorf((colW - evtGap) * 0.47f);
        float evtMotoW = (colW - evtGap) - evtCarW;
        if (UI::Button(Rectangle{ c3, r2Y + S(22.0f), evtCarW, S(40.0f) }, "Ô tô điện",
                       editCustVehicleType == 0 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(13.5f))) {
            editCustVehicleType = 0;
        }
        if (UI::Button(Rectangle{ c3 + evtCarW + evtGap, r2Y + S(22.0f), evtMotoW, S(40.0f) }, "Xe máy điện",
                       editCustVehicleType == 1 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(13.5f))) {
            editCustVehicleType = 1;
        }

        float actGap = S(8.0f);
        float saveW = floorf((colW - actGap) * 0.62f);
        float cancelW = (colW - actGap) - saveW;
        if (UI::Button(Rectangle{ c4, r2Y + S(22.0f), saveW, S(40.0f) }, "Lưu thay đổi", UI::BTN_PRIMARY, false, S(14.5f))) {
            if (strlen(editCustName) == 0) {
                errCustName = "Họ tên không được để trống!";
            } else {
                float cap = (float)atof(editCustBattery);
                if (cap <= 0.0f) cap = (editCustVehicleType == 1) ? 3.5f : 75.0f;
                float pct = (float)atof(editCustBatPct);
                if (pct < 0.0f) pct = 0.0f;
                if (pct > 100.0f) pct = 100.0f;

                if (um.updateCustomer(editCustId, editCustName, editCustPhone, editCustPlate, editCustCarModel, cap, pct, editCustPassword, editCustVehicleType)) {
                    autoSave();
                    customerStatusMsg = "Cập nhật thông tin khách hàng " + editCustId + " thành công!";
                    toast.Show(customerStatusMsg, UI::TOAST_SUCCESS);
                    showEditCustomerForm = false;
                }
            }
        }
        if (UI::Button(Rectangle{ c4 + saveW + actGap, r2Y + S(22.0f), cancelW, S(40.0f) }, "Hủy", UI::BTN_SECONDARY, false, S(14.5f))) {
            showEditCustomerForm = false;
        }
        curY += formH + S(14.0f);
    }

    // --- BANG DANH SACH KHACH HANG ---
    float tableH = (float)GetScreenHeight() - UI::HelpBarHeight() - curY - S(14.0f);
    string kw = customerSearch;

    MyVector<Customer*> matched;
    for (auto& c : um.getCustomers()) {
        if (!kw.empty()) {
            if (!Algorithm::containsText(c.getName(), kw) &&
                !Algorithm::containsText(c.getPhone(), kw) &&
                !Algorithm::containsText(c.getLicensePlate(), kw) &&
                !Algorithm::containsText(c.getId(), kw)) {
                continue;
            }
        }
        matched.push_back(&c);
    }

    const UI::TableColumn cols[] = {
        { "Mã KH",              0.58f, false },
        { "Họ và tên",          1.38f, false },
        { "Số điện thoại",      1.08f, false },
        { "Biển số",            0.96f, false },
        { "Phương tiện & Pin",  2.48f, false },
        { "Số dư ví",           1.32f, true  },
        { "Thao tác",           2.20f, false }
    };
    UI::Table tbl(Rectangle{ startX, curY, contentW, tableH }, cols, 7, S(48.0f));
    tbl.SetSortIndicator(5, customerBalanceSortState);
    tbl.Begin((int)matched.size(), scrollAdminCustomers);

    if (matched.empty()) {
        tbl.EmptyMessage("Không tìm thấy khách hàng nào phù hợp với từ khóa.");
    } else {
        for (int r = tbl.FirstVisibleRow(); r <= tbl.LastVisibleRow(); ++r) {
            Customer* c = matched[(size_t)r];

            tbl.Cell(r, 0, c->getId(), PRIMARY, BOLD);
            tbl.Cell(r, 1, c->getName(), TEXT, BOLD);
            tbl.Cell(r, 2, c->getPhone(), TEXT_SECONDARY, REGULAR);
            tbl.Cell(r, 3, c->getLicensePlate(), TEXT, REGULAR);

            Rectangle vehCell = tbl.CellRect(r, 4);
            bool isMoto = (c->getVehicleType() == VEHICLE_MOTORBIKE);
            float bw = UI::Badge(vehCell.x, vehCell.y + S(12.0f), c->getVehicleTypeName(),
                                 isMoto ? VIOLET_ACCENT : INFO, isMoto ? VIOLET_SOFT : INFO_SOFT, S(12.5f));
            string modelInfo = TextFormat("%s (%.1fkWh)", c->getCarModel().c_str(), c->getBatteryCapacity());
            Theme::Text(Theme::TextFit(modelInfo, vehCell.width - bw - S(6.0f), S(14.5f)),
                        vehCell.x + bw + S(2.0f), vehCell.y + S(15.5f), S(14.5f), TEXT_SECONDARY, REGULAR);

            tbl.Cell(r, 5, formatMoney(c->getBalance()), SUCCESS, BOLD);

            Rectangle actCell = tbl.CellRect(r, 6);
            float bGap = S(5.0f);
            float availW = actCell.width - S(6.0f) - 2.0f * bGap;
            float wNap = floorf(availW * 0.44f);
            float wSua = floorf(availW * 0.28f);
            float wXoa = availW - wNap - wSua;
            float ax = actCell.x + S(2.0f);
            float ay = actCell.y + S(7.0f);
            if (UI::Button(Rectangle{ ax, ay, wNap, S(34.0f) }, "+ Nạp tiền", UI::BTN_SUCCESS, false, S(13.5f))) {
                showTopupModal = true;
                topupTargetCustomerId = c->getId();
                adminTopupMsg = "";
                strcpy(adminTopupAmount, "100000");
                UI::FocusTextBox(adminTopupAmount);
            }
            if (UI::Button(Rectangle{ ax + wNap + bGap, ay, wSua, S(34.0f) }, "Sửa", UI::BTN_SECONDARY, false, S(13.5f))) {
                editCustId = c->getId();
                strncpy(editCustName, c->getName().c_str(), sizeof(editCustName) - 1);
                strncpy(editCustPhone, c->getPhone().c_str(), sizeof(editCustPhone) - 1);
                strncpy(editCustPlate, c->getLicensePlate().c_str(), sizeof(editCustPlate) - 1);
                strncpy(editCustCarModel, c->getCarModel().c_str(), sizeof(editCustCarModel) - 1);
                snprintf(editCustBattery, sizeof(editCustBattery), "%.1f", c->getBatteryCapacity());
                snprintf(editCustBatPct, sizeof(editCustBatPct), "%.0f", c->getBatteryPercent());
                editCustVehicleType = (int)c->getVehicleType();
                memset(editCustPassword, 0, sizeof(editCustPassword));
                errCustName = "";
                showEditCustomerForm = true;
                showAddCustomerForm = false;
                UI::FocusTextBox(editCustName);
            }
            if (UI::Button(Rectangle{ ax + wNap + wSua + 2.0f * bGap, ay, wXoa, S(34.0f) }, "Xóa", UI::BTN_DANGER, false, S(13.5f))) {
                AskConfirm(CONFIRM_DELETE_CUSTOMER, "Xác nhận xóa khách hàng",
                           "Bạn có chắc chắn muốn xóa tài khoản khách hàng [" + c->getId() + "] " + c->getName() + " không?",
                           "Xóa khách hàng", c->getId());
            }
        }
    }
    tbl.End();
}

// =====================================================================
// MODAL HOP THOAI NAP TIEN CHO KHACH HANG
// =====================================================================

void AppUI::DrawAdminTopupModal() {
    Customer* c = um.getCustomerById(topupTargetCustomerId);
    if (!c) {
        showTopupModal = false;
        return;
    }

    Rectangle body = UI::ModalPanel("NẠP TIỀN VÀO VÍ KHÁCH HÀNG", S(520.0f), S(395.0f), PRIMARY);

    Theme::Text(TextFormat("Khách hàng: %s  (Mã: %s)", c->getName().c_str(), c->getId().c_str()),
                body.x, body.y, S(17.0f), TEXT, BOLD);
    Theme::Text(TextFormat("Số dư hiện tại: %s", formatMoney(c->getBalance()).c_str()),
                body.x, body.y + S(28.0f), S(18.0f), SUCCESS, BOLD);

    UI::FieldLabel(body.x, body.y + S(64.0f), "Chọn nhanh mệnh giá nạp", false);
    float qW = (body.width - S(30.0f)) / 4.0f;
    float qY = body.y + S(88.0f);

    const float quickVals[4] = { 50000.0f, 100000.0f, 200000.0f, 500000.0f };
    const char* quickLabels[4] = { "+ 50.000", "+ 100.000", "+ 200.000", "+ 500.000" };
    for (int i = 0; i < 4; ++i) {
        if (UI::Button(Rectangle{ body.x + i * (qW + S(10.0f)), qY, qW, S(40.0f) }, quickLabels[i], UI::BTN_SECONDARY, false, S(15.0f))) {
            um.topupCustomerBalance(c->getId(), quickVals[i]);
            autoSave();
            adminTopupMsg = "Đã nạp thành công " + formatMoney(quickVals[i]) + "!";
            toast.Show(adminTopupMsg, UI::TOAST_SUCCESS);
        }
    }

    UI::FieldLabel(body.x, body.y + S(144.0f), "Hoặc nhập số tiền tùy ý (VND)", true);
    Rectangle topupBox = { body.x, body.y + S(168.0f), body.width - S(155.0f), S(44.0f) };
    bool enterTopup = UI::TextBox(topupBox, adminTopupAmount, sizeof(adminTopupAmount), "Nhập số tiền (VD: 100000)...", UI::TB_NUMERIC, false, false, S(16.5f));

    if (enterTopup || UI::Button(Rectangle{ body.x + body.width - S(145.0f), body.y + S(168.0f), S(145.0f), S(44.0f) }, "Xác nhận nạp", UI::BTN_SUCCESS, false, S(15.5f))) {
        float val = (float)atof(adminTopupAmount);
        if (val > 0.0f) {
            um.topupCustomerBalance(c->getId(), val);
            autoSave();
            adminTopupMsg = "Đã nạp thành công " + formatMoney(val) + "!";
            toast.Show(adminTopupMsg, UI::TOAST_SUCCESS);
        } else {
            adminTopupMsg = "Vui lòng nhập số tiền hợp lệ lớn hơn 0!";
        }
    }

    if (!adminTopupMsg.empty()) {
        bool ok = (adminTopupMsg.find("thành công") != string::npos);
        Theme::Text(adminTopupMsg, body.x, body.y + S(222.0f), S(15.5f), ok ? SUCCESS : DANGER, BOLD);
    }

    if (UI::Button(Rectangle{ body.x + (body.width - S(170.0f)) / 2.0f, body.y + body.height - S(42.0f), S(170.0f), S(42.0f) },
                   "Hoàn tất / Đóng", UI::BTN_PRIMARY, false, S(16.0f)) || IsKeyPressed(KEY_ESCAPE)) {
        showTopupModal = false;
        adminTopupMsg = "";
    }
}

// =====================================================================
// 5. ADMIN: LICH SU HOA DON TOAN HE THONG
// =====================================================================

void AppUI::DrawAdminInvoices() {
    DrawAdminSidebar();
    DrawAdminHeader("Hóa đơn & Thanh toán", "");

    float startX = S(SIDEBAR_W) + S(26.0f);
    float contentW = (float)GetScreenWidth() - startX - S(26.0f);
    float barY = S(HEADER_H) + S(18.0f);

    int smode = sem.getInvoiceSortMode();
    float btnW = S(114.0f);
    float sx = startX + contentW - 4.0f * btnW - 3.0f * S(8.0f);

    bool hasInvFilter = (strlen(invoiceSearch) > 0);
    float clearInvW = hasInvFilter ? S(80.0f) : 0.0f;
    float invSearchW = sx - startX - S(10.0f) - (hasInvFilter ? (clearInvW + S(8.0f)) : 0.0f);
    if (invSearchW < S(180.0f)) invSearchW = S(180.0f);

    Rectangle invSearchBox = { startX, barY, invSearchW, S(42.0f) };
    UI::TextBox(invSearchBox, invoiceSearch, sizeof(invoiceSearch), "Lọc theo mã HĐ, khách hàng hoặc trạm...", UI::TB_NONE, false, false, S(15.5f));

    if (hasInvFilter) {
        if (UI::Button(Rectangle{ startX + invSearchW + S(8.0f), barY, clearInvW, S(42.0f) }, "Xóa lọc", UI::BTN_SECONDARY, false, S(14.5f))) {
            memset(invoiceSearch, 0, sizeof(invoiceSearch));
        }
    }

    if (UI::SortButton(Rectangle{ sx, barY, btnW, S(42.0f) }, "Tiền tăng", smode == 1 ? 1 : 0)) {
        sem.sortInvoicesByAmount(true);
    }
    if (UI::SortButton(Rectangle{ sx + (btnW + S(8.0f)), barY, btnW, S(42.0f) }, "Tiền giảm", smode == 2 ? -1 : 0)) {
        sem.sortInvoicesByAmount(false);
    }
    if (UI::SortButton(Rectangle{ sx + 2.0f * (btnW + S(8.0f)), barY, btnW, S(42.0f) }, "Mới nhất", smode == 4 ? -1 : 0)) {
        sem.sortInvoicesByDate(false);
    }
    if (UI::SortButton(Rectangle{ sx + 3.0f * (btnW + S(8.0f)), barY, btnW, S(42.0f) }, "Cũ nhất", smode == 3 ? 1 : 0)) {
        sem.sortInvoicesByDate(true);
    }

    float tableY = barY + S(54.0f);
    float tableH = (float)GetScreenHeight() - UI::HelpBarHeight() - tableY - S(14.0f);

    string kw = invoiceSearch;
    MyVector<Invoice> invs = sem.getInvoicesForDisplay();

    struct InvRow {
        Invoice inv;
        string custDisplay;
        string stDisplay;
        float kwh;
    };
    MyVector<InvRow> rows;

    for (size_t i = 0; i < invs.size(); ++i) {
        auto& inv = invs[i];
        Customer* cust = um.getCustomerById(inv.getCustomerId());
        string custDisplay = cust ? (inv.getCustomerId() + " - " + cust->getName()) : inv.getCustomerId();

        ChargingSession* ses = sem.getSessionById(inv.getSessionId());
        string stId = ses ? ses->getStationId() : "";
        string pId = ses ? ses->getPortId() : "";
        float kwh = ses ? ses->getEnergyKWh() : 0.0f;
        ChargingStation* st = (!stId.empty()) ? sm.getStationById(stId) : nullptr;
        SwapStation* sw = (!stId.empty() && !st) ? sm.getSwapStationById(stId) : nullptr;
        string stName = st ? st->getName() : (sw ? sw->getName() : "");
        string stDisplay = !stName.empty() ? (stId + " (" + stName + " - " + pId + ")") : (stId + " " + pId);

        if (!kw.empty()) {
            if (!Algorithm::containsText(inv.getInvoiceId(), kw) &&
                !Algorithm::containsText(custDisplay, kw) &&
                !Algorithm::containsText(stDisplay, kw)) {
                continue;
            }
        }
        InvRow item = { inv, custDisplay, stDisplay, kwh };
        rows.push_back(item);
    }

    const UI::TableColumn cols[] = {
        { "Mã hóa đơn",           1.2f, false },
        { "Khách hàng",           1.6f, false },
        { "Trạm sạc / Tủ đổi pin", 2.4f, false },
        { "Điện năng",            1.0f, true  },
        { "Tổng tiền (VND)",      1.3f, true  },
        { "Thời gian lập",        1.4f, true  }
    };
    UI::Table tbl(Rectangle{ startX, tableY, contentW, tableH }, cols, 6, S(48.0f));
    if (smode == 1 || smode == 2) tbl.SetSortIndicator(4, smode == 1 ? 1 : -1);
    else if (smode == 3 || smode == 4) tbl.SetSortIndicator(5, smode == 3 ? 1 : -1);

    tbl.Begin((int)rows.size(), scrollAdminInvoices);
    if (rows.empty()) {
        tbl.EmptyMessage("Không tìm thấy hóa đơn nào phù hợp trong hệ thống.");
    } else {
        for (int r = tbl.FirstVisibleRow(); r <= tbl.LastVisibleRow(); ++r) {
            auto& item = rows[(size_t)r];
            tbl.Cell(r, 0, item.inv.getInvoiceId(), PRIMARY, BOLD);
            tbl.Cell(r, 1, item.custDisplay, TEXT, REGULAR);
            tbl.Cell(r, 2, item.stDisplay, TEXT_SECONDARY, REGULAR);
            tbl.Cell(r, 3, TextFormat("%.2f kWh", item.kwh), VIOLET_ACCENT, BOLD);
            tbl.Cell(r, 4, formatMoney(item.inv.getTotalAmount()), SUCCESS, BOLD);
            tbl.Cell(r, 5, formatTime(item.inv.getDate()), TEXT_SECONDARY, REGULAR);
        }
    }
    tbl.End();
}
