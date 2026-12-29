#include "UICustomer.h"
#include "UIMap.h"
#include <cstring>
#include <algorithm>
#include <ctime>
#include <cmath>
#include <cstdlib>

using namespace std;
using namespace Theme;
using namespace UIHelpers;

namespace {

    /**
     * @brief Chức năng: Định dạng khoảng thời gian sạc thực tế (giây) thành chuỗi tiếng Việt gọn đẹp.
     *        Nhiệm vụ: Quy đổi số giây sang dạng giờ/phút/giây (VD: 2g 36p 33s, 57p 24s hoặc 45s)
     *        đồng bộ định dạng với tổng thời lượng sạc dự kiến.
     */
    string formatChargingDuration(double totalSeconds, bool forceHours = false, bool forceMinutes = false) {
        if (totalSeconds < 0.0) totalSeconds = 0.0;
        long long total = (long long)llround(totalSeconds);
        long long h = total / 3600;
        long long m = (total % 3600) / 60;
        long long s = total % 60;
        char buf[64];
        if (forceHours || h > 0) {
            snprintf(buf, sizeof(buf), "%lldg %02lldp %02llds", h, m, s);
        } else if (forceMinutes || m > 0) {
            snprintf(buf, sizeof(buf), "%02lldp %02llds", m, s);
        } else {
            snprintf(buf, sizeof(buf), "%llds", s);
        }
        return string(buf);
    }

} // anonymous namespace

// =====================================================================
// CÀI ĐẶT CÁC LỚP MÀN HÌNH ĐA HÌNH CỦA PHÂN HỆ KHÁCH HÀNG (ISCREEN)
// =====================================================================

/**
 * @brief Chức năng: Khởi tạo màn hình Menu chính của Khách hàng.
 *        Nhiệm vụ: Lưu tham chiếu AppUI để xử lý chuyển tab và vẽ nội dung.
 */
CustomerMenuScreen::CustomerMenuScreen(AppUI& a) : app(a) {}

/**
 * @brief Chức năng: Vẽ giao diện Menu chính của Khách hàng.
 *        Nhiệm vụ: Chuyển tiếp tới UICustomer::DrawMenu(app).
 */
void CustomerMenuScreen::draw() {
    UICustomer::DrawMenu(app);
}

/**
 * @brief Chức năng: Kiểm tra khách hàng có đang ở tab Bản đồ (tab 3) hay không.
 *        Nhiệm vụ: Trả về true nếu customerTab == 3 để kích hoạt điều khiển bản đồ.
 */
bool CustomerMenuScreen::usesMapKeyboard() const {
    return app.customerTab == 3;
}

/**
 * @brief Chức năng: Xử lý phím tắt F1-F4 chuyển tab và F10 Đăng xuất cho Khách hàng.
 *        Nhiệm vụ: Chuyển đúng tab dịch vụ, xóa thông báo cũ và nạp hồ sơ khi mở tab Tài khoản.
 */
void CustomerMenuScreen::handleShortcuts() {
    auto switchTab = [&](int tabIdx) {
        app.customerTab = tabIdx;
        app.customerErrorMsg = "";
        app.customerSuccessMsg = "";
        if (tabIdx == 2) app.loadCustomerProfileFields((Customer*)app.um.getLoggedInUser());
        UI::ResetFocus();
    };
    if (IsKeyPressed(KEY_F1)) switchTab(0);
    else if (IsKeyPressed(KEY_F2)) switchTab(3);
    else if (IsKeyPressed(KEY_F3)) switchTab(1);
    else if (IsKeyPressed(KEY_F4)) switchTab(2);
    else if (IsKeyPressed(KEY_F10)) {
        app.AskConfirm(AppUI::CONFIRM_LOGOUT, "Xác nhận đăng xuất",
                       "Bạn có chắc chắn muốn đăng xuất khỏi tài khoản Khách hàng không?",
                       "Đăng xuất");
    }
}

/**
 * @brief Chức năng: Cung cấp chuỗi hướng dẫn phím tắt theo ngữ cảnh tab hiện tại của Khách hàng.
 *        Nhiệm vụ: Trả về hướng dẫn điều khiển bản đồ khi ở tab 3 hoặc phím điều hướng chuẩn ở các tab còn lại.
 */
string CustomerMenuScreen::getHelpText() const {
    if (app.customerTab == 3) {
        return (app.mapPickMode != MAP_PICK_NONE)
            ? "↑↓←→ / WASD: Di chuyển tâm ngắm  •  +/-: Zoom  •  Enter / Space: Đặt vị trí xuất phát  •  Esc: Hủy"
            : "WASD: Di chuyển bản đồ  •  +/-: Zoom  •  [/]: Đổi trạm  •  P: Đặt vị trí  •  N: Gần nhất";
    }
    return "↑↓←→ / Tab: Di chuyển  •  Enter/Space: Chọn  •  PgUp/PgDn: Cuộn  •  F1-F4: Chuyển mục  •  F10: Đăng xuất";
}

/**
 * @brief Chức năng: Khởi tạo màn hình Đang sạc trực tiếp của Khách hàng.
 *        Nhiệm vụ: Lưu tham chiếu AppUI.
 */
CustomerChargingScreen::CustomerChargingScreen(AppUI& a) : app(a) {}

/**
 * @brief Chức năng: Vẽ màn hình Đang sạc trực tiếp.
 *        Nhiệm vụ: Chuyển tiếp tới UICustomer::DrawCharging(app).
 */
void CustomerChargingScreen::draw() {
    UICustomer::DrawCharging(app);
}

/**
 * @brief Chức năng: Cung cấp gợi ý phím tắt khi xe đang sạc.
 *        Nhiệm vụ: Hướng dẫn nhấn Enter / Space để dừng sạc và thanh toán.
 */
string CustomerChargingScreen::getHelpText() const {
    return "Enter / Space: Dừng sạc & Thanh toán";
}

/**
 * @brief Chức năng: Khởi tạo màn hình Biên lai hóa đơn điện tử.
 *        Nhiệm vụ: Lưu tham chiếu AppUI.
 */
CustomerReceiptScreen::CustomerReceiptScreen(AppUI& a) : app(a) {}

/**
 * @brief Chức năng: Vẽ màn hình Biên lai hóa đơn.
 *        Nhiệm vụ: Chuyển tiếp tới UICustomer::DrawReceipt(app).
 */
void CustomerReceiptScreen::draw() {
    UICustomer::DrawReceipt(app);
}

/**
 * @brief Chức năng: Xử lý phím Esc thoát màn hình Biên lai.
 *        Nhiệm vụ: Đưa khách hàng về STATE_CUSTOMER_MENU và đặt lại Focus.
 */
void CustomerReceiptScreen::handleShortcuts() {
    if (IsKeyPressed(KEY_ESCAPE)) {
        app.currentState = STATE_CUSTOMER_MENU;
        UI::ResetFocus();
    }
}

/**
 * @brief Chức năng: Cung cấp gợi ý phím tắt cho màn hình Biên lai.
 *        Nhiệm vụ: Hiển thị hướng dẫn quay lại trang chính bằng Enter / Space / Esc.
 */
string CustomerReceiptScreen::getHelpText() const {
    return "Enter / Space / Esc: Quay lại trang chính";
}

// =====================================================================
// BỘ KẾT XUẤT GIAO DIỆN KHÁCH HÀNG (UI CUSTOMER)
// =====================================================================

/**
 * @brief Chức năng: Vẽ và xử lý tương tác cho màn hình chính 4 tab của Khách hàng.
 *        Nhiệm vụ: Hiển thị Sidebar, Header, 3 thẻ thông tin phương tiện/pin/ví và xử lý
 *        từng tab: Sạc điện & Đổi pin, Bản đồ & Chỉ đường, Lịch sử hóa đơn và Hồ sơ/Đổi mật khẩu.
 */
void UICustomer::DrawMenu(AppUI& app) {
    Customer* c = (Customer*)app.um.getLoggedInUser();
    if (!c) return;

    float screenW = (float)GetScreenWidth();
    float screenH = (float)GetScreenHeight() - UI::HelpBarHeight();
    float sideW = S(SIDEBAR_W);
    float headerH = S(HEADER_H);

    // --- Sidebar Khách hàng ---
    DrawRectangle(0, 0, (int)sideW, (int)screenH, SIDEBAR);
    Theme::Text("EVC BÁCH KHOA", S(22.0f), S(24.0f), S(20.0f), WHITE, BOLD);
    Theme::Text("Cổng dịch vụ Khách hàng", S(22.0f), S(50.0f), S(13.0f), Color{ 120, 138, 165, 255 }, REGULAR);
    DrawRectangle((int)S(18.0f), (int)S(82.0f), (int)(sideW - S(36.0f)), 1, Color{ 30, 41, 59, 255 });

    float navY = S(100.0f);
    float navH = S(44.0f);
    float navGap = S(8.0f);
    float padX = S(16.0f);

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Trạm sạc & Đổi pin", app.customerTab == 0)) {
        app.customerTab = 0;
        app.customerErrorMsg = "";
        app.customerSuccessMsg = "";
    }
    navY += navH + navGap;

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Bản đồ & Chỉ đường", app.customerTab == 3)) {
        app.customerTab = 3;
        app.customerErrorMsg = "";
        app.customerSuccessMsg = "";
    }
    navY += navH + navGap;

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Lịch sử hóa đơn", app.customerTab == 1)) {
        app.customerTab = 1;
        app.customerErrorMsg = "";
        app.customerSuccessMsg = "";
    }
    navY += navH + navGap;

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Tài khoản & Xe", app.customerTab == 2)) {
        app.customerTab = 2;
        app.customerErrorMsg = "";
        app.customerSuccessMsg = "";
        app.loadCustomerProfileFields(c);
    }

    // --- Header Khách hàng ---
    float startX = sideW;
    float headerW = screenW - startX;
    DrawRectangle((int)startX, 0, (int)headerW, (int)headerH, SURFACE);
    DrawRectangle((int)startX, (int)headerH - 1, (int)headerW, 1, BORDER_SOFT);

    const char* tabTitles[4] = {
        "Trạm sạc & Tủ đổi pin",
        "Lịch sử hóa đơn của tôi",
        "Tài khoản & Phương tiện",
        "Bản đồ trạm sạc Đà Nẵng"
    };
    int safeTab = (app.customerTab >= 0 && app.customerTab < 4) ? app.customerTab : 0;
    Theme::Text(tabTitles[safeTab], startX + S(28.0f), (headerH - S(23.0f)) / 2.0f - 1.0f, S(23.0f), TEXT, BOLD);

    float rightEdge = screenW - S(28.0f);
    float btnW = S(112.0f);
    float btnH = S(38.0f);
    Rectangle logoutBtn = { rightEdge - btnW, (headerH - btnH) / 2.0f, btnW, btnH };
    if (UI::Button(logoutBtn, "Đăng xuất", UI::BTN_SECONDARY, false, S(15.5f))) {
        app.AskConfirm(AppUI::CONFIRM_LOGOUT, "Xác nhận đăng xuất",
                       "Bạn có chắc chắn muốn đăng xuất khỏi tài khoản Khách hàng không?",
                       "Đăng xuất");
    }

    string roleStr = c->getVehicleTypeName();
    float badgeFs = S(13.5f);
    float badgeW = UI::BadgeWidth(roleStr, badgeFs);
    float badgeH = badgeFs + S(10.0f);
    float badgeX = logoutBtn.x - badgeW - S(14.0f);
    bool isMoto = (c->getVehicleType() == VEHICLE_MOTORBIKE);
    UI::Badge(badgeX, (headerH - badgeH) / 2.0f, roleStr, isMoto ? VIOLET_ACCENT : PRIMARY, isMoto ? VIOLET_SOFT : PRIMARY_SOFT, badgeFs);

    Theme::TextRightAligned(c->getName(), badgeX - S(12.0f), (headerH - S(16.5f)) / 2.0f - 1.0f, S(16.5f), TEXT, BOLD);

    // --- Khu vực nội dung chính ---
    float contentX = sideW + S(26.0f);
    float contentW = screenW - contentX - S(26.0f);
    float contentTopY = headerH + S(18.0f);

    if (app.customerTab == 3) {
        Rectangle mapPanelArea = { contentX, contentTopY, contentW, screenH - contentTopY - S(16.0f) };
        UIMap::DrawStationMapPanel(app, mapPanelArea, false);
        return;
    }

    // 2 thẻ thông tin nhanh của khách hàng (bỏ thẻ Mức pin hiện tại)
    float sGap = S(18.0f);
    float sCardW = (contentW - sGap) / 2.0f;
    float sCardH = S(92.0f);

    Rectangle cCard1 = { contentX, contentTopY, sCardW, sCardH };
    Theme::AccentCard(cCard1, PRIMARY, 12.0f);
    Theme::Text("Phương tiện đăng ký", cCard1.x + S(20.0f), cCard1.y + S(16.0f), S(14.5f), TEXT_SECONDARY, REGULAR);
    string vehicleSummary = TextFormat("%s (%s) • %.1f kWh",
                                       c->getCarModel().c_str(),
                                       c->getLicensePlate().c_str(),
                                       c->getBatteryCapacity());
    Theme::Text(Theme::TextFit(vehicleSummary, sCardW - S(34.0f), S(21.0f), BOLD),
                cCard1.x + S(20.0f), cCard1.y + S(44.0f), S(21.0f), TEXT, BOLD);

    Rectangle cCard2 = { contentX + sCardW + sGap, contentTopY, sCardW, sCardH };
    Theme::AccentCard(cCard2, WARNING, 12.0f);
    Theme::Text("Số dư ví điện tử", cCard2.x + S(20.0f), cCard2.y + S(16.0f), S(14.5f), TEXT_SECONDARY, REGULAR);
    Theme::Text(Theme::TextFit(formatMoney(c->getBalance()), sCardW - S(34.0f), S(22.0f), BOLD),
                cCard2.x + S(20.0f), cCard2.y + S(44.0f), S(22.0f), SUCCESS, BOLD);

    contentTopY += sCardH + S(18.0f);

    if (!app.customerErrorMsg.empty()) {
        Rectangle banner = { contentX, contentTopY, contentW, S(40.0f) };
        Theme::RoundRect(banner, S(8.0f), DANGER_SOFT);
        Theme::RoundRectLines(banner, S(8.0f), 1.2f, DANGER);
        Theme::Text(app.customerErrorMsg, contentX + S(16.0f), contentTopY + S(11.0f), S(15.5f), DANGER, BOLD);
        contentTopY += S(50.0f);
    } else if (!app.customerSuccessMsg.empty()) {
        Rectangle banner = { contentX, contentTopY, contentW, S(40.0f) };
        Theme::RoundRect(banner, S(8.0f), SUCCESS_SOFT);
        Theme::RoundRectLines(banner, S(8.0f), 1.2f, SUCCESS);
        Theme::Text(app.customerSuccessMsg, contentX + S(16.0f), contentTopY + S(11.0f), S(15.5f), SUCCESS, BOLD);
        contentTopY += S(50.0f);
    }

    // --- Tab 0: Trạm sạc điện & Tủ đổi pin ---
    if (app.customerTab == 0) {
        float listH = screenH - contentTopY - S(18.0f);
        Rectangle viewArea = { contentX, contentTopY, contentW, listH };

        float totalContentH = S(36.0f);
        for (auto& st : app.sm.getStations()) {
            totalContentH += S(52.0f);
            if (st.getPorts().empty()) totalContentH += S(40.0f);
            else totalContentH += (float)st.getPorts().size() * S(48.0f);
            totalContentH += S(12.0f);
        }
        totalContentH += S(46.0f) + (float)app.sm.getSwapStations().size() * S(56.0f) + S(20.0f);

        UI::ScrollArea(viewArea, totalContentH, app.scrollCustomerStations);
        float boxW = contentW - S(14.0f);

        UI::BeginClip(Rectangle{ viewArea.x, viewArea.y, viewArea.width - S(10.0f), viewArea.height });
        float y = contentTopY - app.scrollCustomerStations;

        Theme::Text("I. Hệ thống trạm sạc điện (Phục vụ Ô tô điện & Xe máy điện)", contentX, y + S(4.0f), S(18.0f), PRIMARY, BOLD);
        y += S(32.0f);

        for (auto& st : app.sm.getStations()) {
            Rectangle stCard = { contentX, y, boxW, S(46.0f) };
            Theme::AccentCard(stCard, PRIMARY, 10.0f);

            float stKWh = fmaxf(st.getTotalKWh(), app.sem.getStationTotalKWh(st.getStationId()));
            float routeBtnW = S(104.0f);
            float routeBtnX = contentX + boxW - routeBtnW - S(12.0f);
            string kwhStr = TextFormat("%.2f kWh", stKWh);
            float kwhRightX = routeBtnX - S(14.0f);
            float maxTitleW = kwhRightX - (contentX + S(18.0f)) - S(95.0f);
            string stTitle = TextFormat("[%s] %s  –  %s", st.getStationId().c_str(), st.getName().c_str(), st.getAddress().c_str());
            Theme::Text(Theme::TextFit(stTitle, maxTitleW, S(16.0f), BOLD),
                        contentX + S(18.0f), y + S(13.0f), S(16.0f), TEXT, BOLD);
            Theme::TextRightAligned(kwhStr, kwhRightX, y + S(14.0f), S(14.5f), VIOLET_ACCENT, BOLD);
            if (UI::Button(Rectangle{ routeBtnX, y + S(7.0f), routeBtnW, S(32.0f) }, "Chỉ đường", UI::BTN_SECONDARY, false, S(13.5f))) {
                app.customerTab = 3;
                UIMap::SelectMapStation(app, st.getStationId(), false, true);
                UI::ResetFocus();
                UI::EndClip();
                return;
            }
            y += S(52.0f);

            if (st.getPorts().empty()) {
                Theme::Text("  (Trạm hiện chưa có cổng sạc nào)", contentX + S(24.0f), y + S(10.0f), S(15.0f), TEXT_MUTED, REGULAR);
                y += S(40.0f);
            } else {
                for (auto& p : st.getPorts()) {
                    float portBoxW = boxW - S(22.0f);
                    Rectangle pRect = { contentX + S(22.0f), y, portBoxW, S(42.0f) };
                    Theme::AccentCard(pRect, portStatusColor(p.getStatus()), 8.0f);

                    string typeStr = (p.getType() == AC_STANDARD) ? "AC Standard" : ((p.getType() == DC_FAST) ? "DC Fast" : "Supercharge");
                    Theme::Text(TextFormat("Trụ %s  •  %s (%.1f kW)", p.getPortId().c_str(), typeStr.c_str(), p.getPowerKW()),
                                pRect.x + S(18.0f), y + S(12.0f), S(16.0f), TEXT, BOLD);
                    Theme::Text(TextFormat("Đơn giá: %s/kWh", formatMoney(p.getPricePerKWh()).c_str()),
                                pRect.x + S(255.0f), y + S(12.0f), S(15.5f), TEXT_SECONDARY, REGULAR);

                    float chargeBtnW = S(148.0f);
                    string stText = (p.getStatus() == AVAILABLE) ? "Trống" : ((p.getStatus() == OCCUPIED) ? "Đang sạc" : "Bảo trì");
                    float stBadgeW = UI::BadgeWidth(stText, S(13.5f));
                    drawPortStatusBadge(pRect.x + portBoxW - chargeBtnW - S(26.0f) - stBadgeW, y + S(9.0f), p.getStatus());

                    if (p.getStatus() == AVAILABLE) {
                        if (UI::Button(Rectangle{ pRect.x + portBoxW - chargeBtnW - S(12.0f), y + S(5.0f), chargeBtnW, S(32.0f) },
                                       "Bắt đầu sạc", UI::BTN_PRIMARY, false, S(14.5f))) {
                            if (c->getBalance() < 10000.0f) {
                                app.customerErrorMsg = "Số dư tài khoản không đủ (Tối thiểu 10.000 VND)! Vui lòng liên hệ Quản trị viên để nạp tiền.";
                                app.toast.Show(app.customerErrorMsg, UI::TOAST_ERROR);
                            } else {
                                app.customerErrorMsg = "";
                                app.customerSuccessMsg = "";
                                app.OpenStartChargeModal(st.getStationId(), p.getPortId());
                                UI::EndClip();
                                return;
                            }
                        }
                    } else if (p.getStatus() == OCCUPIED) {
                        Theme::TextRightAligned("Đang có xe sạc", pRect.x + portBoxW - S(16.0f), y + S(12.0f), S(15.0f), DANGER, BOLD);
                    } else {
                        Theme::TextRightAligned("Tạm ngưng bảo trì", pRect.x + portBoxW - S(16.0f), y + S(12.0f), S(15.0f), WARNING, BOLD);
                    }
                    y += S(48.0f);
                }
            }
            y += S(12.0f);
        }

        y += S(6.0f);
        Theme::Text("II. Hệ thống tủ đổi pin nhanh (Chỉ dành cho Xe máy điện)", contentX, y + S(4.0f), S(18.0f), VIOLET_ACCENT, BOLD);
        y += S(32.0f);

        for (auto& sw : app.sm.getSwapStations()) {
            int availBat = sw.getAvailableBatteries();
            Rectangle swCard = { contentX, y, boxW, S(50.0f) };
            Theme::AccentCard(swCard, availBat > 0 ? SUCCESS : DANGER, 10.0f);

            float swapBtnW = S(148.0f);
            string batStr = TextFormat("Pin sẵn sàng: %d/%d", availBat, sw.getTotalSlots());
            float batBadgeW = UI::BadgeWidth(batStr, S(13.5f));
            float batBadgeX = contentX + boxW - swapBtnW - S(26.0f) - batBadgeW;

            Theme::Text(Theme::TextFit(TextFormat("[%s] %s  –  %s", sw.getStationId().c_str(), sw.getName().c_str(), sw.getAddress().c_str()),
                                       batBadgeX - (contentX + S(28.0f)), S(16.5f), BOLD),
                        contentX + S(18.0f), y + S(8.0f), S(16.5f), TEXT, BOLD);
            Theme::Text(TextFormat("Phí đổi pin: %s / lần", formatMoney(sw.getSwapFee()).c_str()),
                        contentX + S(18.0f), y + S(28.0f), S(14.5f), TEXT_SECONDARY, REGULAR);

            UI::Badge(batBadgeX, y + S(13.0f), batStr,
                      availBat > 0 ? SUCCESS : DANGER, availBat > 0 ? SUCCESS_SOFT : DANGER_SOFT, S(13.5f));

            if (UI::Button(Rectangle{ contentX + boxW - swapBtnW - S(12.0f), y + S(8.0f), swapBtnW, S(34.0f) },
                           "Đổi pin ngay", UI::BTN_ACCENT, availBat <= 0, S(14.5f))) {
                string swapMsg;
                float swKWh = 0.0f, swCost = 0.0f;
                if (app.sem.swapBattery(c->getId(), sw.getStationId(), app.sm, app.um, swapMsg, swKWh, swCost)) {
                    Invoice* lastInv = app.sem.getLastInvoice(c->getId());
                    app.receiptInvoiceId = lastInv ? lastInv->getInvoiceId() : "INV_SWAP";
                    app.receiptStationName = sw.getName();
                    app.receiptPortId = "Tủ đổi pin (" + sw.getStationId() + ")";
                    app.receiptKWh = swKWh;
                    app.receiptCost = swCost;
                    app.receiptRemainingBal = c->getBalance();
                    app.receiptFinalBatPct = c->getBatteryPercent();
                    app.receiptStopReason = swapMsg;
                    app.customerErrorMsg = "";
                    app.autoSave();
                    app.toast.Show("Đổi pin xe máy điện thành công!", UI::TOAST_SUCCESS);
                    UI::EndClip();
                    UI::ResetFocus();
                    app.currentState = STATE_CUSTOMER_RECEIPT;
                    return;
                } else {
                    app.customerSuccessMsg = "";
                    app.customerErrorMsg = swapMsg;
                    app.toast.Show(swapMsg, UI::TOAST_ERROR);
                }
            }
            y += S(56.0f);
        }

        UI::EndClip();
    }

    // --- Tab 1: Lịch sử hóa đơn của khách hàng ---
    else if (app.customerTab == 1) {
        float tableH = screenH - contentTopY - S(18.0f);

        MyVector<Invoice> myInvs = app.sem.getInvoicesByCustomer(c->getId());
        Invoice* latestInv = app.sem.getLastInvoice(c->getId());

        const UI::TableColumn cols[] = {
            { "Mã hóa đơn",        1.3f, false },
            { "Mã phiên",          1.3f, false },
            { "Điểm dịch vụ",      2.2f, false },
            { "Điện năng",         1.0f, true  },
            { "Số tiền thanh toán",1.4f, true  },
            { "Thời gian lập",     1.5f, true  }
        };
        UI::Table tbl(Rectangle{ contentX, contentTopY, contentW, tableH }, cols, 6, S(48.0f));
        tbl.SetSortIndicator(5, -1);
        tbl.Begin((int)myInvs.size(), app.scrollCustomerInvoices);

        if (myInvs.empty()) {
            tbl.EmptyMessage("Bạn chưa có hóa đơn nào trong hệ thống.");
        } else {
            int n = (int)myInvs.size();
            for (int r = tbl.FirstVisibleRow(); r <= tbl.LastVisibleRow(); ++r) {
                auto& inv = myInvs[(size_t)(n - 1 - r)];
                ChargingSession* ses = app.sem.getSessionById(inv.getSessionId());
                string stId = ses ? ses->getStationId() : "";
                string pId = ses ? ses->getPortId() : "";
                float kwh = ses ? ses->getEnergyKWh() : 0.0f;
                ChargingStation* st = (!stId.empty()) ? app.sm.getStationById(stId) : nullptr;
                SwapStation* sw = (!stId.empty() && !st) ? app.sm.getSwapStationById(stId) : nullptr;
                string stName = st ? st->getName() : (sw ? sw->getName() : stId);
                string stInfo = !stName.empty() ? (stName + " (" + pId + ")") : "--";

                string invLabel = inv.getInvoiceId();
                if (latestInv && latestInv->getInvoiceId() == inv.getInvoiceId()) {
                    invLabel += " (Mới nhất)";
                }

                tbl.Cell(r, 0, invLabel, PRIMARY, BOLD);
                tbl.Cell(r, 1, inv.getSessionId(), TEXT_SECONDARY, REGULAR);
                tbl.Cell(r, 2, stInfo, TEXT, REGULAR);
                tbl.Cell(r, 3, TextFormat("%.2f kWh", kwh), VIOLET_ACCENT, BOLD);
                tbl.Cell(r, 4, formatMoney(inv.getTotalAmount()), SUCCESS, BOLD);
                tbl.Cell(r, 5, formatTime(inv.getDate()), TEXT_SECONDARY, REGULAR);
            }
        }
        tbl.End();
    }

    // --- Tab 2: Cập nhật thông tin xe & đổi mật khẩu ---
    else if (app.customerTab == 2) {
        float colW = (contentW - S(20.0f)) / 2.0f;
        float boxH = fminf(S(440.0f), screenH - contentTopY - S(16.0f));
        float padX = S(24.0f);
        float btnH = S(40.0f);
        float btnY = contentTopY + boxH - btnH - S(16.0f);

        Rectangle card1 = { contentX, contentTopY, colW, boxH };
        Theme::AccentCard(card1, PRIMARY, 12.0f);
        Theme::Text("CẬP NHẬT THÔNG TIN & PHƯƠNG TIỆN", card1.x + padX, card1.y + S(16.0f), S(18.0f), PRIMARY, BOLD);

        float lx = card1.x + padX;
        float labelW = S(164.0f);
        float rx = lx + labelW;
        float iw = (card1.x + card1.width - padX) - rx;

        float topStart = card1.y + S(52.0f);
        float availRowsH = (btnY - S(12.0f)) - topStart;
        float rowStep = fminf(S(46.0f), floorf(availRowsH / 6.0f));
        float inputH = fmaxf(S(30.0f), fminf(S(38.0f), rowStep - S(8.0f)));
        float lblOffY = (inputH - S(15.0f)) / 2.0f;
        float fy = topStart;

        Theme::Text("Họ và tên *", lx, fy + lblOffY, S(15.0f), TEXT_SECONDARY, BOLD);
        UI::TextBox(Rectangle{ rx, fy, iw, inputH }, app.custProfileName, 64, "Nhập họ và tên...", UI::TB_NONE, false, !app.errProfileName.empty(), S(15.0f));
        fy += rowStep;

        Theme::Text("Số điện thoại", lx, fy + lblOffY, S(15.0f), TEXT_SECONDARY, BOLD);
        UI::TextBox(Rectangle{ rx, fy, iw, inputH }, app.custProfilePhone, 32, "Nhập số điện thoại...", UI::TB_NONE, false, false, S(15.0f));
        fy += rowStep;

        Theme::Text("Biển số xe", lx, fy + lblOffY, S(15.0f), TEXT_SECONDARY, BOLD);
        UI::TextBox(Rectangle{ rx, fy, iw, inputH }, app.custProfilePlate, 32, "Nhập biển số xe...", UI::TB_NONE, false, false, S(15.0f));
        fy += rowStep;

        Theme::Text("Dòng xe điện", lx, fy + lblOffY, S(15.0f), TEXT_SECONDARY, BOLD);
        UI::TextBox(Rectangle{ rx, fy, iw, inputH }, app.custProfileCarModel, 32, "VD: VinFast VF8 / Feliz S", UI::TB_NONE, false, false, S(15.0f));
        fy += rowStep;

        Theme::Text("Dung lượng (kWh) *", lx, fy + lblOffY, S(15.0f), TEXT_SECONDARY, BOLD);
        UI::TextBox(Rectangle{ rx, fy, iw, inputH }, app.custProfileBattery, 32, "VD: 75.0", UI::TB_NUMERIC, false, !app.errProfileBattery.empty(), S(15.0f));
        fy += rowStep;

        float hw = floorf((iw - S(10.0f)) / 2.0f);
        float hw2 = iw - S(10.0f) - hw;
        Theme::Text("Loại phương tiện", lx, fy + lblOffY, S(15.0f), TEXT_SECONDARY, BOLD);
        if (UI::Button(Rectangle{ rx, fy, hw, inputH }, "Ô tô điện",
                       app.custProfileVehicleType == 0 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(14.5f))) {
            app.custProfileVehicleType = 0;
        }
        if (UI::Button(Rectangle{ rx + hw + S(10.0f), fy, hw2, inputH }, "Xe máy điện",
                       app.custProfileVehicleType == 1 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(14.5f))) {
            app.custProfileVehicleType = 1;
        }

        if (UI::Button(Rectangle{ rx, btnY, iw, btnH }, "Lưu thông tin xe", UI::BTN_PRIMARY, false, S(15.5f))) {
            app.errProfileName = (strlen(app.custProfileName) == 0) ? "Họ tên không được để trống!" : "";
            float cap = (float)atof(app.custProfileBattery);
            app.errProfileBattery = (cap <= 0.0f) ? "Dung lượng pin > 0!" : "";

            if (app.errProfileName.empty() && app.errProfileBattery.empty()) {
                app.um.updateCustomer(c->getId(), app.custProfileName, app.custProfilePhone,
                                      app.custProfilePlate, app.custProfileCarModel, cap,
                                      c->getBatteryPercent(), "", app.custProfileVehicleType);
                app.autoSave();
                app.customerErrorMsg = "";
                app.customerSuccessMsg = "Đã cập nhật thông tin phương tiện (" + c->getVehicleTypeName() + ") thành công!";
                app.toast.Show(app.customerSuccessMsg, UI::TOAST_SUCCESS);
            } else {
                app.customerErrorMsg = !app.errProfileName.empty() ? app.errProfileName : app.errProfileBattery;
            }
        }

        float col2X = contentX + colW + S(20.0f);
        Rectangle card2 = { col2X, contentTopY, colW, boxH };
        Theme::AccentCard(card2, WARNING, 12.0f);
        Theme::Text("ĐỔI MẬT KHẨU ĐĂNG NHẬP", card2.x + padX, card2.y + S(16.0f), S(18.0f), TEXT, BOLD);

        float p1Y = card2.y + S(58.0f);
        float passH = S(40.0f);
        UI::FieldLabel(card2.x + padX, p1Y, "Mật khẩu hiện tại", true);
        UI::TextBox(Rectangle{ card2.x + padX, p1Y + S(24.0f), card2.width - 2.0f * padX, passH }, app.custOldPassword, 64,
                    "Nhập mật khẩu đang sử dụng...", UI::TB_PASSWORD, false, !app.errOldPass.empty(), S(15.5f));
        UI::FieldError(card2.x + padX, p1Y + S(68.0f), app.errOldPass);

        float p2Y = card2.y + S(152.0f);
        UI::FieldLabel(card2.x + padX, p2Y, "Mật khẩu mới", true);
        UI::TextBox(Rectangle{ card2.x + padX, p2Y + S(24.0f), card2.width - 2.0f * padX, passH }, app.custNewPassword, 64,
                    "Nhập mật khẩu mới...", UI::TB_PASSWORD, false, !app.errNewPass.empty(), S(15.5f));
        UI::FieldError(card2.x + padX, p2Y + S(68.0f), app.errNewPass);

        if (UI::Button(Rectangle{ card2.x + padX, btnY, S(220.0f), btnH }, "Xác nhận đổi mật khẩu", UI::BTN_PRIMARY, false, S(15.5f))) {
            app.errOldPass = "";
            app.errNewPass = "";
            if (!c->checkPassword(app.custOldPassword)) {
                app.errOldPass = "Mật khẩu hiện tại không chính xác!";
                app.customerErrorMsg = app.errOldPass;
                app.customerSuccessMsg = "";
            } else if (strlen(app.custNewPassword) == 0) {
                app.errNewPass = "Mật khẩu mới không được để trống!";
                app.customerErrorMsg = app.errNewPass;
                app.customerSuccessMsg = "";
            } else {
                c->setPassword(app.custNewPassword);
                app.autoSave();
                memset(app.custOldPassword, 0, sizeof(app.custOldPassword));
                memset(app.custNewPassword, 0, sizeof(app.custNewPassword));
                app.customerErrorMsg = "";
                app.customerSuccessMsg = "Đổi mật khẩu thành công!";
                app.toast.Show(app.customerSuccessMsg, UI::TOAST_SUCCESS);
            }
        }
    }
}

// =====================================================================
// HỘP THOẠI CHỌN CỔNG SẠC & NHẬP % PIN HIỆN TẠI TRƯỚC KHI BẮT ĐẦU SẠC
// =====================================================================

/**
 * @brief Chức năng: Hiển thị hộp thoại Modal cho phép chọn cổng sạc và nhập % pin hiện tại mỗi lần sạc.
 *        Nhiệm vụ: Liệt kê toàn bộ cổng sạc của trạm để khách chọn cổng trống mong muốn, hiển thị thông số
 *        cổng đang chọn và ước lượng kWh/chi phí theo thời gian thực, xác thực % pin trong [0, 99.9],
 *        khởi tạo phiên sạc qua SessionManager::startSession, lưu CSV và chuyển sang màn hình Đang sạc.
 */
void UICustomer::DrawStartChargeModal(AppUI& app) {
    Customer* c = (Customer*)app.um.getLoggedInUser();
    ChargingStation* st = app.sm.getStationById(app.chargeTargetStationId);
    if (!c || !st) {
        app.showStartChargeModal = false;
        UI::ResetFocus();
        return;
    }

    // Tự động chọn cổng trống đầu tiên nếu cổng đang trỏ không còn hợp lệ hoặc không trống
    ChargingPort* selectedPort = st->getPortById(app.chargeTargetPortId);
    if (!selectedPort || selectedPort->getStatus() != AVAILABLE) {
        selectedPort = nullptr;
        app.chargeTargetPortId = "";
        for (auto& pt : st->getPorts()) {
            if (pt.getStatus() == AVAILABLE) {
                selectedPort = &pt;
                app.chargeTargetPortId = pt.getPortId();
                break;
            }
        }
    }

    int nPorts = (int)st->getPorts().size();
    int cols = 2;
    int nRows = (nPorts > 0) ? ((nPorts + cols - 1) / cols) : 1;
    float portBtnH = S(40.0f);
    float portRowGap = S(8.0f);
    float gridContentH = (float)nRows * portBtnH + (float)(nRows - 1) * portRowGap;
    float maxGridH = S(136.0f);
    bool needPortScroll = (gridContentH > maxGridH + 1.0f);
    float gridViewH = needPortScroll ? maxGridH : gridContentH;

    float modalW = S(640.0f);
    float modalH = S(390.0f) + gridViewH;
    Rectangle body = UI::ModalPanel("CHỌN CỔNG SẠC & NHẬP % PIN HIỆN TẠI", modalW, modalH, PRIMARY);
    float cy = body.y;

    // 1. Thông tin trạm sạc & phương tiện khách hàng
    Theme::Text(Theme::TextFit(TextFormat("Trạm: %s (%s)", st->getName().c_str(), st->getStationId().c_str()),
                               body.width, S(16.5f), BOLD),
                body.x, cy, S(16.5f), TEXT, BOLD);
    cy += S(24.0f);
    Theme::Text(Theme::TextFit(TextFormat("Phương tiện: %s (%s) • Pin: %.1f kWh • Ví: %s",
                                          c->getCarModel().c_str(), c->getLicensePlate().c_str(),
                                          c->getBatteryCapacity(), formatMoney(c->getBalance()).c_str()),
                               body.width, S(14.0f), REGULAR),
                body.x, cy, S(14.0f), TEXT_SECONDARY, REGULAR);
    cy += S(30.0f);

    // 2. Khu vực chọn cổng sạc trong trạm
    UI::FieldLabel(body.x, cy, "Chọn cổng sạc tại trạm", true);
    cy += S(22.0f);

    if (nPorts == 0) {
        Rectangle emptyBox = { body.x, cy, body.width, gridViewH };
        Theme::RoundRect(emptyBox, S(8.0f), DANGER_SOFT);
        Theme::TextCenteredIn("Trạm hiện chưa có cổng sạc nào!", emptyBox, S(14.5f), DANGER, BOLD);
    } else {
        Rectangle gridRect = { body.x, cy, body.width, gridViewH };
        float usableGridW = body.width;
        if (needPortScroll) {
            UI::ScrollArea(gridRect, gridContentH + S(4.0f), app.scrollChargePorts);
            UI::BeginClip(Rectangle{ gridRect.x, gridRect.y, gridRect.width - S(10.0f), gridRect.height });
            usableGridW = gridRect.width - S(12.0f);
        } else {
            app.scrollChargePorts = 0.0f;
        }

        float colGap = S(10.0f);
        float btnW = floorf((usableGridW - colGap) / (float)cols);
        const MyVector<ChargingPort>& ports = st->getPorts();

        for (int i = 0; i < nPorts; ++i) {
            const ChargingPort& pt = ports[(size_t)i];
            int r = i / cols;
            int col = i % cols;
            float bx = body.x + (float)col * (btnW + colGap);
            float by = cy + (float)r * (portBtnH + portRowGap) - app.scrollChargePorts;

            bool isAvail = (pt.getStatus() == AVAILABLE);
            bool isSel = isAvail && (pt.getPortId() == app.chargeTargetPortId);

            string shortType = (pt.getType() == AC_STANDARD) ? "AC"
                             : ((pt.getType() == DC_FAST) ? "DC Fast" : "Super");
            string btnLabel;
            if (isAvail) {
                btnLabel = TextFormat("%s • %s %.0fkW (%s)",
                                      pt.getPortId().c_str(), shortType.c_str(),
                                      pt.getPowerKW(), formatMoney(pt.getPricePerKWh()).c_str());
            } else if (pt.getStatus() == OCCUPIED) {
                btnLabel = TextFormat("%s • Đang sạc (%.0fkW)", pt.getPortId().c_str(), pt.getPowerKW());
            } else {
                btnLabel = TextFormat("%s • Bảo trì (%.0fkW)", pt.getPortId().c_str(), pt.getPowerKW());
            }

            if (UI::Button(Rectangle{ bx, by, btnW, portBtnH }, btnLabel,
                           isSel ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, !isAvail, S(13.5f))) {
                app.chargeTargetPortId = pt.getPortId();
                selectedPort = st->getPortById(app.chargeTargetPortId);
            }
        }

        if (needPortScroll) {
            UI::EndClip();
        }
    }
    cy += gridViewH + S(10.0f);

    // 3. Dải tóm tắt cổng sạc đang chọn
    Rectangle selPill = { body.x, cy, body.width, S(34.0f) };
    if (selectedPort) {
        string fullType = (selectedPort->getType() == AC_STANDARD) ? "AC Standard"
                        : ((selectedPort->getType() == DC_FAST) ? "DC Fast" : "Supercharge");
        string selTxt = TextFormat("Đang chọn: Cổng %s • %s (%.1f kW) • Đơn giá: %s/kWh",
                                   selectedPort->getPortId().c_str(), fullType.c_str(),
                                   selectedPort->getPowerKW(), formatMoney(selectedPort->getPricePerKWh()).c_str());
        Theme::RoundRect(selPill, S(8.0f), INFO_SOFT);
        Theme::RoundRectLines(selPill, S(8.0f), 1.2f, PRIMARY);
        Theme::Text(Theme::TextFit(selTxt, selPill.width - S(20.0f), S(14.0f), BOLD),
                    selPill.x + S(12.0f), selPill.y + S(9.0f), S(14.0f), PRIMARY, BOLD);
    } else {
        Theme::RoundRect(selPill, S(8.0f), DANGER_SOFT);
        Theme::RoundRectLines(selPill, S(8.0f), 1.2f, DANGER);
        Theme::Text("Trạm hiện không còn cổng sạc nào trống!", selPill.x + S(12.0f), selPill.y + S(9.0f), S(14.0f), DANGER, BOLD);
    }
    cy += S(46.0f);

    // 4. Ô nhập % pin hiện tại
    UI::FieldLabel(body.x, cy, "Phần trăm pin hiện tại của xe (%)", true);
    cy += S(22.0f);

    bool enterPct = UI::TextBox(Rectangle{ body.x, cy, body.width, S(42.0f) },
                                app.chargeInputBatPct, sizeof(app.chargeInputBatPct),
                                "Nhập % pin hiện tại (từ 0 đến 99)...",
                                UI::TB_NUMERIC, false, !app.errChargeBatPct.empty(), S(16.0f));
    cy += S(48.0f);

    if (!app.errChargeBatPct.empty()) {
        UI::FieldError(body.x, cy, app.errChargeBatPct);
    } else if (selectedPort && strlen(app.chargeInputBatPct) > 0) {
        char* endPtr = nullptr;
        double previewPct = strtod(app.chargeInputBatPct, &endPtr);
        if (endPtr != app.chargeInputBatPct && *endPtr == '\0' && previewPct >= 0.0 && previewPct < 99.9) {
            float cap = (c->getBatteryCapacity() > 0.0f) ? c->getBatteryCapacity() : 75.0f;
            float needKWh = cap * (100.0f - (float)previewPct) / 100.0f;
            float pwrKW = (selectedPort->getPowerKW() > 0.0f) ? selectedPort->getPowerKW() : 22.0f;
            double estRealSec = ((double)needKWh / (double)pwrKW) * 3600.0;
            float estCost = needKWh * selectedPort->getPricePerKWh();
            string estTxt = TextFormat("Cần nạp: %.2f kWh • Thời gian: %s • Ước tính: %s",
                                       needKWh, formatChargingDuration(estRealSec).c_str(), formatMoney(estCost).c_str());
            Theme::Text(Theme::TextFit(estTxt, body.width, S(14.0f), BOLD), body.x, cy, S(14.0f), SUCCESS, BOLD);
        }
    }

    // 5. Nút Hủy bỏ & Xác nhận sạc
    float btnY = body.y + body.height - S(44.0f);
    float confirmW = S(180.0f);
    float cancelW = S(115.0f);
    float cancelX = body.x + body.width - confirmW - S(12.0f) - cancelW;
    float confirmX = body.x + body.width - confirmW;

    bool doCancel = UI::Button(Rectangle{ cancelX, btnY, cancelW, S(44.0f) }, "Hủy bỏ", UI::BTN_SECONDARY, false, S(15.5f))
                    || IsKeyPressed(KEY_ESCAPE);
    bool doConfirm = UI::Button(Rectangle{ confirmX, btnY, confirmW, S(44.0f) }, "Xác nhận sạc",
                                UI::BTN_PRIMARY, selectedPort == nullptr, S(15.5f))
                     || (selectedPort != nullptr && enterPct);

    if (doCancel) {
        app.showStartChargeModal = false;
        app.errChargeBatPct = "";
        UI::ResetFocus();
        return;
    }

    if (doConfirm) {
        if (!selectedPort || selectedPort->getStatus() != AVAILABLE) {
            app.errChargeBatPct = "Vui lòng chọn một cổng sạc đang trống!";
            return;
        }
        if (strlen(app.chargeInputBatPct) == 0) {
            app.errChargeBatPct = "Vui lòng nhập phần trăm pin hiện tại trước khi sạc!";
            return;
        }
        char* endPtr = nullptr;
        double parsedPct = strtod(app.chargeInputBatPct, &endPtr);
        if (endPtr == app.chargeInputBatPct || *endPtr != '\0') {
            app.errChargeBatPct = "Giá trị phần trăm pin không hợp lệ!";
            return;
        }
        if (parsedPct < 0.0 || parsedPct > 100.0) {
            app.errChargeBatPct = "Phần trăm pin phải nằm trong khoảng từ 0 đến 100%!";
            return;
        }
        if (parsedPct >= 99.9) {
            app.errChargeBatPct = "Pin xe đã đầy 100%, không cần sạc thêm!";
            return;
        }
        if (c->getBalance() < 10000.0f) {
            app.errChargeBatPct = "Số dư ví không đủ (Tối thiểu 10.000 VND)!";
            return;
        }

        if (app.sem.startSession(c->getId(), app.chargeTargetStationId, selectedPort->getPortId(),
                                 app.sm, app.um, (float)parsedPct)) {
            app.showStartChargeModal = false;
            app.errChargeBatPct = "";
            app.customerErrorMsg = "";
            app.customerSuccessMsg = "";
            app.autoSave();
            UI::ResetFocus();
            app.currentState = STATE_CUSTOMER_CHARGING;
        } else {
            app.errChargeBatPct = "Không thể bắt đầu phiên sạc tại cổng này!";
        }
    }
}

// =====================================================================
// MÀN HÌNH ĐANG SẠC TRỰC TIẾP (REAL-TIME CHARGING)
// =====================================================================

/**
 * @brief Chức năng: Vẽ và cập nhật tiến độ phiên sạc trực tiếp (thời lượng thực thi 5 giây,
 *        hiển thị thời gian sạc thực tế tính theo công suất cổng sạc và dung lượng pin cần sạc).
 *        Nhiệm vụ: Dùng đồng hồ mượt 60 FPS tính liên tục kWh nạp, % pin hiện tại, chi phí tạm tính,
 *        thời gian sạc thực tế (kWh / kW * 3600s) và tự động kết thúc xuất biên lai sau 5 giây hoặc khi hết ví.
 */
void UICustomer::DrawCharging(AppUI& app) {
    Customer* c = (Customer*)app.um.getLoggedInUser();
    if (!c) return;

    ChargingSession* ses = app.sem.getActiveSession(c->getId());
    if (!ses) {
        app.chargeAnimSessionId = "";
        app.currentState = STATE_CUSTOMER_MENU;
        return;
    }

    ChargingStation* st = app.sm.getStationById(ses->getStationId());
    string stName = st ? st->getName() : ses->getStationId();
    string stAddr = st ? st->getAddress() : "";

    float pwr = 22.0f;
    float prc = 3500.0f;
    if (st) {
        ChargingPort* p = st->getPortById(ses->getPortId());
        if (p) {
            pwr = p->getPowerKW();
            prc = p->getPricePerKWh();
        }
    }
    if (pwr <= 0.0f) pwr = 22.0f;
    if (prc <= 0.0f) prc = 3500.0f;

    float fullDurSec = SessionManager::getFullChargeDurationSec();
    if (app.chargeAnimSessionId != ses->getSessionId()) {
        app.chargeAnimSessionId = ses->getSessionId();
        app.chargeAnimStartTime = GetTime();
        long long wallDiff = time(0) - ses->getStartTime();
        app.chargeAnimOffsetSec = (wallDiff >= (long long)fullDurSec) ? (double)wallDiff : 0.0;
    }

    double elapsedSec = app.chargeAnimOffsetSec + (GetTime() - app.chargeAnimStartTime);
    if (elapsedSec < 0.0) elapsedSec = 0.0;

    float batCap = c->getBatteryCapacity();
    if (batCap <= 0.0f) batCap = 75.0f;
    float startBatPct = c->getBatteryPercent();
    float maxNeededKWh = batCap * (100.0f - startBatPct) / 100.0f;
    if (maxNeededKWh < 0.0f) maxNeededKWh = 0.0f;

    float progress = (float)(elapsedSec / (double)fullDurSec);
    if (progress < 0.0f) progress = 0.0f;
    if (progress > 1.0f) progress = 1.0f;

    float currentKWh = maxNeededKWh * progress;
    bool reachedFullBattery = (elapsedSec >= (double)fullDurSec) || (maxNeededKWh <= 0.0001f);
    bool reachedWalletLimit = false;

    if (reachedFullBattery || currentKWh >= maxNeededKWh) {
        currentKWh = maxNeededKWh;
        reachedFullBattery = true;
    }

    float currentCost = currentKWh * prc;

    if (currentCost >= c->getBalance()) {
        currentCost = c->getBalance();
        currentKWh = currentCost / prc;
        reachedWalletLimit = true;
    }

    float currentBatPct = startBatPct + (currentKWh / batCap) * 100.0f;
    if (currentBatPct >= 100.0f) {
        currentBatPct = 100.0f;
        reachedFullBattery = true;
    }

    if (reachedFullBattery || reachedWalletLimit) {
        app.receiptStationName = stName;
        app.receiptPortId = ses->getPortId();
        if (app.sem.endSession(c->getId(), app.sm, app.um, (float)elapsedSec)) {
            Invoice* lastInv = app.sem.getLastInvoice(c->getId());
            app.receiptInvoiceId = lastInv ? lastInv->getInvoiceId() : "INV_AUTO";
            app.receiptCost = lastInv ? lastInv->getTotalAmount() : currentCost;
            app.receiptKWh = (prc > 0.0f) ? (app.receiptCost / prc) : currentKWh;
            app.receiptRemainingBal = c->getBalance();
            app.receiptFinalBatPct = c->getBatteryPercent();
            app.receiptStopReason = reachedFullBattery
                ? "Tự động ngắt sạc: Pin xe đã đầy 100% dung lượng!"
                : "Tự động ngắt sạc: Chi phí sạc đã chạm mức số dư ví hiện tại!";
            app.chargeAnimSessionId = "";
            app.autoSave();
            app.toast.Show(app.receiptStopReason, UI::TOAST_INFO);
            UI::ResetFocus();
            app.currentState = STATE_CUSTOMER_RECEIPT;
            return;
        }
    }

    float screenW = (float)GetScreenWidth();
    float screenH = (float)GetScreenHeight() - UI::HelpBarHeight();

    float boxW = fminf(S(780.0f), screenW - S(60.0f));
    float boxH = S(490.0f);
    float boxX = floorf((screenW - boxW) / 2.0f);
    float boxY = floorf((screenH - boxH) / 2.0f);

    Theme::AccentCard(Rectangle{ boxX, boxY, boxW, boxH }, PRIMARY, 16.0f);

    UI::Badge(boxX + S(36.0f), boxY + S(24.0f), "Đang sạc trực tiếp", PRIMARY, PRIMARY_SOFT, S(14.0f));
    Theme::Text("XE CỦA BẠN ĐANG ĐƯỢC SẠC ĐIỆN", boxX + S(36.0f), boxY + S(58.0f), S(26.0f), TEXT, BOLD);
    Theme::Text(TextFormat("Trạm: %s (%s)   •   Cổng sạc: %s (%.1f kW)", stName.c_str(), stAddr.c_str(), ses->getPortId().c_str(), pwr),
                boxX + S(36.0f), boxY + S(92.0f), S(16.0f), TEXT_SECONDARY, REGULAR);

    Rectangle barRect = { boxX + S(36.0f), boxY + S(130.0f), boxW - S(72.0f), S(40.0f) };
    UI::ProgressBar(barRect, currentBatPct / 100.0f, SUCCESS, BORDER_SOFT);
    string statusText = TextFormat("MỨC PIN HIỆN TẠI: %.1f%% / 100%% (Dung lượng tối đa: %.1f kWh)", currentBatPct, batCap);
    Theme::TextCenteredIn(statusText, barRect, S(16.5f), currentBatPct > 45.0f ? WHITE : TEXT, BOLD);

    float cellW = (boxW - S(72.0f) - S(18.0f)) / 2.0f;
    float cellH = S(84.0f);
    float c1X = boxX + S(36.0f);
    float c2X = c1X + cellW + S(18.0f);
    float r1Y = boxY + S(190.0f);
    float r2Y = r1Y + cellH + S(14.0f);

    auto drawMetric = [&](float x, float y, const string& label, const string& val, Color barCol) {
        Rectangle r = { x, y, cellW, cellH };
        Theme::AccentCard(r, barCol, 10.0f);
        Theme::Text(Theme::TextFit(label, cellW - S(30.0f), S(14.5f), REGULAR), x + S(18.0f), y + S(14.0f), S(14.5f), TEXT_SECONDARY, REGULAR);
        Theme::Text(Theme::TextFit(val, cellW - S(30.0f), S(22.0f), BOLD), x + S(18.0f), y + S(42.0f), S(22.0f), TEXT, BOLD);
    };

    // Tính thời gian sạc thực tế theo công suất cổng sạc (kW) và dung lượng pin cần sạc (kWh)
    // trong khi thời gian chạy hiệu ứng thực tế vẫn giữ cố định 5 giây
    double totalRealSec = ((double)maxNeededKWh / (double)pwr) * 3600.0;
    double elapsedRealSec = ((double)currentKWh / (double)pwr) * 3600.0;
    if (elapsedRealSec > totalRealSec) elapsedRealSec = totalRealSec;
    bool useHours = (totalRealSec >= 3600.0);
    bool useMins  = (totalRealSec >= 60.0);
    string realTimeText = formatChargingDuration(elapsedRealSec, useHours, useMins) + " / " +
                          formatChargingDuration(totalRealSec, useHours, useMins);

    drawMetric(c1X, r1Y, "Thời gian sạc (theo công suất cổng)", realTimeText, PRIMARY);
    drawMetric(c2X, r1Y, "Điện năng đã nạp / Còn thiếu", TextFormat("%.2f / %.2f kWh", currentKWh, maxNeededKWh), VIOLET_ACCENT);
    drawMetric(c1X, r2Y, "Chi phí tạm tính", formatMoney(currentCost), WARNING);
    drawMetric(c2X, r2Y, "Số dư ví hiện tại", formatMoney(c->getBalance()), SUCCESS);

    Theme::Text("Hệ thống tự động ngắt sạc an toàn khi pin đầy 100% hoặc khi chạm giới hạn số dư ví.",
                boxX + S(36.0f), boxY + S(386.0f), S(15.0f), TEXT_SECONDARY, REGULAR);

    float stopBtnW = S(340.0f);
    if (UI::Button(Rectangle{ boxX + (boxW - stopBtnW) / 2.0f, boxY + S(420.0f), stopBtnW, S(48.0f) },
                   "DỪNG SẠC & THANH TOÁN", UI::BTN_DANGER, false, S(17.5f))) {
        app.receiptStationName = stName;
        app.receiptPortId = ses->getPortId();

        if (app.sem.endSession(c->getId(), app.sm, app.um, (float)elapsedSec)) {
            Invoice* lastInv = app.sem.getLastInvoice(c->getId());
            app.receiptInvoiceId = lastInv ? lastInv->getInvoiceId() : "INV_SUCCESS";
            app.receiptCost = lastInv ? lastInv->getTotalAmount() : currentCost;
            app.receiptKWh = (prc > 0.0f) ? (app.receiptCost / prc) : currentKWh;
            app.receiptRemainingBal = c->getBalance();
            app.receiptFinalBatPct = c->getBatteryPercent();
            app.receiptStopReason = "Khách hàng chủ động dừng phiên sạc.";
            app.chargeAnimSessionId = "";
            app.autoSave();
            app.toast.Show("Đã dừng sạc và lập hóa đơn thanh toán!", UI::TOAST_SUCCESS);
            UI::ResetFocus();
            app.currentState = STATE_CUSTOMER_RECEIPT;
        }
    }
}

// =====================================================================
// MÀN HÌNH BIÊN LAI HÓA ĐƠN ĐIỆN TỬ
// =====================================================================

/**
 * @brief Chức năng: Vẽ màn hình Biên lai hóa đơn điện tử sau khi hoàn tất sạc điện hoặc đổi pin.
 *        Nhiệm vụ: Hiển thị đầy đủ chi tiết hóa đơn, lý do kết thúc, tổng chi phí, số dư còn lại và nút quay về.
 */
void UICustomer::DrawReceipt(AppUI& app) {
    Customer* c = (Customer*)app.um.getLoggedInUser();
    if (!c) return;

    float screenW = (float)GetScreenWidth();
    float screenH = (float)GetScreenHeight() - UI::HelpBarHeight();

    float cardW = fminf(S(580.0f), screenW - S(60.0f));
    float cardH = S(520.0f);
    float cardX = floorf((screenW - cardW) / 2.0f);
    float cardY = floorf((screenH - cardH) / 2.0f);

    Theme::AccentCard(Rectangle{ cardX, cardY, cardW, cardH }, SUCCESS, 16.0f);

    float y = cardY + S(28.0f);
    float leftX = cardX + S(36.0f);
    float rightX = cardX + cardW - S(36.0f);

    UI::Badge(leftX, y, "Thanh toán thành công", SUCCESS, SUCCESS_SOFT, S(14.0f));
    y += S(34.0f);
    Theme::Text("BIÊN LAI HÓA ĐƠN ĐIỆN TỬ", leftX, y, S(25.0f), TEXT, BOLD);
    y += S(38.0f);

    if (!app.receiptStopReason.empty()) {
        Rectangle noteBox = { leftX, y, cardW - S(72.0f), S(36.0f) };
        Theme::RoundRect(noteBox, S(8.0f), INFO_SOFT);
        Theme::TextCenteredIn(app.receiptStopReason, noteBox, S(15.0f), PRIMARY, BOLD);
        y += S(48.0f);
    }

    auto drawRow = [&](const string& k, const string& v, Color vc = TEXT, FontWeight vw = BOLD) {
        Theme::Text(k, leftX, y, S(16.0f), TEXT_SECONDARY, REGULAR);
        Theme::TextRightAligned(v, rightX, y, S(16.0f), vc, vw);
        y += S(34.0f);
    };

    drawRow("Mã hóa đơn:", app.receiptInvoiceId, PRIMARY, BOLD);
    drawRow("Khách hàng:", c->getName() + " (" + c->getId() + ")");
    drawRow("Phương tiện:", "[" + c->getVehicleTypeName() + "] " + c->getCarModel() + " (" + c->getLicensePlate() + ")");
    drawRow("Điểm dịch vụ:", app.receiptStationName + " - " + app.receiptPortId);
    drawRow("Điện năng / Mức pin sau dịch vụ:", TextFormat("%.2f kWh   •   Pin đạt %.1f%%", app.receiptKWh, app.receiptFinalBatPct), VIOLET_ACCENT, BOLD);

    DrawRectangle((int)leftX, (int)y, (int)(cardW - S(72.0f)), 1, BORDER);
    y += S(16.0f);

    Theme::Text("Tổng tiền đã thanh toán:", leftX, y, S(18.0f), DANGER, BOLD);
    Theme::TextRightAligned(formatMoney(app.receiptCost), rightX, y, S(21.0f), DANGER, BOLD);
    y += S(36.0f);

    Theme::Text("Số dư ví còn lại:", leftX, y, S(17.0f), SUCCESS, BOLD);
    Theme::TextRightAligned(formatMoney(app.receiptRemainingBal), rightX, y, S(19.0f), SUCCESS, BOLD);

    float backBtnW = S(280.0f);
    if (UI::Button(Rectangle{ cardX + (cardW - backBtnW) / 2.0f, cardY + cardH - S(62.0f), backBtnW, S(44.0f) },
                   "Quay lại trang chính", UI::BTN_PRIMARY, false, S(16.5f))) {
        UI::ResetFocus();
        app.currentState = STATE_CUSTOMER_MENU;
    }
}
