#include "UIAdmin.h"
#include "UIMap.h"
#include <cstring>
#include <algorithm>
#include <ctime>
#include <cmath>
#include <cstdlib>

using namespace std;
using namespace Theme;
using namespace UIHelpers;

// =====================================================================
// CÀI ĐẶT CÁC LỚP MÀN HÌNH ĐA HÌNH CỦA PHÂN HỆ QUẢN TRỊ VIÊN (ISCREEN)
// =====================================================================

/**
 * @brief Chức năng: Khởi tạo màn hình cơ sở AdminScreenBase.
 *        Nhiệm vụ: Lưu tham chiếu AppUI để các lớp con dùng chung thao tác chuyển màn hình.
 */
AdminScreenBase::AdminScreenBase(AppUI& a) : app(a) {}

/**
 * @brief Chức năng: Xử lý bộ phím tắt chung F1-F5 và F10 cho toàn bộ phân hệ Quản trị viên.
 *        Nhiệm vụ: Chuyển đổi nhanh giữa 5 màn hình quản trị hoặc mở hộp thoại xác nhận Đăng xuất.
 */
void AdminScreenBase::handleShortcuts() {
    if (IsKeyPressed(KEY_F1)) {
        app.currentState = STATE_ADMIN_DASHBOARD;
        UI::ResetFocus();
    } else if (IsKeyPressed(KEY_F2)) {
        app.currentState = STATE_ADMIN_STATIONS;
        app.ClearStationForms();
        app.stationStatusMsg = "";
        UI::ResetFocus();
    } else if (IsKeyPressed(KEY_F3)) {
        app.currentState = STATE_ADMIN_MAP;
        UI::ResetFocus();
    } else if (IsKeyPressed(KEY_F4)) {
        app.currentState = STATE_ADMIN_CUSTOMERS;
        app.showAddCustomerForm = false;
        app.showEditCustomerForm = false;
        app.customerStatusMsg = "";
        UI::ResetFocus();
    } else if (IsKeyPressed(KEY_F5)) {
        app.currentState = STATE_ADMIN_INVOICES;
        UI::ResetFocus();
    } else if (IsKeyPressed(KEY_F10)) {
        app.AskConfirm(AppUI::CONFIRM_LOGOUT, "Xác nhận đăng xuất",
                       "Bạn có chắc chắn muốn đăng xuất khỏi tài khoản Quản trị viên không?",
                       "Đăng xuất");
    }
}

/**
 * @brief Chức năng: Trả về chuỗi gợi ý phím tắt chung cho các màn hình Quản trị viên.
 *        Nhiệm vụ: Hiển thị hướng dẫn điều hướng 2D, cuộn trang và chuyển mục F1-F5/F10.
 */
string AdminScreenBase::getHelpText() const {
    return "↑↓←→ / Tab: Di chuyển  •  Enter/Space: Chọn  •  PgUp/PgDn: Cuộn  •  F1-F5: Chuyển mục  •  F10: Đăng xuất  •  Esc: Đóng form";
}

/**
 * @brief Chức năng: Khởi tạo màn hình Tổng quan Dashboard.
 *        Nhiệm vụ: Truyền tham chiếu AppUI lên AdminScreenBase.
 */
AdminDashboardScreen::AdminDashboardScreen(AppUI& a) : AdminScreenBase(a) {}

/**
 * @brief Chức năng: Vẽ màn hình Tổng quan Quản trị viên.
 *        Nhiệm vụ: Gọi UIAdmin::DrawDashboard(app).
 */
void AdminDashboardScreen::draw() {
    UIAdmin::DrawDashboard(app);
}

/**
 * @brief Chức năng: Khởi tạo màn hình Quản lý Trạm sạc & Tủ đổi pin.
 *        Nhiệm vụ: Truyền tham chiếu AppUI lên AdminScreenBase.
 */
AdminStationsScreen::AdminStationsScreen(AppUI& a) : AdminScreenBase(a) {}

/**
 * @brief Chức năng: Vẽ màn hình Quản lý Trạm sạc & Tủ đổi pin.
 *        Nhiệm vụ: Gọi UIAdmin::DrawStations(app).
 */
void AdminStationsScreen::draw() {
    UIAdmin::DrawStations(app);
}

/**
 * @brief Chức năng: Xử lý phím tắt riêng cho màn hình Quản lý Trạm sạc.
 *        Nhiệm vụ: Kế thừa phím tắt Admin và bổ sung phím Esc để đóng nhanh các biểu mẫu đang mở.
 */
void AdminStationsScreen::handleShortcuts() {
    AdminScreenBase::handleShortcuts();
    if (IsKeyPressed(KEY_ESCAPE) &&
        (app.showAddStationForm || app.showEditStationForm || app.showAddSwapForm ||
         app.showEditSwapForm || app.showAddPortForm || app.showEditPortPriceForm)) {
        app.ClearStationForms();
        UI::ResetFocus();
    }
}

/**
 * @brief Chức năng: Khởi tạo màn hình Quản lý Khách hàng.
 *        Nhiệm vụ: Truyền tham chiếu AppUI lên AdminScreenBase.
 */
AdminCustomersScreen::AdminCustomersScreen(AppUI& a) : AdminScreenBase(a) {}

/**
 * @brief Chức năng: Vẽ màn hình Quản lý Khách hàng.
 *        Nhiệm vụ: Gọi UIAdmin::DrawCustomers(app).
 */
void AdminCustomersScreen::draw() {
    UIAdmin::DrawCustomers(app);
}

/**
 * @brief Chức năng: Xử lý phím tắt riêng cho màn hình Quản lý Khách hàng.
 *        Nhiệm vụ: Kế thừa phím tắt Admin và bổ sung Esc để đóng form thêm/sửa khách hàng.
 */
void AdminCustomersScreen::handleShortcuts() {
    AdminScreenBase::handleShortcuts();
    if (IsKeyPressed(KEY_ESCAPE) && (app.showAddCustomerForm || app.showEditCustomerForm)) {
        app.showAddCustomerForm = false;
        app.showEditCustomerForm = false;
        UI::ResetFocus();
    }
}

/**
 * @brief Chức năng: Khởi tạo màn hình Quản lý Hóa đơn.
 *        Nhiệm vụ: Truyền tham chiếu AppUI lên AdminScreenBase.
 */
AdminInvoicesScreen::AdminInvoicesScreen(AppUI& a) : AdminScreenBase(a) {}

/**
 * @brief Chức năng: Vẽ màn hình Quản lý Hóa đơn & Thanh toán.
 *        Nhiệm vụ: Gọi UIAdmin::DrawInvoices(app).
 */
void AdminInvoicesScreen::draw() {
    UIAdmin::DrawInvoices(app);
}

// =====================================================================
// SIDEBAR & HEADER CHUNG CHO QUẢN TRỊ VIÊN
// =====================================================================

/**
 * @brief Chức năng: Vẽ thanh điều hướng bên trái (Sidebar) của Quản trị viên.
 *        Nhiệm vụ: Hiển thị thương hiệu và 5 mục chuyển trang quản trị.
 */
void UIAdmin::DrawSidebar(AppUI& app) {
    float sideW = S(SIDEBAR_W);
    float screenH = (float)GetScreenHeight() - UI::HelpBarHeight();

    DrawRectangle(0, 0, (int)sideW, (int)screenH, SIDEBAR);

    Theme::Text("EVC BÁCH KHOA", S(22.0f), S(24.0f), S(20.0f), WHITE, BOLD);
    Theme::Text("54 Nguyễn Lương Bằng, ĐN", S(22.0f), S(50.0f), S(13.0f), Color{ 120, 138, 165, 255 }, REGULAR);
    DrawRectangle((int)S(18.0f), (int)S(82.0f), (int)(sideW - S(36.0f)), 1, Color{ 30, 41, 59, 255 });

    float navY = S(100.0f);
    float navH = S(44.0f);
    float navGap = S(8.0f);
    float padX = S(16.0f);

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Tổng quan", app.currentState == STATE_ADMIN_DASHBOARD)) {
        app.currentState = STATE_ADMIN_DASHBOARD;
    }
    navY += navH + navGap;

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Trạm sạc & Đổi pin", app.currentState == STATE_ADMIN_STATIONS)) {
        app.currentState = STATE_ADMIN_STATIONS;
        app.ClearStationForms();
        app.stationStatusMsg = "";
    }
    navY += navH + navGap;

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Bản đồ trạm sạc", app.currentState == STATE_ADMIN_MAP)) {
        app.currentState = STATE_ADMIN_MAP;
    }
    navY += navH + navGap;

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Khách hàng", app.currentState == STATE_ADMIN_CUSTOMERS)) {
        app.currentState = STATE_ADMIN_CUSTOMERS;
        app.showAddCustomerForm = false;
        app.showEditCustomerForm = false;
        app.customerStatusMsg = "";
    }
    navY += navH + navGap;

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Hóa đơn & TT", app.currentState == STATE_ADMIN_INVOICES)) {
        app.currentState = STATE_ADMIN_INVOICES;
    }
}

/**
 * @brief Chức năng: Vẽ thanh tiêu đề (Header) cho các màn hình Quản trị viên.
 *        Nhiệm vụ: Hiển thị tên màn hình, tên tài khoản Admin, huy hiệu Quản lý và nút Đăng xuất.
 */
void UIAdmin::DrawHeader(AppUI& app, const string& pageTitle, const string& subtitle) {
    (void)subtitle;
    float startX = S(SIDEBAR_W);
    float headerW = (float)GetScreenWidth() - startX;
    float headerH = S(HEADER_H);

    DrawRectangle((int)startX, 0, (int)headerW, (int)headerH, SURFACE);
    DrawRectangle((int)startX, (int)headerH - 1, (int)headerW, 1, BORDER_SOFT);

    Theme::Text(pageTitle, startX + S(28.0f), (headerH - S(23.0f)) / 2.0f - 1.0f, S(23.0f), TEXT, BOLD);

    User* u = app.um.getLoggedInUser();
    string uname = u ? ("Quản trị viên (" + u->getUsername() + ")") : "Quản trị viên";
    float rightEdge = (float)GetScreenWidth() - S(28.0f);

    float btnW = S(112.0f);
    float btnH = S(38.0f);
    Rectangle logoutBtn = { rightEdge - btnW, (headerH - btnH) / 2.0f, btnW, btnH };
    if (UI::Button(logoutBtn, "Đăng xuất", UI::BTN_SECONDARY, false, S(15.5f))) {
        app.AskConfirm(AppUI::CONFIRM_LOGOUT, "Xác nhận đăng xuất",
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
// MÀN HÌNH TỔNG QUAN (ADMIN DASHBOARD)
// =====================================================================

/**
 * @brief Chức năng: Vẽ màn hình Tổng quan (Dashboard) cho Quản trị viên.
 *        Nhiệm vụ: Hiển thị 4 thẻ chỉ số chính (cổng trống, đang sạc, khách hàng, doanh thu)
 *        và lưới 4 cột theo dõi trạng thái từng cổng sạc và tủ đổi pin.
 */
void UIAdmin::DrawDashboard(AppUI& app) {
    DrawSidebar(app);
    DrawHeader(app, "Tổng quan", "");

    float startX = S(SIDEBAR_W) + S(26.0f);
    float contentW = (float)GetScreenWidth() - startX - S(26.0f);
    float topY = S(HEADER_H) + S(22.0f);

    int totalPorts = app.sm.getTotalPorts();
    int avail = app.sm.getPortsByStatus(AVAILABLE);
    int occ = app.sm.getPortsByStatus(OCCUPIED);
    int totalCust = (int)app.um.getCustomers().size();
    float revenue = app.sem.getTotalRevenue();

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

    float secY = topY + cardH + S(26.0f);
    Theme::Text("Trạng thái cổng sạc & tủ đổi pin hiện tại", startX, secY, S(20.5f), TEXT, BOLD);

    float legX = startX + S(415.0f);
    float legY = secY + S(3.0f);
    legX += UI::LegendDot(legX, legY, SUCCESS, "Trống", 15.5f);
    legX += UI::LegendDot(legX, legY, DANGER, "Đang sạc", 15.5f);
    UI::LegendDot(legX, legY, WARNING, "Bảo trì", 15.5f);

    float gridY = secY + S(38.0f);
    float gridH = (float)GetScreenHeight() - UI::HelpBarHeight() - gridY - S(14.0f);
    Rectangle viewArea = { startX, gridY, contentW, gridH };

    /**
     * @struct GridTile
     * @brief Chức năng: Lưu thông tin hiển thị của một ô trạng thái trong lưới Dashboard.
     *        Nhiệm vụ: Chuẩn hóa dữ liệu giữa cổng sạc và tủ đổi pin trước khi vẽ lưới 4 cột.
     */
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

    for (auto& st : app.sm.getStations()) {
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
                ChargingSession* ses = app.sem.getSessionById(p.getCurrentSessionId());
                Customer* cust = ses ? app.um.getCustomerById(ses->getCustomerId()) : nullptr;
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

    for (auto& sw : app.sm.getSwapStations()) {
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

    UI::ScrollArea(viewArea, totalH, app.scrollAdminDashboard);
    float usableW = contentW - ((totalH > gridH) ? S(14.0f) : 0.0f);
    float tileW = (usableW - (cols - 1) * tileGap) / (float)cols;

    UI::BeginClip(viewArea);
    for (int i = 0; i < (int)tiles.size(); ++i) {
        int r = i / cols;
        int c = i % cols;
        float tx = startX + c * (tileW + tileGap);
        float ty = gridY + r * (tileH + tileGap) - app.scrollAdminDashboard;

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
// MÀN HÌNH QUẢN LÝ TRẠM SẠC ĐIỆN & TỦ ĐỔI PIN XE MÁY
// =====================================================================

/**
 * @brief Chức năng: Vẽ và xử lý toàn bộ nghiệp vụ Quản lý Trạm sạc, Cổng sạc và Tủ đổi pin.
 *        Nhiệm vụ: Hỗ trợ thêm/sửa/xóa trạm gắn tọa độ bản đồ, thêm/sửa giá/bảo trì/xóa cổng sạc,
 *        nạp đầy pin và sửa/xóa tủ đổi pin rồi tự động lưu xuống tệp CSV.
 */
void UIAdmin::DrawStations(AppUI& app) {
    DrawSidebar(app);
    DrawHeader(app, "Trạm sạc & Tủ đổi pin", "");

    float startX = S(SIDEBAR_W) + S(26.0f);
    float contentW = (float)GetScreenWidth() - startX - S(26.0f);
    float barY = S(HEADER_H) + S(18.0f);

    float btnW = S(172.0f);
    float btnH = S(42.0f);
    float btnGap = S(10.0f);
    float addStX = startX + contentW - btnW;
    float addSwX = addStX - btnGap - btnW;

    string sysSummary = TextFormat("Đang vận hành: %d Trạm (%d Cổng) • %d Tủ pin",
                                   app.sm.getTotalStations(), app.sm.getTotalPorts(), app.sm.getTotalSwapStations());
    float maxSumW = addSwX - startX - S(14.0f);
    if (maxSumW > S(80.0f)) {
        Theme::Text(Theme::TextFit(sysSummary, maxSumW, S(15.5f), BOLD),
                    startX, barY + S(11.0f), S(15.5f), TEXT_SECONDARY, BOLD);
    }

    if (UI::Button(Rectangle{ addSwX, barY, btnW, btnH },
                   app.showAddSwapForm ? "Đóng form tủ pin" : "+ Thêm tủ đổi pin",
                   app.showAddSwapForm ? UI::BTN_SECONDARY : UI::BTN_ACCENT, false, S(15.0f))) {
        bool wasOpen = app.showAddSwapForm;
        app.ClearStationForms();
        app.stationStatusMsg = "";
        if (!wasOpen) {
            memset(app.swapStationName, 0, sizeof(app.swapStationName));
            memset(app.swapStationAddress, 0, sizeof(app.swapStationAddress));
            strcpy(app.swapStationSlots, "10");
            strcpy(app.swapStationFee, "25000");
            app.swapStationHasCoords = false;
            app.BeginPickStationLocation(MAP_PICK_ADD_SWAP, true, false);
            app.toast.Show("Bước 1/2: Di chuyển tâm ngắm đặt vị trí tủ đổi pin rồi nhấn Enter!", UI::TOAST_INFO);
        }
    }
    if (UI::Button(Rectangle{ addStX, barY, btnW, btnH },
                   app.showAddStationForm ? "Đóng form trạm" : "+ Thêm trạm sạc",
                   app.showAddStationForm ? UI::BTN_SECONDARY : UI::BTN_PRIMARY, false, S(15.0f))) {
        bool wasOpen = app.showAddStationForm;
        app.ClearStationForms();
        app.stationStatusMsg = "";
        if (!wasOpen) {
            memset(app.newStationName, 0, sizeof(app.newStationName));
            memset(app.newStationAddress, 0, sizeof(app.newStationAddress));
            app.newStationHasCoords = false;
            app.BeginPickStationLocation(MAP_PICK_ADD_STATION, true, false);
            app.toast.Show("Bước 1/2: Di chuyển tâm ngắm đặt vị trí trạm sạc rồi nhấn Enter!", UI::TOAST_INFO);
        }
    }

    float curY = barY + btnH + S(14.0f);

    // --- Biểu mẫu Thêm / Sửa Trạm sạc điện ---
    if (app.showAddStationForm || app.showEditStationForm) {
        float formH = S(198.0f);
        Rectangle formRect = { startX, curY, contentW, formH };
        Theme::AccentCard(formRect, PRIMARY, 12.0f);

        string fTitle = app.showAddStationForm
            ? "THÊM TRẠM SẠC ĐIỆN MỚI"
            : ("CẬP NHẬT THÔNG TIN TRẠM SẠC: " + app.editStationId);
        Theme::Text(fTitle, startX + S(22.0f), curY + S(14.0f), S(17.0f), PRIMARY, BOLD);

        float padX = S(22.0f);
        float innerW = contentW - 2.0f * padX;
        float colGap = S(16.0f);
        float col1W = floorf((innerW - colGap) * 0.44f);
        float col2W = innerW - colGap - col1W;
        float f1X = startX + padX;
        float f2X = f1X + col1W + colGap;

        UI::FieldLabel(f1X, curY + S(42.0f), "Tên trạm sạc", true);
        UI::FieldLabel(f2X, curY + S(42.0f), "Địa chỉ trạm sạc", true);

        char* nameBuf = app.showAddStationForm ? app.newStationName : app.editStationName;
        char* addrBuf = app.showAddStationForm ? app.newStationAddress : app.editStationAddress;
        double& stLat = app.showAddStationForm ? app.newStationLat : app.editStationLat;
        double& stLon = app.showAddStationForm ? app.newStationLon : app.editStationLon;
        bool& stHasCoords = app.showAddStationForm ? app.newStationHasCoords : app.editStationHasCoords;

        UI::TextBox(Rectangle{ f1X, curY + S(66.0f), col1W, S(40.0f) }, nameBuf, 128, "VD: Trạm Sạc Bách Khoa...", UI::TB_NONE, false, !app.errStationName.empty(), S(15.5f));
        UI::TextBox(Rectangle{ f2X, curY + S(66.0f), col2W, S(40.0f) }, addrBuf, 128, "VD: 54 Nguyễn Lương Bằng, Đà Nẵng...", UI::TB_NONE, false, !app.errStationAddress.empty(), S(15.5f));

        UI::FieldError(f1X, curY + S(109.0f), app.errStationName);
        UI::FieldError(f2X, curY + S(109.0f), app.errStationAddress);

        float row2Y = curY + S(132.0f);
        float row2H = S(40.0f);
        float bGap = S(10.0f);
        float cancelW = S(86.0f);
        float confirmW = S(150.0f);
        float pickW = S(186.0f);
        float cancelX = startX + contentW - padX - cancelW;
        float confirmX = cancelX - bGap - confirmW;
        float pickX = confirmX - bGap - pickW;

        Rectangle locBox = { f1X, row2Y, pickX - f1X - S(12.0f), row2H };
        if (stHasCoords && MapService::isInDaNang(stLat, stLon)) {
            RoadNode nearNd = MapService::getRoadNode(MapService::findNearestRoadNode(stLat, stLon));
            string locTxt = TextFormat("Vị trí: Gần %s (%.4f, %.4f)", nearNd.name, stLat, stLon);
            Theme::RoundRect(locBox, S(8.0f), SUCCESS_SOFT);
            Theme::RoundRectLines(locBox, S(8.0f), 1.2f, SUCCESS);
            Theme::Text(Theme::TextFit(locTxt, locBox.width - S(20.0f), S(14.0f), BOLD),
                        locBox.x + S(12.0f), locBox.y + S(11.0f), S(14.0f), SUCCESS, BOLD);
        } else {
            bool hasLocErr = !app.errStationLocation.empty();
            Theme::RoundRect(locBox, S(8.0f), hasLocErr ? DANGER_SOFT : WARNING_SOFT);
            Theme::RoundRectLines(locBox, S(8.0f), 1.2f, hasLocErr ? DANGER : WARNING);
            Theme::Text(Theme::TextFit("Chưa đặt vị trí trên bản đồ Đà Nẵng", locBox.width - S(20.0f), S(14.0f), BOLD),
                        locBox.x + S(12.0f), locBox.y + S(11.0f), S(14.0f), hasLocErr ? DANGER : WARNING, BOLD);
        }
        UI::FieldError(f1X, row2Y + row2H + S(4.0f), app.errStationLocation);

        if (UI::Button(Rectangle{ pickX, row2Y, pickW, row2H },
                       stHasCoords ? "Đổi vị trí bản đồ" : "Đặt vị trí bản đồ",
                       UI::BTN_SECONDARY, false, S(14.5f))) {
            app.BeginPickStationLocation(app.showAddStationForm ? MAP_PICK_ADD_STATION : MAP_PICK_EDIT_STATION,
                                         true, true, stHasCoords, stLat, stLon);
            app.toast.Show("Di chuyển tâm ngắm đến vị trí mong muốn rồi nhấn Enter!", UI::TOAST_INFO);
        }
        if (UI::Button(Rectangle{ confirmX, row2Y, confirmW, row2H },
                       app.showAddStationForm ? "Xác nhận thêm" : "Lưu cập nhật",
                       UI::BTN_PRIMARY, false, S(15.0f))) {
            app.errStationName = (strlen(nameBuf) == 0) ? "Vui lòng nhập tên trạm!" : "";
            app.errStationAddress = (strlen(addrBuf) == 0) ? "Vui lòng nhập địa chỉ!" : "";
            app.errStationLocation = (!stHasCoords || !MapService::isInDaNang(stLat, stLon))
                ? "Vui lòng đặt vị trí trạm trên bản đồ!" : "";
            if (app.errStationName.empty() && app.errStationAddress.empty() && app.errStationLocation.empty()) {
                string savedId;
                if (app.showAddStationForm) {
                    savedId = app.sm.generateNextStationId();
                    app.sm.addStation(ChargingStation(savedId, nameBuf, addrBuf, 0.0f, stLat, stLon));
                    app.autoSave();
                    app.stationStatusMsg = "Thêm trạm sạc " + savedId + " tại vị trí đã đặt thành công!";
                } else {
                    savedId = app.editStationId;
                    app.sm.updateStation(app.editStationId, nameBuf, addrBuf, stLat, stLon);
                    app.autoSave();
                    app.stationStatusMsg = "Cập nhật thông tin trạm " + app.editStationId + " thành công!";
                }
                UIMap::SelectMapStation(app, savedId, false, false);
                app.toast.Show(app.stationStatusMsg, UI::TOAST_SUCCESS);
                app.ClearStationForms();
            }
        }
        if (UI::Button(Rectangle{ cancelX, row2Y, cancelW, row2H }, "Hủy", UI::BTN_SECONDARY, false, S(15.0f))) {
            app.ClearStationForms();
        }
        curY += formH + S(14.0f);
    }

    // --- Biểu mẫu Thêm / Sửa Tủ đổi pin xe máy ---
    if (app.showAddSwapForm || app.showEditSwapForm) {
        float formH = S(198.0f);
        Rectangle formRect = { startX, curY, contentW, formH };
        Theme::AccentCard(formRect, VIOLET_ACCENT, 12.0f);

        string fTitle = app.showAddSwapForm
            ? "THÊM TỦ ĐỔI PIN XE MÁY ĐIỆN MỚI"
            : ("CẬP NHẬT TỦ ĐỔI PIN: " + app.editSwapStationId);
        Theme::Text(fTitle, startX + S(22.0f), curY + S(14.0f), S(17.0f), VIOLET_ACCENT, BOLD);

        float padX = S(22.0f);
        float cGap = S(12.0f);
        float availW = contentW - 2.0f * padX - 3.0f * cGap;
        float wName = floorf(availW * 0.30f);
        float wAddr = floorf(availW * 0.38f);
        float wSlot = floorf(availW * 0.14f);
        float wFee  = availW - wName - wAddr - wSlot;

        float x1 = startX + padX;
        float x2 = x1 + wName + cGap;
        float x3 = x2 + wAddr + cGap;
        float x4 = x3 + wSlot + cGap;

        UI::FieldLabel(x1, curY + S(42.0f), "Tên tủ đổi pin", true);
        UI::FieldLabel(x2, curY + S(42.0f), "Địa chỉ", true);
        UI::FieldLabel(x3, curY + S(42.0f), "Số ngăn", true);
        UI::FieldLabel(x4, curY + S(42.0f), "Phí đổi (VND)", true);

        UI::TextBox(Rectangle{ x1, curY + S(66.0f), wName, S(40.0f) }, app.swapStationName, 128, "Tên tủ...", UI::TB_NONE, false, !app.errSwapName.empty(), S(15.5f));
        UI::TextBox(Rectangle{ x2, curY + S(66.0f), wAddr, S(40.0f) }, app.swapStationAddress, 128, "Địa chỉ tủ...", UI::TB_NONE, false, !app.errSwapAddress.empty(), S(15.5f));
        UI::TextBox(Rectangle{ x3, curY + S(66.0f), wSlot, S(40.0f) }, app.swapStationSlots, 32, "10", UI::TB_NUMERIC, false, !app.errSwapSlots.empty(), S(15.5f));
        UI::TextBox(Rectangle{ x4, curY + S(66.0f), wFee,  S(40.0f) }, app.swapStationFee, 32, "25000", UI::TB_NUMERIC, false, !app.errSwapFee.empty(), S(15.5f));

        UI::FieldError(x1, curY + S(109.0f), app.errSwapName);
        UI::FieldError(x2, curY + S(109.0f), app.errSwapAddress);
        UI::FieldError(x3, curY + S(109.0f), app.errSwapSlots);
        UI::FieldError(x4, curY + S(109.0f), app.errSwapFee);

        float row2Y = curY + S(132.0f);
        float row2H = S(40.0f);
        float bGap = S(10.0f);
        float cancelW = S(86.0f);
        float confirmW = S(150.0f);
        float pickW = S(186.0f);
        float cancelX = startX + contentW - padX - cancelW;
        float confirmX = cancelX - bGap - confirmW;
        float pickX = confirmX - bGap - pickW;

        Rectangle locBox = { x1, row2Y, pickX - x1 - S(12.0f), row2H };
        if (app.swapStationHasCoords && MapService::isInDaNang(app.swapStationLat, app.swapStationLon)) {
            RoadNode nearNd = MapService::getRoadNode(MapService::findNearestRoadNode(app.swapStationLat, app.swapStationLon));
            string locTxt = TextFormat("Vị trí: Gần %s (%.4f, %.4f)", nearNd.name, app.swapStationLat, app.swapStationLon);
            Theme::RoundRect(locBox, S(8.0f), SUCCESS_SOFT);
            Theme::RoundRectLines(locBox, S(8.0f), 1.2f, SUCCESS);
            Theme::Text(Theme::TextFit(locTxt, locBox.width - S(20.0f), S(14.0f), BOLD),
                        locBox.x + S(12.0f), locBox.y + S(11.0f), S(14.0f), SUCCESS, BOLD);
        } else {
            bool hasLocErr = !app.errSwapLocation.empty();
            Theme::RoundRect(locBox, S(8.0f), hasLocErr ? DANGER_SOFT : WARNING_SOFT);
            Theme::RoundRectLines(locBox, S(8.0f), 1.2f, hasLocErr ? DANGER : WARNING);
            Theme::Text(Theme::TextFit("Chưa đặt vị trí trên bản đồ Đà Nẵng", locBox.width - S(20.0f), S(14.0f), BOLD),
                        locBox.x + S(12.0f), locBox.y + S(11.0f), S(14.0f), hasLocErr ? DANGER : WARNING, BOLD);
        }
        UI::FieldError(x1, row2Y + row2H + S(4.0f), app.errSwapLocation);

        if (UI::Button(Rectangle{ pickX, row2Y, pickW, row2H },
                       app.swapStationHasCoords ? "Đổi vị trí bản đồ" : "Đặt vị trí bản đồ",
                       UI::BTN_SECONDARY, false, S(14.5f))) {
            app.BeginPickStationLocation(app.showAddSwapForm ? MAP_PICK_ADD_SWAP : MAP_PICK_EDIT_SWAP,
                                         true, true, app.swapStationHasCoords, app.swapStationLat, app.swapStationLon);
            app.toast.Show("Di chuyển tâm ngắm đến vị trí mong muốn rồi nhấn Enter!", UI::TOAST_INFO);
        }
        if (UI::Button(Rectangle{ confirmX, row2Y, confirmW, row2H },
                       app.showAddSwapForm ? "Xác nhận thêm" : "Lưu cập nhật",
                       UI::BTN_PRIMARY, false, S(15.0f))) {
            int slots = atoi(app.swapStationSlots);
            float fee = (float)atof(app.swapStationFee);
            app.errSwapName = (strlen(app.swapStationName) == 0) ? "Nhập tên tủ!" : "";
            app.errSwapAddress = (strlen(app.swapStationAddress) == 0) ? "Nhập địa chỉ!" : "";
            app.errSwapSlots = (slots <= 0) ? "Số ngăn > 0!" : "";
            app.errSwapFee = (fee <= 0.0f) ? "Phí > 0!" : "";
            app.errSwapLocation = (!app.swapStationHasCoords || !MapService::isInDaNang(app.swapStationLat, app.swapStationLon))
                ? "Vui lòng đặt vị trí tủ đổi pin trên bản đồ!" : "";

            if (app.errSwapName.empty() && app.errSwapAddress.empty() && app.errSwapSlots.empty() &&
                app.errSwapFee.empty() && app.errSwapLocation.empty()) {
                string savedId;
                if (app.showAddSwapForm) {
                    savedId = app.sm.generateNextSwapStationId();
                    app.sm.addSwapStation(SwapStation(savedId, app.swapStationName, app.swapStationAddress,
                                                      slots, slots, fee, 0.0f, app.swapStationLat, app.swapStationLon));
                    app.autoSave();
                    app.stationStatusMsg = "Thêm tủ đổi pin " + savedId + " tại vị trí đã đặt thành công!";
                } else {
                    savedId = app.editSwapStationId;
                    app.sm.updateSwapStation(app.editSwapStationId, app.swapStationName, app.swapStationAddress,
                                             slots, fee, app.swapStationLat, app.swapStationLon);
                    app.autoSave();
                    app.stationStatusMsg = "Cập nhật tủ đổi pin " + app.editSwapStationId + " thành công!";
                }
                UIMap::SelectMapStation(app, savedId, true, false);
                app.toast.Show(app.stationStatusMsg, UI::TOAST_SUCCESS);
                app.ClearStationForms();
            }
        }
        if (UI::Button(Rectangle{ cancelX, row2Y, cancelW, row2H }, "Hủy", UI::BTN_SECONDARY, false, S(15.0f))) {
            app.ClearStationForms();
        }
        curY += formH + S(14.0f);
    }

    // --- Biểu mẫu Thêm Cổng sạc ---
    if (app.showAddPortForm) {
        float formH = S(208.0f);
        Rectangle formRect = { startX, curY, contentW, formH };
        Theme::AccentCard(formRect, ACCENT, 12.0f);

        float padX = S(22.0f);
        float f1X = startX + padX;
        Theme::Text("THÊM CỔNG SẠC MỚI VÀO TRẠM: " + app.targetStationIdForPort, f1X, curY + S(14.0f), S(17.0f), ACCENT_TEXT, BOLD);

        UI::FieldLabel(f1X, curY + S(42.0f), "Loại cổng sạc", true);
        float tGap = S(10.0f);
        float t1W = S(142.0f), t2W = S(122.0f), t3W = S(152.0f);
        if (UI::Button(Rectangle{ f1X, curY + S(66.0f), t1W, S(40.0f) }, "AC Standard",
                       app.selectedPortType == 0 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(15.0f))) {
            app.selectedPortType = 0;
            strcpy(app.newPortPower, "22");
            strcpy(app.newPortPrice, "3500");
        }
        if (UI::Button(Rectangle{ f1X + t1W + tGap, curY + S(66.0f), t2W, S(40.0f) }, "DC Fast",
                       app.selectedPortType == 1 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(15.0f))) {
            app.selectedPortType = 1;
            strcpy(app.newPortPower, "60");
            strcpy(app.newPortPrice, "4500");
        }
        if (UI::Button(Rectangle{ f1X + t1W + t2W + 2.0f * tGap, curY + S(66.0f), t3W, S(40.0f) }, "Supercharge",
                       app.selectedPortType == 2 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(15.0f))) {
            app.selectedPortType = 2;
            strcpy(app.newPortPower, "150");
            strcpy(app.newPortPrice, "5500");
        }

        float bGap = S(10.0f);
        float cancelW = S(90.0f);
        float confirmW = S(156.0f);
        float cancelX = startX + contentW - padX - cancelW;
        float confirmX = cancelX - bGap - confirmW;

        float fieldGap = S(16.0f);
        float maxFieldsW = (confirmX - S(20.0f)) - f1X - fieldGap;
        float fieldW = fminf(S(210.0f), floorf(maxFieldsW * 0.5f));
        if (fieldW < S(120.0f)) fieldW = S(120.0f);
        float pwrX = f1X;
        float prcX = pwrX + fieldW + fieldGap;

        float r2LblY = curY + S(118.0f);
        float r2CtrlY = curY + S(142.0f);
        UI::FieldLabel(pwrX, r2LblY, "Công suất (kW)", true);
        UI::FieldLabel(prcX, r2LblY, "Đơn giá (đ/kWh)", true);

        UI::TextBox(Rectangle{ pwrX, r2CtrlY, fieldW, S(40.0f) }, app.newPortPower, 32, "22", UI::TB_NUMERIC, false, !app.errPortPower.empty(), S(16.0f));
        UI::TextBox(Rectangle{ prcX, r2CtrlY, fieldW, S(40.0f) }, app.newPortPrice, 32, "3500", UI::TB_NUMERIC, false, !app.errPortPrice.empty(), S(16.0f));

        UI::FieldError(pwrX, r2CtrlY + S(44.0f), app.errPortPower);
        UI::FieldError(prcX, r2CtrlY + S(44.0f), app.errPortPrice);

        if (UI::Button(Rectangle{ confirmX, r2CtrlY, confirmW, S(40.0f) }, "Xác nhận thêm", UI::BTN_PRIMARY, false, S(15.0f))) {
            float pwr = (float)atof(app.newPortPower);
            float prc = (float)atof(app.newPortPrice);
            app.errPortPower = (pwr <= 0.0f) ? "Công suất > 0!" : "";
            app.errPortPrice = (prc <= 0.0f) ? "Đơn giá > 0!" : "";
            if (app.errPortPower.empty() && app.errPortPrice.empty()) {
                string portId = app.sm.generateNextPortId(app.targetStationIdForPort);
                ChargingPort cp(portId, (PortType)app.selectedPortType, pwr, prc, AVAILABLE, "");
                app.sm.addPortToStation(app.targetStationIdForPort, cp);
                app.autoSave();
                app.stationStatusMsg = "Thêm cổng " + portId + " vào trạm " + app.targetStationIdForPort + " thành công!";
                app.toast.Show(app.stationStatusMsg, UI::TOAST_SUCCESS);
                app.ClearStationForms();
            }
        }
        if (UI::Button(Rectangle{ cancelX, r2CtrlY, cancelW, S(40.0f) }, "Hủy", UI::BTN_SECONDARY, false, S(15.0f))) {
            app.ClearStationForms();
        }
        curY += formH + S(14.0f);
    }

    // --- Biểu mẫu Sửa đơn giá cổng sạc ---
    if (app.showEditPortPriceForm) {
        float formH = S(132.0f);
        Rectangle formRect = { startX, curY, contentW, formH };
        Theme::AccentCard(formRect, SUCCESS, 12.0f);

        Theme::Text("CẬP NHẬT ĐƠN GIÁ ĐIỆN CHO CỔNG " + app.editPortId + " (TRẠM " + app.editPortStationId + ")",
                    startX + S(22.0f), curY + S(14.0f), S(17.0f), SUCCESS, BOLD);

        UI::FieldLabel(startX + S(22.0f), curY + S(42.0f), "Đơn giá điện mới (VND/kWh)", true);
        UI::TextBox(Rectangle{ startX + S(22.0f), curY + S(66.0f), S(240.0f), S(42.0f) }, app.editPortPriceBuf, 32, "Nhập đơn giá > 0...", UI::TB_NUMERIC, false, !app.errPortPrice.empty(), S(16.0f));
        UI::FieldError(startX + S(22.0f), curY + S(110.0f), app.errPortPrice);

        if (UI::Button(Rectangle{ startX + S(276.0f), curY + S(66.0f), S(150.0f), S(42.0f) }, "Lưu đơn giá", UI::BTN_SUCCESS, false, S(15.5f))) {
            float newPrc = (float)atof(app.editPortPriceBuf);
            if (newPrc <= 0.0f) {
                app.errPortPrice = "Đơn giá điện phải lớn hơn 0!";
            } else {
                app.sm.updatePortPrice(app.editPortStationId, app.editPortId, newPrc);
                app.autoSave();
                app.stationStatusMsg = "Cập nhật đơn giá cổng " + app.editPortId + " thành công!";
                app.toast.Show(app.stationStatusMsg, UI::TOAST_SUCCESS);
                app.ClearStationForms();
            }
        }
        if (UI::Button(Rectangle{ startX + S(436.0f), curY + S(66.0f), S(90.0f), S(42.0f) }, "Hủy", UI::BTN_SECONDARY, false, S(15.5f))) {
            app.ClearStationForms();
        }
        curY += formH + S(14.0f);
    }

    // --- Danh sách cuộn Trạm sạc điện & Tủ đổi pin ---
    float listH = (float)GetScreenHeight() - UI::HelpBarHeight() - curY - S(14.0f);
    Rectangle viewArea = { startX, curY, contentW, listH };

    float totalContentH = S(36.0f);
    for (auto& st : app.sm.getStations()) {
        totalContentH += S(58.0f);
        if (st.getPorts().empty()) totalContentH += S(44.0f);
        else totalContentH += (float)st.getPorts().size() * S(48.0f);
        totalContentH += S(14.0f);
    }
    totalContentH += S(50.0f) + (float)app.sm.getSwapStations().size() * S(58.0f) + S(20.0f);

    UI::ScrollArea(viewArea, totalContentH, app.scrollAdminStations);
    float listW = contentW - S(14.0f);

    UI::BeginClip(Rectangle{ viewArea.x, viewArea.y, viewArea.width - S(10.0f), viewArea.height });
    float y = curY - app.scrollAdminStations;

    Theme::Text("I. Danh sách trạm sạc điện (Ô tô điện & Xe máy điện)", startX, y + S(4.0f), S(18.0f), PRIMARY, BOLD);
    y += S(32.0f);

    for (auto& st : app.sm.getStations()) {
        Rectangle stHeader = { startX, y, listW, S(52.0f) };
        Theme::AccentCard(stHeader, PRIMARY, 10.0f);

        float bx = startX + listW - S(338.0f);
        float maxStTextW = bx - (startX + S(28.0f));
        float stationKWh = fmaxf(st.getTotalKWh(), app.sem.getStationTotalKWh(st.getStationId()));
        string stHeaderTitle = TextFormat("[%s] %s", st.getStationId().c_str(), st.getName().c_str());
        string stHeaderSub = TextFormat("Địa chỉ: %s   •   Đồng hồ điện: %.2f kWh", st.getAddress().c_str(), stationKWh);
        Theme::Text(Theme::TextFit(stHeaderTitle, maxStTextW, S(17.5f), BOLD),
                    startX + S(18.0f), y + S(7.0f), S(17.5f), TEXT, BOLD);
        Theme::Text(Theme::TextFit(stHeaderSub, maxStTextW, S(14.5f), REGULAR),
                    startX + S(18.0f), y + S(29.0f), S(14.5f), TEXT_SECONDARY, REGULAR);

        if (UI::Button(Rectangle{ bx, y + S(9.0f), S(96.0f), S(34.0f) }, "Sửa trạm", UI::BTN_SECONDARY, false, S(14.5f))) {
            app.ClearStationForms();
            app.editStationId = st.getStationId();
            memset(app.editStationName, 0, sizeof(app.editStationName));
            memset(app.editStationAddress, 0, sizeof(app.editStationAddress));
            strncpy(app.editStationName, st.getName().c_str(), sizeof(app.editStationName) - 1);
            strncpy(app.editStationAddress, st.getAddress().c_str(), sizeof(app.editStationAddress) - 1);
            app.editStationLat = st.getLatitude();
            app.editStationLon = st.getLongitude();
            app.editStationHasCoords = st.hasCoordinates() && MapService::isInDaNang(app.editStationLat, app.editStationLon);
            app.showEditStationForm = true;
            while (GetKeyPressed() != 0) {}
            while (GetCharPressed() != 0) {}
            UI::FocusTextBox(app.editStationName);
        }
        if (UI::Button(Rectangle{ bx + S(104.0f), y + S(9.0f), S(122.0f), S(34.0f) }, "+ Thêm cổng", UI::BTN_PRIMARY, false, S(14.5f))) {
            app.ClearStationForms();
            app.targetStationIdForPort = st.getStationId();
            if (strlen(app.newPortPower) == 0) strcpy(app.newPortPower, "22");
            if (strlen(app.newPortPrice) == 0) strcpy(app.newPortPrice, "3500");
            app.showAddPortForm = true;
            while (GetKeyPressed() != 0) {}
            while (GetCharPressed() != 0) {}
            UI::FocusTextBox(app.newPortPower);
        }
        if (UI::Button(Rectangle{ bx + S(234.0f), y + S(9.0f), S(92.0f), S(34.0f) }, "Xóa trạm", UI::BTN_DANGER, false, S(14.5f))) {
            app.AskConfirm(AppUI::CONFIRM_DELETE_STATION, "Xác nhận xóa trạm sạc",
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

                float pbx = portRow.x + portRow.width - S(298.0f);
                string stText = (p.getStatus() == AVAILABLE) ? "Trống" : ((p.getStatus() == OCCUPIED) ? "Đang sạc" : "Bảo trì");
                float stBadgeW = UI::BadgeWidth(stText, S(13.5f));
                float badgeX = pbx - stBadgeW - S(14.0f);

                string typeStr = (p.getType() == AC_STANDARD) ? "AC Standard" : ((p.getType() == DC_FAST) ? "DC Fast" : "Supercharge");
                Theme::Text(Theme::TextFit(TextFormat("Cổng %s  •  %s", p.getPortId().c_str(), typeStr.c_str()), S(186.0f), S(16.0f), BOLD),
                            portRow.x + S(18.0f), y + S(12.0f), S(16.0f), TEXT, BOLD);
                float maxSpecW = badgeX - (portRow.x + S(210.0f)) - S(10.0f);
                if (maxSpecW > S(40.0f)) {
                    Theme::Text(Theme::TextFit(TextFormat("%.1f kW   •   %s/kWh", p.getPowerKW(), formatMoney(p.getPricePerKWh()).c_str()), maxSpecW, S(15.5f), REGULAR),
                                portRow.x + S(210.0f), y + S(12.0f), S(15.5f), TEXT_SECONDARY, REGULAR);
                }

                drawPortStatusBadge(badgeX, y + S(9.0f), p.getStatus());

                if (p.getStatus() != OCCUPIED) {
                    if (UI::Button(Rectangle{ pbx, y + S(5.0f), S(82.0f), S(32.0f) }, "Sửa giá", UI::BTN_SECONDARY, false, S(14.0f))) {
                        app.ClearStationForms();
                        app.editPortStationId = st.getStationId();
                        app.editPortId = p.getPortId();
                        snprintf(app.editPortPriceBuf, sizeof(app.editPortPriceBuf), "%.0f", p.getPricePerKWh());
                        app.showEditPortPriceForm = true;
                        UI::FocusTextBox(app.editPortPriceBuf);
                    }
                    bool isAvail = (p.getStatus() == AVAILABLE);
                    if (UI::Button(Rectangle{ pbx + S(90.0f), y + S(5.0f), S(120.0f), S(32.0f) },
                                   isAvail ? "Đặt bảo trì" : "Mở hoạt động",
                                   isAvail ? UI::BTN_WARNING : UI::BTN_SUCCESS, false, S(14.0f))) {
                        PortStatus newSt = isAvail ? MAINTENANCE : AVAILABLE;
                        app.sm.updatePortStatus(st.getStationId(), p.getPortId(), newSt);
                        app.autoSave();
                        app.toast.Show(string("Đã chuyển cổng ") + p.getPortId() + (isAvail ? " sang Bảo trì." : " sang Trống."), UI::TOAST_INFO);
                    }
                    if (UI::Button(Rectangle{ pbx + S(218.0f), y + S(5.0f), S(68.0f), S(32.0f) }, "Xóa", UI::BTN_DANGER, false, S(14.0f))) {
                        app.AskConfirm(AppUI::CONFIRM_DELETE_PORT, "Xác nhận xóa cổng sạc",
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

    for (auto& sw : app.sm.getSwapStations()) {
        int availBat = sw.getAvailableBatteries();
        Rectangle swCard = { startX, y, listW, S(52.0f) };
        Theme::AccentCard(swCard, availBat > 0 ? SUCCESS : DANGER, 10.0f);

        float sbx = startX + listW - S(315.0f);
        string batBadge = TextFormat("Pin đầy: %d/%d", availBat, sw.getTotalSlots());
        float batBadgeW = UI::BadgeWidth(batBadge, S(13.5f));
        float badgePosX = sbx - batBadgeW - S(14.0f);

        float swKWh = fmaxf(sw.getTotalKWh(), app.sem.getStationTotalKWh(sw.getStationId()));
        string swTitle = TextFormat("[%s] %s", sw.getStationId().c_str(), sw.getName().c_str());
        Theme::Text(Theme::TextFit(swTitle, badgePosX - (startX + S(28.0f)), S(17.5f), BOLD),
                    startX + S(18.0f), y + S(7.0f), S(17.5f), TEXT, BOLD);
        string swSub = TextFormat("Địa chỉ: %s  •  Phí đổi: %s/lần  •  Đồng hồ: %.2f kWh",
                                  sw.getAddress().c_str(), formatMoney(sw.getSwapFee()).c_str(), swKWh);
        Theme::Text(Theme::TextFit(swSub, badgePosX - (startX + S(28.0f)), S(14.5f), REGULAR),
                    startX + S(18.0f), y + S(29.0f), S(14.5f), TEXT_SECONDARY, REGULAR);

        UI::Badge(badgePosX, y + S(13.0f), batBadge,
                  availBat > 0 ? SUCCESS : DANGER, availBat > 0 ? SUCCESS_SOFT : DANGER_SOFT, S(13.5f));
        if (UI::Button(Rectangle{ sbx, y + S(9.0f), S(112.0f), S(34.0f) }, "Nạp đầy pin", UI::BTN_SUCCESS, false, S(14.5f))) {
            app.sm.restockSwapStation(sw.getStationId());
            app.autoSave();
            app.stationStatusMsg = "Đã nạp đầy toàn bộ pin cho tủ " + sw.getStationId() + "!";
            app.toast.Show(app.stationStatusMsg, UI::TOAST_SUCCESS);
        }
        if (UI::Button(Rectangle{ sbx + S(120.0f), y + S(9.0f), S(90.0f), S(34.0f) }, "Sửa tủ", UI::BTN_SECONDARY, false, S(14.5f))) {
            app.ClearStationForms();
            app.editSwapStationId = sw.getStationId();
            memset(app.swapStationName, 0, sizeof(app.swapStationName));
            memset(app.swapStationAddress, 0, sizeof(app.swapStationAddress));
            strncpy(app.swapStationName, sw.getName().c_str(), sizeof(app.swapStationName) - 1);
            strncpy(app.swapStationAddress, sw.getAddress().c_str(), sizeof(app.swapStationAddress) - 1);
            snprintf(app.swapStationSlots, sizeof(app.swapStationSlots), "%d", sw.getTotalSlots());
            snprintf(app.swapStationFee, sizeof(app.swapStationFee), "%.0f", sw.getSwapFee());
            app.swapStationLat = sw.getLatitude();
            app.swapStationLon = sw.getLongitude();
            app.swapStationHasCoords = sw.hasCoordinates() && MapService::isInDaNang(app.swapStationLat, app.swapStationLon);
            app.showEditSwapForm = true;
            while (GetKeyPressed() != 0) {}
            while (GetCharPressed() != 0) {}
            UI::FocusTextBox(app.swapStationName);
        }
        if (UI::Button(Rectangle{ sbx + S(218.0f), y + S(9.0f), S(85.0f), S(34.0f) }, "Xóa tủ", UI::BTN_DANGER, false, S(14.5f))) {
            app.AskConfirm(AppUI::CONFIRM_DELETE_SWAP, "Xác nhận xóa tủ đổi pin",
                           "Bạn có chắc chắn muốn xóa tủ đổi pin [" + sw.getStationId() + "] " + sw.getName() + " không?",
                           "Xóa tủ", sw.getStationId());
        }
        y += S(58.0f);
    }

    UI::EndClip();
}

// =====================================================================
// MÀN HÌNH QUẢN LÝ KHÁCH HÀNG & PHÂN LOẠI XE
// =====================================================================

/**
 * @brief Chức năng: Vẽ và xử lý màn hình Quản lý Khách hàng cho Quản trị viên.
 *        Nhiệm vụ: Hỗ trợ lọc tiếng Việt không dấu, sắp xếp theo số dư, thêm/sửa/xóa tài khoản
 *        và mở hộp thoại nạp tiền vào ví điện tử.
 */
void UIAdmin::DrawCustomers(AppUI& app) {
    DrawSidebar(app);
    DrawHeader(app, "Khách hàng", "");

    float startX = S(SIDEBAR_W) + S(26.0f);
    float contentW = (float)GetScreenWidth() - startX - S(26.0f);
    float barY = S(HEADER_H) + S(18.0f);

    float addBtnW = S(186.0f);
    float sortBtnW = S(132.0f);
    float btnGap = S(10.0f);
    float addBtnX = startX + contentW - addBtnW;
    float sort2X = addBtnX - btnGap - sortBtnW;
    float sort1X = sort2X - btnGap - sortBtnW;

    bool hasFilter = (strlen(app.customerSearch) > 0);
    float clearBtnW = hasFilter ? S(82.0f) : 0.0f;
    float searchW = sort1X - startX - btnGap - (hasFilter ? (clearBtnW + S(8.0f)) : 0.0f);
    if (searchW < S(180.0f)) searchW = S(180.0f);

    Rectangle searchBox = { startX, barY, searchW, S(42.0f) };
    UI::TextBox(searchBox, app.customerSearch, sizeof(app.customerSearch), "Tìm theo tên, SĐT hoặc biển số xe...", UI::TB_NONE, false, false, S(15.5f));

    if (hasFilter) {
        if (UI::Button(Rectangle{ startX + searchW + S(8.0f), barY, clearBtnW, S(42.0f) }, "Xóa lọc", UI::BTN_SECONDARY, false, S(14.5f))) {
            memset(app.customerSearch, 0, sizeof(app.customerSearch));
        }
    }

    if (UI::SortButton(Rectangle{ sort1X, barY, sortBtnW, S(42.0f) }, "Số dư tăng", app.customerBalanceSortState == 1 ? 1 : 0)) {
        app.um.sortCustomersByBalance(true);
        app.customerBalanceSortState = 1;
    }
    if (UI::SortButton(Rectangle{ sort2X, barY, sortBtnW, S(42.0f) }, "Số dư giảm", app.customerBalanceSortState == -1 ? -1 : 0)) {
        app.um.sortCustomersByBalance(false);
        app.customerBalanceSortState = -1;
    }

    if (UI::Button(Rectangle{ addBtnX, barY, addBtnW, S(42.0f) },
                   app.showAddCustomerForm ? "Đóng biểu mẫu" : "+ Thêm khách hàng",
                   app.showAddCustomerForm ? UI::BTN_SECONDARY : UI::BTN_PRIMARY, false, S(15.5f))) {
        app.showAddCustomerForm = !app.showAddCustomerForm;
        app.showEditCustomerForm = false;
        app.errCustUsername = app.errCustPassword = app.errCustName = app.errCustBattery = app.errCustBalance = "";
        app.customerStatusMsg = "";
        if (app.showAddCustomerForm) UI::FocusTextBox(app.newCustUsername);
    }

    float curY = barY + S(54.0f);

    // --- Biểu mẫu Thêm Khách hàng mới ---
    if (app.showAddCustomerForm) {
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

        UI::TextBox(Rectangle{ c1, curY + S(64.0f), colW, S(40.0f) }, app.newCustUsername, 64, "VD: khach4", UI::TB_NONE, false, !app.errCustUsername.empty(), S(15.5f));
        UI::TextBox(Rectangle{ c2, curY + S(64.0f), colW, S(40.0f) }, app.newCustPassword, 64, "Nhập mật khẩu...", UI::TB_NONE, false, !app.errCustPassword.empty(), S(15.5f));
        UI::TextBox(Rectangle{ c3, curY + S(64.0f), colW, S(40.0f) }, app.newCustName, 64, "VD: Nguyễn Văn D", UI::TB_NONE, false, !app.errCustName.empty(), S(15.5f));
        UI::TextBox(Rectangle{ c4, curY + S(64.0f), colW, S(40.0f) }, app.newCustPhone, 32, "VD: 0905123456", UI::TB_NONE, false, false, S(15.5f));

        UI::FieldError(c1, curY + S(106.0f), app.errCustUsername);
        UI::FieldError(c2, curY + S(106.0f), app.errCustPassword);
        UI::FieldError(c3, curY + S(106.0f), app.errCustName);

        float r2Y = curY + S(124.0f);
        UI::FieldLabel(c1, r2Y, "Biển số xe", false);
        UI::FieldLabel(c2, r2Y, "Dòng xe", false);
        UI::FieldLabel(c3, r2Y, "Pin (kWh) & Số dư (VND)", true);
        UI::FieldLabel(c4, r2Y, "Loại phương tiện", true);

        UI::TextBox(Rectangle{ c1, r2Y + S(22.0f), colW, S(40.0f) }, app.newCustPlate, 32, "VD: 43A-88888", UI::TB_NONE, false, false, S(15.5f));
        UI::TextBox(Rectangle{ c2, r2Y + S(22.0f), colW, S(40.0f) }, app.newCustCarModel, 32, "VD: VinFast VF8 / Feliz S", UI::TB_NONE, false, false, S(15.5f));

        float halfW = (colW - S(8.0f)) / 2.0f;
        UI::TextBox(Rectangle{ c3, r2Y + S(22.0f), halfW, S(40.0f) }, app.newCustBattery, 32, "Pin kWh", UI::TB_NUMERIC, false, !app.errCustBattery.empty(), S(15.5f));
        UI::TextBox(Rectangle{ c3 + halfW + S(8.0f), r2Y + S(22.0f), halfW, S(40.0f) }, app.newCustBalance, 32, "Số dư", UI::TB_NUMERIC, false, !app.errCustBalance.empty(), S(15.5f));
        UI::FieldError(c3, r2Y + S(64.0f), !app.errCustBattery.empty() ? app.errCustBattery : app.errCustBalance);

        float vtGap = S(6.0f);
        float vtCarW = floorf((colW - vtGap) * 0.47f);
        float vtMotoW = (colW - vtGap) - vtCarW;
        if (UI::Button(Rectangle{ c4, r2Y + S(22.0f), vtCarW, S(40.0f) }, "Ô tô điện",
                       app.newCustVehicleType == 0 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(13.5f))) {
            app.newCustVehicleType = 0;
            strcpy(app.newCustBattery, "80");
        }
        if (UI::Button(Rectangle{ c4 + vtCarW + vtGap, r2Y + S(22.0f), vtMotoW, S(40.0f) }, "Xe máy điện",
                       app.newCustVehicleType == 1 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(13.5f))) {
            app.newCustVehicleType = 1;
            strcpy(app.newCustBattery, "3.5");
        }

        float r3Y = curY + S(198.0f);
        if (UI::Button(Rectangle{ startX + contentW - S(150.0f), r3Y, S(128.0f), S(40.0f) }, "Tạo mới", UI::BTN_SUCCESS, false, S(15.0f))) {
            app.errCustUsername = (strlen(app.newCustUsername) == 0) ? "Nhập tài khoản!" : (app.um.usernameExists(app.newCustUsername) ? "Đã tồn tại!" : "");
            app.errCustPassword = (strlen(app.newCustPassword) == 0) ? "Nhập mật khẩu!" : "";
            app.errCustName     = (strlen(app.newCustName) == 0) ? "Nhập họ tên!" : "";
            float bat = (float)atof(app.newCustBattery);
            float bal = (float)atof(app.newCustBalance);
            app.errCustBattery  = (bat <= 0.0f) ? "Pin > 0!" : "";
            app.errCustBalance  = (bal < 0.0f) ? "Số dư >= 0!" : "";

            if (app.errCustUsername.empty() && app.errCustPassword.empty() && app.errCustName.empty() && app.errCustBattery.empty() && app.errCustBalance.empty()) {
                string nextId = app.um.generateNextCustomerId();
                Customer c(nextId, app.newCustUsername, app.newCustPassword, app.newCustName,
                           app.newCustPhone, app.newCustPlate, app.newCustCarModel, bat, bal, 30.0f,
                           (VehicleType)app.newCustVehicleType);
                app.um.addCustomer(c);
                app.autoSave();
                app.customerStatusMsg = "Tạo tài khoản " + string(app.newCustUsername) + " (Mã: " + nextId + ") thành công!";
                app.toast.Show(app.customerStatusMsg, UI::TOAST_SUCCESS);
                app.showAddCustomerForm = false;
                memset(app.newCustUsername, 0, sizeof(app.newCustUsername));
                memset(app.newCustPassword, 0, sizeof(app.newCustPassword));
                memset(app.newCustName, 0, sizeof(app.newCustName));
                memset(app.newCustPhone, 0, sizeof(app.newCustPhone));
                memset(app.newCustPlate, 0, sizeof(app.newCustPlate));
                memset(app.newCustCarModel, 0, sizeof(app.newCustCarModel));
            }
        }
        curY += formH + S(14.0f);
    }

    // --- Biểu mẫu Sửa thông tin Khách hàng ---
    if (app.showEditCustomerForm) {
        float formH = S(205.0f);
        Rectangle formRect = { startX, curY, contentW, formH };
        Theme::AccentCard(formRect, INFO, 12.0f);
        Theme::Text("CHỈNH SỬA THÔNG TIN KHÁCH HÀNG: " + app.editCustId, startX + S(22.0f), curY + S(14.0f), S(17.0f), INFO, BOLD);

        float colW = (contentW - S(44.0f) - S(42.0f)) / 4.0f;
        float c1 = startX + S(22.0f);
        float c2 = c1 + colW + S(14.0f);
        float c3 = c2 + colW + S(14.0f);
        float c4 = c3 + colW + S(14.0f);

        UI::FieldLabel(c1, curY + S(42.0f), "Họ và tên", true);
        UI::FieldLabel(c2, curY + S(42.0f), "Số điện thoại", false);
        UI::FieldLabel(c3, curY + S(42.0f), "Mật khẩu mới (để trống nếu giữ)", false);
        UI::FieldLabel(c4, curY + S(42.0f), "Biển số xe", false);

        UI::TextBox(Rectangle{ c1, curY + S(64.0f), colW, S(40.0f) }, app.editCustName, 64, "Họ tên...", UI::TB_NONE, false, !app.errCustName.empty(), S(15.5f));
        UI::TextBox(Rectangle{ c2, curY + S(64.0f), colW, S(40.0f) }, app.editCustPhone, 32, "Số điện thoại...", UI::TB_NONE, false, false, S(15.5f));
        UI::TextBox(Rectangle{ c3, curY + S(64.0f), colW, S(40.0f) }, app.editCustPassword, 64, "Mật khẩu mới...", UI::TB_NONE, false, false, S(15.5f));
        UI::TextBox(Rectangle{ c4, curY + S(64.0f), colW, S(40.0f) }, app.editCustPlate, 32, "Biển số...", UI::TB_NONE, false, false, S(15.5f));
        UI::FieldError(c1, curY + S(106.0f), app.errCustName);

        float r2Y = curY + S(122.0f);
        UI::FieldLabel(c1, r2Y, "Dòng xe", false);
        UI::FieldLabel(c2, r2Y, "Pin tối đa (kWh) & % Pin", true);
        UI::FieldLabel(c3, r2Y, "Loại phương tiện", true);

        UI::TextBox(Rectangle{ c1, r2Y + S(22.0f), colW, S(40.0f) }, app.editCustCarModel, 32, "Dòng xe...", UI::TB_NONE, false, false, S(15.5f));
        float halfW = (colW - S(8.0f)) / 2.0f;
        UI::TextBox(Rectangle{ c2, r2Y + S(22.0f), halfW, S(40.0f) }, app.editCustBattery, 32, "kWh", UI::TB_NUMERIC, false, false, S(15.5f));
        UI::TextBox(Rectangle{ c2 + halfW + S(8.0f), r2Y + S(22.0f), halfW, S(40.0f) }, app.editCustBatPct, 32, "%", UI::TB_NUMERIC, false, false, S(15.5f));

        float evtGap = S(6.0f);
        float evtCarW = floorf((colW - evtGap) * 0.47f);
        float evtMotoW = (colW - evtGap) - evtCarW;
        if (UI::Button(Rectangle{ c3, r2Y + S(22.0f), evtCarW, S(40.0f) }, "Ô tô điện",
                       app.editCustVehicleType == 0 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(13.5f))) {
            app.editCustVehicleType = 0;
        }
        if (UI::Button(Rectangle{ c3 + evtCarW + evtGap, r2Y + S(22.0f), evtMotoW, S(40.0f) }, "Xe máy điện",
                       app.editCustVehicleType == 1 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(13.5f))) {
            app.editCustVehicleType = 1;
        }

        float actGap = S(8.0f);
        float saveW = floorf((colW - actGap) * 0.62f);
        float cancelW = (colW - actGap) - saveW;
        if (UI::Button(Rectangle{ c4, r2Y + S(22.0f), saveW, S(40.0f) }, "Lưu thay đổi", UI::BTN_PRIMARY, false, S(14.5f))) {
            if (strlen(app.editCustName) == 0) {
                app.errCustName = "Họ tên không được để trống!";
            } else {
                float cap = (float)atof(app.editCustBattery);
                if (cap <= 0.0f) cap = (app.editCustVehicleType == 1) ? 3.5f : 75.0f;
                float pct = (float)atof(app.editCustBatPct);
                if (pct < 0.0f) pct = 0.0f;
                if (pct > 100.0f) pct = 100.0f;

                if (app.um.updateCustomer(app.editCustId, app.editCustName, app.editCustPhone, app.editCustPlate, app.editCustCarModel, cap, pct, app.editCustPassword, app.editCustVehicleType)) {
                    app.autoSave();
                    app.customerStatusMsg = "Cập nhật thông tin khách hàng " + app.editCustId + " thành công!";
                    app.toast.Show(app.customerStatusMsg, UI::TOAST_SUCCESS);
                    app.showEditCustomerForm = false;
                }
            }
        }
        if (UI::Button(Rectangle{ c4 + saveW + actGap, r2Y + S(22.0f), cancelW, S(40.0f) }, "Hủy", UI::BTN_SECONDARY, false, S(14.5f))) {
            app.showEditCustomerForm = false;
        }
        curY += formH + S(14.0f);
    }

    // --- Bảng danh sách khách hàng ---
    float tableH = (float)GetScreenHeight() - UI::HelpBarHeight() - curY - S(14.0f);
    string kw = app.customerSearch;

    MyVector<Customer*> matched;
    for (auto& c : app.um.getCustomers()) {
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
    tbl.SetSortIndicator(5, app.customerBalanceSortState);
    tbl.Begin((int)matched.size(), app.scrollAdminCustomers);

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
                app.showTopupModal = true;
                app.topupTargetCustomerId = c->getId();
                app.adminTopupMsg = "";
                strcpy(app.adminTopupAmount, "100000");
                UI::FocusTextBox(app.adminTopupAmount);
            }
            if (UI::Button(Rectangle{ ax + wNap + bGap, ay, wSua, S(34.0f) }, "Sửa", UI::BTN_SECONDARY, false, S(13.5f))) {
                app.editCustId = c->getId();
                strncpy(app.editCustName, c->getName().c_str(), sizeof(app.editCustName) - 1);
                strncpy(app.editCustPhone, c->getPhone().c_str(), sizeof(app.editCustPhone) - 1);
                strncpy(app.editCustPlate, c->getLicensePlate().c_str(), sizeof(app.editCustPlate) - 1);
                strncpy(app.editCustCarModel, c->getCarModel().c_str(), sizeof(app.editCustCarModel) - 1);
                snprintf(app.editCustBattery, sizeof(app.editCustBattery), "%.1f", c->getBatteryCapacity());
                snprintf(app.editCustBatPct, sizeof(app.editCustBatPct), "%.0f", c->getBatteryPercent());
                app.editCustVehicleType = (int)c->getVehicleType();
                memset(app.editCustPassword, 0, sizeof(app.editCustPassword));
                app.errCustName = "";
                app.showEditCustomerForm = true;
                app.showAddCustomerForm = false;
                UI::FocusTextBox(app.editCustName);
            }
            if (UI::Button(Rectangle{ ax + wNap + wSua + 2.0f * bGap, ay, wXoa, S(34.0f) }, "Xóa", UI::BTN_DANGER, false, S(13.5f))) {
                app.AskConfirm(AppUI::CONFIRM_DELETE_CUSTOMER, "Xác nhận xóa khách hàng",
                               "Bạn có chắc chắn muốn xóa tài khoản khách hàng [" + c->getId() + "] " + c->getName() + " không?",
                               "Xóa khách hàng", c->getId());
            }
        }
    }
    tbl.End();
}

// =====================================================================
// HỘP THOẠI NẠP TIỀN VÀO VÍ KHÁCH HÀNG
// =====================================================================

/**
 * @brief Chức năng: Hiển thị hộp thoại Modal nạp tiền vào ví điện tử khách hàng.
 *        Nhiệm vụ: Cho phép chọn nhanh 4 mệnh giá hoặc nhập số tiền tùy chỉnh và lưu xuống CSV.
 */
void UIAdmin::DrawTopupModal(AppUI& app) {
    Customer* c = app.um.getCustomerById(app.topupTargetCustomerId);
    if (!c) {
        app.showTopupModal = false;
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
            app.um.topupCustomerBalance(c->getId(), quickVals[i]);
            app.autoSave();
            app.adminTopupMsg = "Đã nạp thành công " + formatMoney(quickVals[i]) + "!";
            app.toast.Show(app.adminTopupMsg, UI::TOAST_SUCCESS);
        }
    }

    UI::FieldLabel(body.x, body.y + S(144.0f), "Hoặc nhập số tiền tùy ý (VND)", true);
    Rectangle topupBox = { body.x, body.y + S(168.0f), body.width - S(155.0f), S(44.0f) };
    bool enterTopup = UI::TextBox(topupBox, app.adminTopupAmount, sizeof(app.adminTopupAmount), "Nhập số tiền (VD: 100000)...", UI::TB_NUMERIC, false, false, S(16.5f));

    if (enterTopup || UI::Button(Rectangle{ body.x + body.width - S(145.0f), body.y + S(168.0f), S(145.0f), S(44.0f) }, "Xác nhận nạp", UI::BTN_SUCCESS, false, S(15.5f))) {
        float val = (float)atof(app.adminTopupAmount);
        if (val > 0.0f) {
            app.um.topupCustomerBalance(c->getId(), val);
            app.autoSave();
            app.adminTopupMsg = "Đã nạp thành công " + formatMoney(val) + "!";
            app.toast.Show(app.adminTopupMsg, UI::TOAST_SUCCESS);
        } else {
            app.adminTopupMsg = "Vui lòng nhập số tiền hợp lệ lớn hơn 0!";
        }
    }

    if (!app.adminTopupMsg.empty()) {
        bool ok = (app.adminTopupMsg.find("thành công") != string::npos);
        Theme::Text(app.adminTopupMsg, body.x, body.y + S(222.0f), S(15.5f), ok ? SUCCESS : DANGER, BOLD);
    }

    if (UI::Button(Rectangle{ body.x + (body.width - S(170.0f)) / 2.0f, body.y + body.height - S(42.0f), S(170.0f), S(42.0f) },
                   "Hoàn tất / Đóng", UI::BTN_PRIMARY, false, S(16.0f)) || IsKeyPressed(KEY_ESCAPE)) {
        app.showTopupModal = false;
        app.adminTopupMsg = "";
    }
}

// =====================================================================
// HỘP THOẠI THÊM TRẠM SẠC / TỦ ĐỔI PIN TẠI VỊ TRÍ ĐÃ CHỌN TRÊN BẢN ĐỒ
// =====================================================================

/**
 * @brief Chức năng: Hiển thị hộp thoại Modal hoàn tất thêm trạm sạc/tủ đổi pin ngay trên màn hình Bản đồ Admin.
 *        Nhiệm vụ: Cho phép chọn loại trạm, nhập thông tin, kiểm tra hợp lệ, thêm vào StationManager và lưu CSV.
 */
void UIAdmin::DrawMapAddStationModal(AppUI& app) {
    float modalW = S(560.0f);
    float modalH = app.mapAddIsSwap ? S(506.0f) : S(424.0f);
    Rectangle body = UI::ModalPanel("THÊM TRẠM TẠI VỊ TRÍ ĐÃ ĐẶT", modalW, modalH,
                                    app.mapAddIsSwap ? VIOLET_ACCENT : PRIMARY);

    float cy = body.y;

    float repickW = S(112.0f);
    Rectangle locPill = { body.x, cy, body.width - repickW - S(10.0f), S(40.0f) };
    RoadNode nearNd = MapService::getRoadNode(MapService::findNearestRoadNode(app.newStationLat, app.newStationLon));
    string locTxt = TextFormat("Vị trí: Gần %s (%.4f, %.4f)", nearNd.name, app.newStationLat, app.newStationLon);
    Theme::RoundRect(locPill, S(8.0f), SUCCESS_SOFT);
    Theme::RoundRectLines(locPill, S(8.0f), 1.2f, SUCCESS);
    Theme::Text(Theme::TextFit(locTxt, locPill.width - S(18.0f), S(13.5f), BOLD),
                locPill.x + S(10.0f), locPill.y + S(12.0f), S(13.5f), SUCCESS, BOLD);

    if (UI::Button(Rectangle{ body.x + body.width - repickW, cy, repickW, S(40.0f) },
                   "Chọn lại", UI::BTN_SECONDARY, false, S(14.0f))) {
        app.showMapAddStationModal = false;
        app.BeginPickStationLocation(MAP_PICK_ADD_STATION, false, true, app.newStationHasCoords, app.newStationLat, app.newStationLon);
        app.toast.Show("Di chuyển tâm ngắm chọn lại vị trí rồi nhấn Enter!", UI::TOAST_INFO);
        return;
    }
    cy += S(50.0f);

    float tGap = S(10.0f);
    float tW = (body.width - tGap) / 2.0f;
    if (UI::Button(Rectangle{ body.x, cy, tW, S(38.0f) }, "Trạm sạc điện",
                   !app.mapAddIsSwap ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(14.5f))) {
        app.mapAddIsSwap = false;
        app.errSwapSlots = app.errSwapFee = "";
    }
    if (UI::Button(Rectangle{ body.x + tW + tGap, cy, tW, S(38.0f) }, "Tủ đổi pin xe máy",
                   app.mapAddIsSwap ? UI::BTN_ACCENT : UI::BTN_SECONDARY, false, S(14.5f))) {
        app.mapAddIsSwap = true;
        if (strlen(app.swapStationSlots) == 0) strcpy(app.swapStationSlots, "10");
        if (strlen(app.swapStationFee) == 0) strcpy(app.swapStationFee, "25000");
    }
    cy += S(48.0f);

    UI::FieldLabel(body.x, cy, app.mapAddIsSwap ? "Tên tủ đổi pin" : "Tên trạm sạc", true);
    cy += S(22.0f);
    bool enterName = UI::TextBox(Rectangle{ body.x, cy, body.width, S(40.0f) }, app.newStationName, 128,
                                 app.mapAddIsSwap ? "VD: Tủ Đổi Pin Bách Khoa..." : "VD: Trạm Sạc Hải Châu...",
                                 UI::TB_NONE, false, !app.errStationName.empty(), S(15.5f));
    cy += S(42.0f);
    UI::FieldError(body.x, cy, app.errStationName);
    cy += S(18.0f);

    UI::FieldLabel(body.x, cy, "Địa chỉ", true);
    cy += S(22.0f);
    bool enterAddr = UI::TextBox(Rectangle{ body.x, cy, body.width, S(40.0f) }, app.newStationAddress, 128,
                                 "VD: 54 Nguyễn Lương Bằng, Đà Nẵng...",
                                 UI::TB_NONE, false, !app.errStationAddress.empty(), S(15.5f));
    cy += S(42.0f);
    UI::FieldError(body.x, cy, app.errStationAddress);
    cy += S(18.0f);

    bool enterFee = false;
    if (app.mapAddIsSwap) {
        float halfGap = S(12.0f);
        float halfW = (body.width - halfGap) / 2.0f;
        UI::FieldLabel(body.x, cy, "Số ngăn pin", true);
        UI::FieldLabel(body.x + halfW + halfGap, cy, "Phí đổi pin (VND)", true);
        cy += S(22.0f);
        bool enterSlot = UI::TextBox(Rectangle{ body.x, cy, halfW, S(40.0f) }, app.swapStationSlots, 32, "10",
                                     UI::TB_NUMERIC, false, !app.errSwapSlots.empty(), S(15.5f));
        enterFee = UI::TextBox(Rectangle{ body.x + halfW + halfGap, cy, halfW, S(40.0f) }, app.swapStationFee, 32, "25000",
                               UI::TB_NUMERIC, false, !app.errSwapFee.empty(), S(15.5f));
        if (enterSlot) UI::FocusTextBox(app.swapStationFee);
        cy += S(42.0f);
        UI::FieldError(body.x, cy, app.errSwapSlots);
        UI::FieldError(body.x + halfW + halfGap, cy, app.errSwapFee);
        cy += S(18.0f);
    }

    if (enterName) UI::FocusTextBox(app.newStationAddress);
    if (enterAddr && app.mapAddIsSwap) UI::FocusTextBox(app.swapStationSlots);

    float btnY = body.y + body.height - S(42.0f);
    float confirmW = S(164.0f);
    float cancelW = S(110.0f);
    float cancelX = body.x + body.width - confirmW - S(10.0f) - cancelW;
    float confirmX = body.x + body.width - confirmW;

    bool doCancel = UI::Button(Rectangle{ cancelX, btnY, cancelW, S(42.0f) }, "Hủy", UI::BTN_SECONDARY, false, S(15.5f))
                    || IsKeyPressed(KEY_ESCAPE);
    bool doSubmit = UI::Button(Rectangle{ confirmX, btnY, confirmW, S(42.0f) }, "Xác nhận thêm", UI::BTN_SUCCESS, false, S(15.5f))
                    || (!app.mapAddIsSwap && enterAddr) || (app.mapAddIsSwap && enterFee);

    if (doCancel) {
        app.showMapAddStationModal = false;
        app.errStationName = app.errStationAddress = app.errSwapSlots = app.errSwapFee = "";
        UI::ResetFocus();
        return;
    }

    if (doSubmit) {
        app.errStationName = (strlen(app.newStationName) == 0) ? "Vui lòng nhập tên trạm!" : "";
        app.errStationAddress = (strlen(app.newStationAddress) == 0) ? "Vui lòng nhập địa chỉ!" : "";
        int slots = atoi(app.swapStationSlots);
        float fee = (float)atof(app.swapStationFee);
        app.errSwapSlots = (app.mapAddIsSwap && slots <= 0) ? "Số ngăn > 0!" : "";
        app.errSwapFee = (app.mapAddIsSwap && fee <= 0.0f) ? "Phí > 0!" : "";

        if (app.errStationName.empty() && app.errStationAddress.empty() && app.errSwapSlots.empty() && app.errSwapFee.empty()) {
            string savedId;
            if (!app.mapAddIsSwap) {
                savedId = app.sm.generateNextStationId();
                app.sm.addStation(ChargingStation(savedId, app.newStationName, app.newStationAddress, 0.0f, app.newStationLat, app.newStationLon));
                app.autoSave();
                UIMap::SelectMapStation(app, savedId, false, false);
                app.toast.Show("Đã thêm trạm sạc " + savedId + " tại vị trí đã đặt!", UI::TOAST_SUCCESS);
            } else {
                savedId = app.sm.generateNextSwapStationId();
                app.sm.addSwapStation(SwapStation(savedId, app.newStationName, app.newStationAddress,
                                                  slots, slots, fee, 0.0f, app.newStationLat, app.newStationLon));
                app.autoSave();
                UIMap::SelectMapStation(app, savedId, true, false);
                app.toast.Show("Đã thêm tủ đổi pin " + savedId + " tại vị trí đã đặt!", UI::TOAST_SUCCESS);
            }
            app.showMapAddStationModal = false;
            app.errStationName = app.errStationAddress = app.errSwapSlots = app.errSwapFee = "";
            UI::ResetFocus();
        }
    }
}

// =====================================================================
// MÀN HÌNH LỊCH SỬ HÓA ĐƠN TOÀN HỆ THỐNG
// =====================================================================

/**
 * @brief Chức năng: Vẽ và xử lý màn hình Hóa đơn & Thanh toán toàn hệ thống cho Admin.
 *        Nhiệm vụ: Cho phép lọc theo mã hóa đơn/khách hàng/trạm, sắp xếp theo tiền hoặc ngày và hiển thị bảng O(k).
 */
void UIAdmin::DrawInvoices(AppUI& app) {
    DrawSidebar(app);
    DrawHeader(app, "Hóa đơn & Thanh toán", "");

    float startX = S(SIDEBAR_W) + S(26.0f);
    float contentW = (float)GetScreenWidth() - startX - S(26.0f);
    float barY = S(HEADER_H) + S(18.0f);

    int smode = app.sem.getInvoiceSortMode();
    float btnW = S(114.0f);
    float sx = startX + contentW - 4.0f * btnW - 3.0f * S(8.0f);

    bool hasInvFilter = (strlen(app.invoiceSearch) > 0);
    float clearInvW = hasInvFilter ? S(80.0f) : 0.0f;
    float invSearchW = sx - startX - S(10.0f) - (hasInvFilter ? (clearInvW + S(8.0f)) : 0.0f);
    if (invSearchW < S(180.0f)) invSearchW = S(180.0f);

    Rectangle invSearchBox = { startX, barY, invSearchW, S(42.0f) };
    UI::TextBox(invSearchBox, app.invoiceSearch, sizeof(app.invoiceSearch), "Lọc theo mã HĐ, khách hàng hoặc trạm...", UI::TB_NONE, false, false, S(15.5f));

    if (hasInvFilter) {
        if (UI::Button(Rectangle{ startX + invSearchW + S(8.0f), barY, clearInvW, S(42.0f) }, "Xóa lọc", UI::BTN_SECONDARY, false, S(14.5f))) {
            memset(app.invoiceSearch, 0, sizeof(app.invoiceSearch));
        }
    }

    if (UI::SortButton(Rectangle{ sx, barY, btnW, S(42.0f) }, "Tiền tăng", smode == 1 ? 1 : 0)) {
        app.sem.sortInvoicesByAmount(true);
    }
    if (UI::SortButton(Rectangle{ sx + (btnW + S(8.0f)), barY, btnW, S(42.0f) }, "Tiền giảm", smode == 2 ? -1 : 0)) {
        app.sem.sortInvoicesByAmount(false);
    }
    if (UI::SortButton(Rectangle{ sx + 2.0f * (btnW + S(8.0f)), barY, btnW, S(42.0f) }, "Mới nhất", smode == 4 ? -1 : 0)) {
        app.sem.sortInvoicesByDate(false);
    }
    if (UI::SortButton(Rectangle{ sx + 3.0f * (btnW + S(8.0f)), barY, btnW, S(42.0f) }, "Cũ nhất", smode == 3 ? 1 : 0)) {
        app.sem.sortInvoicesByDate(true);
    }

    float tableY = barY + S(54.0f);
    float tableH = (float)GetScreenHeight() - UI::HelpBarHeight() - tableY - S(14.0f);

    string kw = app.invoiceSearch;
    MyVector<Invoice> invs = app.sem.getInvoicesForDisplay();

    /**
     * @struct InvRow
     * @brief Chức năng: Bản ghi đã chuẩn bị sẵn chuỗi hiển thị cho một dòng bảng Hóa đơn.
     *        Nhiệm vụ: Lưu hóa đơn kèm tên khách hàng, tên trạm/cổng và lượng kWh để lọc và vẽ nhanh.
     */
    struct InvRow {
        Invoice inv;
        string custDisplay;
        string stDisplay;
        float kwh;
    };
    MyVector<InvRow> rows;

    for (size_t i = 0; i < invs.size(); ++i) {
        auto& inv = invs[i];
        Customer* cust = app.um.getCustomerById(inv.getCustomerId());
        string custDisplay = cust ? (inv.getCustomerId() + " - " + cust->getName()) : inv.getCustomerId();

        ChargingSession* ses = app.sem.getSessionById(inv.getSessionId());
        string stId = ses ? ses->getStationId() : "";
        string pId = ses ? ses->getPortId() : "";
        float kwh = ses ? ses->getEnergyKWh() : 0.0f;
        ChargingStation* st = (!stId.empty()) ? app.sm.getStationById(stId) : nullptr;
        SwapStation* sw = (!stId.empty() && !st) ? app.sm.getSwapStationById(stId) : nullptr;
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

    tbl.Begin((int)rows.size(), app.scrollAdminInvoices);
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
