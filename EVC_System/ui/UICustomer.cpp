#include "UI.h"
#include <cstring>
#include <algorithm>
#include <ctime>
#include <cmath>
#include <cstdlib>

using namespace std;
using namespace Theme;
using namespace UIHelpers;


void AppUI::DrawCustomerMenu() {
    Customer* c = (Customer*)um.getLoggedInUser();
    if (!c) return;

    float screenW = (float)GetScreenWidth();
    float screenH = (float)GetScreenHeight() - UI::HelpBarHeight();
    float sideW = S(SIDEBAR_W);
    float headerH = S(HEADER_H);

    // --- Sidebar Khach hang (dong bo phong cach voi Admin) ---
    DrawRectangle(0, 0, (int)sideW, (int)screenH, SIDEBAR);
    Theme::Text("EVC BÁCH KHOA", S(22.0f), S(24.0f), S(20.0f), WHITE, BOLD);
    Theme::Text("Cổng dịch vụ Khách hàng", S(22.0f), S(50.0f), S(13.0f), Color{ 120, 138, 165, 255 }, REGULAR);
    DrawRectangle((int)S(18.0f), (int)S(82.0f), (int)(sideW - S(36.0f)), 1, Color{ 30, 41, 59, 255 });

    float navY = S(100.0f);
    float navH = S(44.0f);
    float navGap = S(8.0f);
    float padX = S(16.0f);

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Trạm sạc & Đổi pin", customerTab == 0)) {
        customerTab = 0;
        customerErrorMsg = "";
        customerSuccessMsg = "";
    }
    navY += navH + navGap;

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Bản đồ & Chỉ đường", customerTab == 3)) {
        customerTab = 3;
        customerErrorMsg = "";
        customerSuccessMsg = "";
    }
    navY += navH + navGap;

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Lịch sử hóa đơn", customerTab == 1)) {
        customerTab = 1;
        customerErrorMsg = "";
        customerSuccessMsg = "";
    }
    navY += navH + navGap;

    if (UI::NavItem(Rectangle{ padX, navY, sideW - 2.0f * padX, navH }, "Tài khoản & Xe", customerTab == 2)) {
        customerTab = 2;
        customerErrorMsg = "";
        customerSuccessMsg = "";
        loadCustomerProfileFields(c);
    }

    // --- Header Khach hang ---
    float startX = sideW;
    float headerW = screenW - startX;
    DrawRectangle((int)startX, 0, (int)headerW, (int)headerH, SURFACE);
    DrawRectangle((int)startX, (int)headerH - 1, (int)headerW, 1, BORDER_SOFT);

    const char* tabTitles[4] = {
        "Trạm sạc & Tủ đổi pin",
        "Lịch sử hóa đơn của tôi",
        "Tài khoản & Phương tiện",
        "Bản đồ trạm sạc VinFast & Chỉ đường"
    };
    int safeTab = (customerTab >= 0 && customerTab < 4) ? customerTab : 0;
    Theme::Text(tabTitles[safeTab], startX + S(28.0f), (headerH - S(23.0f)) / 2.0f - 1.0f, S(23.0f), TEXT, BOLD);

    float rightEdge = screenW - S(28.0f);
    float btnW = S(112.0f);
    float btnH = S(38.0f);
    Rectangle logoutBtn = { rightEdge - btnW, (headerH - btnH) / 2.0f, btnW, btnH };
    if (UI::Button(logoutBtn, "Đăng xuất", UI::BTN_SECONDARY, false, S(15.5f))) {
        AskConfirm(CONFIRM_LOGOUT, "Xác nhận đăng xuất",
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

    // --- Khu vuc noi dung chinh ---
    float contentX = sideW + S(26.0f);
    float contentW = screenW - contentX - S(26.0f);
    float contentTopY = headerH + S(18.0f);

    // Tab 3 (Ban do & Chi duong): Danh toan bo khong gian cho ban do tuong tac
    if (customerTab == 3) {
        Rectangle mapPanelArea = { contentX, contentTopY, contentW, screenH - contentTopY - S(16.0f) };
        DrawStationMapPanel(mapPanelArea, false);
        return;
    }

    // 3 Card Thong tin nhanh cua Khach hang (Phuong tien, Muc pin, So du vi)
    float sGap = S(18.0f);
    float sCardW = (contentW - 2.0f * sGap) / 3.0f;
    float sCardH = S(92.0f);

    Rectangle cCard1 = { contentX, contentTopY, sCardW, sCardH };
    Theme::AccentCard(cCard1, PRIMARY, 12.0f);
    Theme::Text("Phương tiện đăng ký", cCard1.x + S(20.0f), cCard1.y + S(16.0f), S(14.5f), TEXT_SECONDARY, REGULAR);
    Theme::Text(Theme::TextFit(c->getCarModel() + " (" + c->getLicensePlate() + ")", sCardW - S(30.0f), S(21.0f), BOLD),
                cCard1.x + S(20.0f), cCard1.y + S(44.0f), S(21.0f), TEXT, BOLD);

    Rectangle cCard2 = { contentX + sCardW + sGap, contentTopY, sCardW, sCardH };
    Theme::AccentCard(cCard2, c->getBatteryPercent() >= 25.0f ? SUCCESS : WARNING, 12.0f);
    Theme::Text("Mức pin hiện tại", cCard2.x + S(20.0f), cCard2.y + S(16.0f), S(14.5f), TEXT_SECONDARY, REGULAR);
    Theme::Text(TextFormat("%.0f%%  (%.1f kWh)", c->getBatteryPercent(), c->getBatteryCapacity()),
                cCard2.x + S(20.0f), cCard2.y + S(44.0f), S(22.0f), TEXT, BOLD);

    Rectangle cCard3 = { contentX + 2.0f * (sCardW + sGap), contentTopY, sCardW, sCardH };
    Theme::AccentCard(cCard3, WARNING, 12.0f);
    Theme::Text("Số dư ví điện tử", cCard3.x + S(20.0f), cCard3.y + S(16.0f), S(14.5f), TEXT_SECONDARY, REGULAR);
    Theme::Text(formatMoney(c->getBalance()), cCard3.x + S(20.0f), cCard3.y + S(44.0f), S(22.0f), SUCCESS, BOLD);

    contentTopY += sCardH + S(18.0f);

    if (!customerErrorMsg.empty()) {
        Rectangle banner = { contentX, contentTopY, contentW, S(40.0f) };
        Theme::RoundRect(banner, S(8.0f), DANGER_SOFT);
        Theme::RoundRectLines(banner, S(8.0f), 1.2f, DANGER);
        Theme::Text(customerErrorMsg, contentX + S(16.0f), contentTopY + S(11.0f), S(15.5f), DANGER, BOLD);
        contentTopY += S(50.0f);
    } else if (!customerSuccessMsg.empty()) {
        Rectangle banner = { contentX, contentTopY, contentW, S(40.0f) };
        Theme::RoundRect(banner, S(8.0f), SUCCESS_SOFT);
        Theme::RoundRectLines(banner, S(8.0f), 1.2f, SUCCESS);
        Theme::Text(customerSuccessMsg, contentX + S(16.0f), contentTopY + S(11.0f), S(15.5f), SUCCESS, BOLD);
        contentTopY += S(50.0f);
    }

    // -------------------------------------------------------------
    // TAB 0: TRA CUU TRAM SAC DIEN & TU DOI PIN XE MAY
    // -------------------------------------------------------------
    if (customerTab == 0) {
        float listH = screenH - contentTopY - S(18.0f);
        Rectangle viewArea = { contentX, contentTopY, contentW, listH };

        float totalContentH = S(36.0f);
        for (auto& st : sm.getStations()) {
            totalContentH += S(52.0f);
            if (st.getPorts().empty()) totalContentH += S(40.0f);
            else totalContentH += (float)st.getPorts().size() * S(48.0f);
            totalContentH += S(12.0f);
        }
        totalContentH += S(46.0f) + (float)sm.getSwapStations().size() * S(56.0f) + S(20.0f);

        UI::ScrollArea(viewArea, totalContentH, scrollCustomerStations);
        float boxW = contentW - S(14.0f);

        UI::BeginClip(Rectangle{ viewArea.x, viewArea.y, viewArea.width - S(10.0f), viewArea.height });
        float y = contentTopY - scrollCustomerStations;

        Theme::Text("I. Hệ thống trạm sạc điện (Phục vụ Ô tô điện & Xe máy điện)", contentX, y + S(4.0f), S(18.0f), PRIMARY, BOLD);
        y += S(32.0f);

        for (auto& st : sm.getStations()) {
            Rectangle stCard = { contentX, y, boxW, S(46.0f) };
            Theme::AccentCard(stCard, PRIMARY, 10.0f);

            float stKWh = fmaxf(st.getTotalKWh(), sem.getStationTotalKWh(st.getStationId()));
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
                customerTab = 3;
                SelectMapStation(st.getStationId(), false, true);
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
                            if (c->getBatteryPercent() >= 99.9f) {
                                customerErrorMsg = "Pin xe của bạn đã đầy 100%! Bạn có thể điều chỉnh % pin trong mục 'Tài khoản & Xe'.";
                                toast.Show(customerErrorMsg, UI::TOAST_ERROR);
                            } else if (c->getBalance() < 10000.0f) {
                                customerErrorMsg = "Số dư tài khoản không đủ (Tối thiểu 10.000 VND)! Vui lòng liên hệ Quản trị viên để nạp tiền.";
                                toast.Show(customerErrorMsg, UI::TOAST_ERROR);
                            } else if (sem.startSession(c->getId(), st.getStationId(), p.getPortId(), sm, um)) {
                                customerErrorMsg = "";
                                customerSuccessMsg = "";
                                autoSave();
                                UI::EndClip();
                                UI::ResetFocus();
                                currentState = STATE_CUSTOMER_CHARGING;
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

        for (auto& sw : sm.getSwapStations()) {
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
                if (sem.swapBattery(c->getId(), sw.getStationId(), sm, um, swapMsg, swKWh, swCost)) {
                    Invoice* lastInv = sem.getLastInvoice(c->getId());
                    receiptInvoiceId = lastInv ? lastInv->getInvoiceId() : "INV_SWAP";
                    receiptStationName = sw.getName();
                    receiptPortId = "Tủ đổi pin (" + sw.getStationId() + ")";
                    receiptKWh = swKWh;
                    receiptCost = swCost;
                    receiptRemainingBal = c->getBalance();
                    receiptFinalBatPct = c->getBatteryPercent();
                    receiptStopReason = swapMsg;
                    customerErrorMsg = "";
                    autoSave();
                    toast.Show("Đổi pin xe máy điện thành công!", UI::TOAST_SUCCESS);
                    UI::EndClip();
                    UI::ResetFocus();
                    currentState = STATE_CUSTOMER_RECEIPT;
                    return;
                } else {
                    customerSuccessMsg = "";
                    customerErrorMsg = swapMsg;
                    toast.Show(swapMsg, UI::TOAST_ERROR);
                }
            }
            y += S(56.0f);
        }

        UI::EndClip();
    }

    // -------------------------------------------------------------
    // TAB 1: LICH SU HOA DON CUA KHACH HANG
    // -------------------------------------------------------------
    else if (customerTab == 1) {
        float tableH = screenH - contentTopY - S(18.0f);

        MyVector<Invoice> myInvs = sem.getInvoicesByCustomer(c->getId());
        Invoice* latestInv = sem.getLastInvoice(c->getId());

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
        tbl.Begin((int)myInvs.size(), scrollCustomerInvoices);

        if (myInvs.empty()) {
            tbl.EmptyMessage("Bạn chưa có hóa đơn nào trong hệ thống.");
        } else {
            int n = (int)myInvs.size();
            for (int r = tbl.FirstVisibleRow(); r <= tbl.LastVisibleRow(); ++r) {
                auto& inv = myInvs[(size_t)(n - 1 - r)];
                ChargingSession* ses = sem.getSessionById(inv.getSessionId());
                string stId = ses ? ses->getStationId() : "";
                string pId = ses ? ses->getPortId() : "";
                float kwh = ses ? ses->getEnergyKWh() : 0.0f;
                ChargingStation* st = (!stId.empty()) ? sm.getStationById(stId) : nullptr;
                SwapStation* sw = (!stId.empty() && !st) ? sm.getSwapStationById(stId) : nullptr;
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

    // -------------------------------------------------------------
    // TAB 2: CAP NHAT THONG TIN XE & DOI MAT KHAU
    // -------------------------------------------------------------
    else if (customerTab == 2) {
        float colW = (contentW - S(20.0f)) / 2.0f;
        float boxH = fminf(S(440.0f), screenH - contentTopY - S(18.0f));

        Rectangle card1 = { contentX, contentTopY, colW, boxH };
        Theme::AccentCard(card1, PRIMARY, 12.0f);
        Theme::Text("CẬP NHẬT THÔNG TIN & PHƯƠNG TIỆN", card1.x + S(24.0f), card1.y + S(18.0f), S(18.0f), PRIMARY, BOLD);

        float lx = card1.x + S(24.0f);
        float rx = card1.x + S(195.0f);
        float iw = card1.width - S(218.0f);
        float fy = card1.y + S(58.0f);
        float rowStep = S(48.0f);

        Theme::Text("Họ và tên *", lx, fy + S(10.0f), S(15.5f), TEXT_SECONDARY, BOLD);
        UI::TextBox(Rectangle{ rx, fy, iw, S(38.0f) }, custProfileName, 64, "Nhập họ và tên...", UI::TB_NONE, false, !errProfileName.empty(), S(15.5f));
        fy += rowStep;

        Theme::Text("Số điện thoại", lx, fy + S(10.0f), S(15.5f), TEXT_SECONDARY, BOLD);
        UI::TextBox(Rectangle{ rx, fy, iw, S(38.0f) }, custProfilePhone, 32, "Nhập số điện thoại...", UI::TB_NONE, false, false, S(15.5f));
        fy += rowStep;

        Theme::Text("Biển số xe", lx, fy + S(10.0f), S(15.5f), TEXT_SECONDARY, BOLD);
        UI::TextBox(Rectangle{ rx, fy, iw, S(38.0f) }, custProfilePlate, 32, "Nhập biển số xe...", UI::TB_NONE, false, false, S(15.5f));
        fy += rowStep;

        Theme::Text("Dòng xe điện", lx, fy + S(10.0f), S(15.5f), TEXT_SECONDARY, BOLD);
        UI::TextBox(Rectangle{ rx, fy, iw, S(38.0f) }, custProfileCarModel, 32, "VD: VinFast VF8 / Feliz S", UI::TB_NONE, false, false, S(15.5f));
        fy += rowStep;

        Theme::Text("Pin (kWh) / % Pin", lx, fy + S(10.0f), S(15.5f), TEXT_SECONDARY, BOLD);
        float hw = (iw - S(10.0f)) / 2.0f;
        UI::TextBox(Rectangle{ rx, fy, hw, S(38.0f) }, custProfileBattery, 32, "kWh", UI::TB_NUMERIC, false, !errProfileBattery.empty(), S(15.5f));
        UI::TextBox(Rectangle{ rx + hw + S(10.0f), fy, hw, S(38.0f) }, custProfileBatPct, 32, "% (0-100)", UI::TB_NUMERIC, false, !errProfileBatPct.empty(), S(15.5f));
        fy += rowStep;

        Theme::Text("Loại phương tiện", lx, fy + S(10.0f), S(15.5f), TEXT_SECONDARY, BOLD);
        if (UI::Button(Rectangle{ rx, fy, hw, S(38.0f) }, "Ô tô điện",
                       custProfileVehicleType == 0 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(15.0f))) {
            custProfileVehicleType = 0;
        }
        if (UI::Button(Rectangle{ rx + hw + S(10.0f), fy, hw, S(38.0f) }, "Xe máy điện",
                       custProfileVehicleType == 1 ? UI::BTN_PRIMARY : UI::BTN_SECONDARY, false, S(15.0f))) {
            custProfileVehicleType = 1;
        }
        fy += S(50.0f);

        if (UI::Button(Rectangle{ rx, fy, S(210.0f), S(42.0f) }, "Lưu thông tin xe", UI::BTN_PRIMARY, false, S(16.0f))) {
            errProfileName = (strlen(custProfileName) == 0) ? "Họ tên không được để trống!" : "";
            float cap = (float)atof(custProfileBattery);
            float pct = (float)atof(custProfileBatPct);
            errProfileBattery = (cap <= 0.0f) ? "Dung lượng pin > 0!" : "";
            errProfileBatPct = (pct < 0.0f || pct > 100.0f) ? "% Pin từ 0-100!" : "";

            if (errProfileName.empty() && errProfileBattery.empty() && errProfileBatPct.empty()) {
                um.updateCustomer(c->getId(), custProfileName, custProfilePhone,
                                  custProfilePlate, custProfileCarModel, cap, pct, "", custProfileVehicleType);
                autoSave();
                customerErrorMsg = "";
                customerSuccessMsg = "Đã cập nhật thông tin phương tiện (" + c->getVehicleTypeName() + ") thành công!";
                toast.Show(customerSuccessMsg, UI::TOAST_SUCCESS);
            } else {
                customerErrorMsg = !errProfileName.empty() ? errProfileName : (!errProfileBattery.empty() ? errProfileBattery : errProfileBatPct);
            }
        }

        // Card 2: Doi mat khau
        float col2X = contentX + colW + S(20.0f);
        Rectangle card2 = { col2X, contentTopY, colW, boxH };
        Theme::AccentCard(card2, WARNING, 12.0f);
        Theme::Text("ĐỔI MẬT KHẨU ĐĂNG NHẬP", card2.x + S(24.0f), card2.y + S(18.0f), S(18.0f), TEXT, BOLD);

        float p1Y = card2.y + S(70.0f);
        UI::FieldLabel(card2.x + S(24.0f), p1Y, "Mật khẩu hiện tại", true);
        UI::TextBox(Rectangle{ card2.x + S(24.0f), p1Y + S(24.0f), card2.width - S(48.0f), S(42.0f) }, custOldPassword, 64,
                    "Nhập mật khẩu đang sử dụng...", UI::TB_PASSWORD, false, !errOldPass.empty(), S(16.0f));
        UI::FieldError(card2.x + S(24.0f), p1Y + S(70.0f), errOldPass);

        float p2Y = card2.y + S(165.0f);
        UI::FieldLabel(card2.x + S(24.0f), p2Y, "Mật khẩu mới", true);
        UI::TextBox(Rectangle{ card2.x + S(24.0f), p2Y + S(24.0f), card2.width - S(48.0f), S(42.0f) }, custNewPassword, 64,
                    "Nhập mật khẩu mới...", UI::TB_PASSWORD, false, !errNewPass.empty(), S(16.0f));
        UI::FieldError(card2.x + S(24.0f), p2Y + S(70.0f), errNewPass);

        if (UI::Button(Rectangle{ card2.x + S(24.0f), card2.y + S(268.0f), S(220.0f), S(44.0f) }, "Xác nhận đổi mật khẩu", UI::BTN_PRIMARY, false, S(16.0f))) {
            errOldPass = "";
            errNewPass = "";
            if (!c->checkPassword(custOldPassword)) {
                errOldPass = "Mật khẩu hiện tại không chính xác!";
                customerErrorMsg = errOldPass;
                customerSuccessMsg = "";
            } else if (strlen(custNewPassword) == 0) {
                errNewPass = "Mật khẩu mới không được để trống!";
                customerErrorMsg = errNewPass;
                customerSuccessMsg = "";
            } else {
                c->setPassword(custNewPassword);
                autoSave();
                memset(custOldPassword, 0, sizeof(custOldPassword));
                memset(custNewPassword, 0, sizeof(custNewPassword));
                customerErrorMsg = "";
                customerSuccessMsg = "Đổi mật khẩu thành công!";
                toast.Show(customerSuccessMsg, UI::TOAST_SUCCESS);
            }
        }
    }
}

// =====================================================================
// 7. MAN HINH DANG SAC TRUC TIEP
// =====================================================================

void AppUI::DrawCustomerCharging() {
    Customer* c = (Customer*)um.getLoggedInUser();
    if (!c) return;

    ChargingSession* ses = sem.getActiveSession(c->getId());
    if (!ses) {
        currentState = STATE_CUSTOMER_MENU;
        return;
    }

    ChargingStation* st = sm.getStationById(ses->getStationId());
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
    if (prc <= 0.0f) prc = 3500.0f;

    long long durationSec = time(0) - ses->getStartTime();
    if (durationSec < 0) durationSec = 0;
    int mins = (int)(durationSec / 60);
    int secs = (int)(durationSec % 60);

    float batCap = c->getBatteryCapacity();
    if (batCap <= 0.0f) batCap = 75.0f;
    float startBatPct = c->getBatteryPercent();
    float maxNeededKWh = batCap * (100.0f - startBatPct) / 100.0f;
    if (maxNeededKWh < 0.0f) maxNeededKWh = 0.0f;

    float simulatedHours = (durationSec * 60.0f) / 3600.0f;
    float currentKWh = pwr * simulatedHours;
    if (currentKWh < 0.2f && maxNeededKWh >= 0.2f) currentKWh = 0.2f;

    bool reachedFullBattery = false;
    bool reachedWalletLimit = false;

    if (currentKWh >= maxNeededKWh) {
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
        receiptStationName = stName;
        receiptPortId = ses->getPortId();
        if (sem.endSession(c->getId(), sm, um)) {
            Invoice* lastInv = sem.getLastInvoice(c->getId());
            receiptInvoiceId = lastInv ? lastInv->getInvoiceId() : "INV_AUTO";
            receiptCost = lastInv ? lastInv->getTotalAmount() : currentCost;
            receiptKWh = (prc > 0.0f) ? (receiptCost / prc) : currentKWh;
            receiptRemainingBal = c->getBalance();
            receiptFinalBatPct = c->getBatteryPercent();
            receiptStopReason = reachedFullBattery
                ? "Tự động ngắt sạc: Pin xe đã đầy 100% dung lượng!"
                : "Tự động ngắt sạc: Chi phí sạc đã chạm mức số dư ví hiện tại!";
            autoSave();
            toast.Show(receiptStopReason, UI::TOAST_INFO);
            currentState = STATE_CUSTOMER_RECEIPT;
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
        Theme::Text(label, x + S(18.0f), y + S(14.0f), S(14.5f), TEXT_SECONDARY, REGULAR);
        Theme::Text(val, x + S(18.0f), y + S(40.0f), S(24.0f), TEXT, BOLD);
    };

    drawMetric(c1X, r1Y, "Thời gian đã sạc (Mô phỏng 60x)", TextFormat("%02d phút %02d giây", mins, secs), PRIMARY);
    drawMetric(c2X, r1Y, "Điện năng đã nạp / Còn thiếu", TextFormat("%.2f / %.2f kWh", currentKWh, maxNeededKWh), VIOLET_ACCENT);
    drawMetric(c1X, r2Y, "Chi phí tạm tính", formatMoney(currentCost), WARNING);
    drawMetric(c2X, r2Y, "Số dư ví hiện tại", formatMoney(c->getBalance()), SUCCESS);

    Theme::Text("Hệ thống tự động ngắt sạc an toàn khi pin đầy 100% hoặc khi chạm giới hạn số dư ví.",
                boxX + S(36.0f), boxY + S(386.0f), S(15.0f), TEXT_SECONDARY, REGULAR);

    float stopBtnW = S(340.0f);
    if (UI::Button(Rectangle{ boxX + (boxW - stopBtnW) / 2.0f, boxY + S(420.0f), stopBtnW, S(48.0f) },
                   "DỪNG SẠC & THANH TOÁN", UI::BTN_DANGER, false, S(17.5f))) {
        receiptStationName = stName;
        receiptPortId = ses->getPortId();

        if (sem.endSession(c->getId(), sm, um)) {
            Invoice* lastInv = sem.getLastInvoice(c->getId());
            receiptInvoiceId = lastInv ? lastInv->getInvoiceId() : "INV_SUCCESS";
            receiptCost = lastInv ? lastInv->getTotalAmount() : currentCost;
            receiptKWh = (prc > 0.0f) ? (receiptCost / prc) : currentKWh;
            receiptRemainingBal = c->getBalance();
            receiptFinalBatPct = c->getBatteryPercent();
            receiptStopReason = "Khách hàng chủ động dừng phiên sạc.";
            autoSave();
            toast.Show("Đã dừng sạc và lập hóa đơn thanh toán!", UI::TOAST_SUCCESS);
            UI::ResetFocus();
            currentState = STATE_CUSTOMER_RECEIPT;
        }
    }
}

// =====================================================================
// 8. MAN HINH BIEN LAI HOA DON
// =====================================================================

void AppUI::DrawCustomerReceipt() {
    Customer* c = (Customer*)um.getLoggedInUser();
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

    if (!receiptStopReason.empty()) {
        Rectangle noteBox = { leftX, y, cardW - S(72.0f), S(36.0f) };
        Theme::RoundRect(noteBox, S(8.0f), INFO_SOFT);
        Theme::TextCenteredIn(receiptStopReason, noteBox, S(15.0f), PRIMARY, BOLD);
        y += S(48.0f);
    }

    auto drawRow = [&](const string& k, const string& v, Color vc = TEXT, FontWeight vw = BOLD) {
        Theme::Text(k, leftX, y, S(16.0f), TEXT_SECONDARY, REGULAR);
        Theme::TextRightAligned(v, rightX, y, S(16.0f), vc, vw);
        y += S(34.0f);
    };

    drawRow("Mã hóa đơn:", receiptInvoiceId, PRIMARY, BOLD);
    drawRow("Khách hàng:", c->getName() + " (" + c->getId() + ")");
    drawRow("Phương tiện:", "[" + c->getVehicleTypeName() + "] " + c->getCarModel() + " (" + c->getLicensePlate() + ")");
    drawRow("Điểm dịch vụ:", receiptStationName + " - " + receiptPortId);
    drawRow("Điện năng / Mức pin sau dịch vụ:", TextFormat("%.2f kWh   •   Pin đạt %.1f%%", receiptKWh, receiptFinalBatPct), VIOLET_ACCENT, BOLD);

    DrawRectangle((int)leftX, (int)y, (int)(cardW - S(72.0f)), 1, BORDER);
    y += S(16.0f);

    Theme::Text("Tổng tiền đã thanh toán:", leftX, y, S(18.0f), DANGER, BOLD);
    Theme::TextRightAligned(formatMoney(receiptCost), rightX, y, S(21.0f), DANGER, BOLD);
    y += S(36.0f);

    Theme::Text("Số dư ví còn lại:", leftX, y, S(17.0f), SUCCESS, BOLD);
    Theme::TextRightAligned(formatMoney(receiptRemainingBal), rightX, y, S(19.0f), SUCCESS, BOLD);

    float backBtnW = S(280.0f);
    if (UI::Button(Rectangle{ cardX + (cardW - backBtnW) / 2.0f, cardY + cardH - S(62.0f), backBtnW, S(44.0f) },
                   "Quay lại trang chính", UI::BTN_PRIMARY, false, S(16.5f))) {
        UI::ResetFocus();
        currentState = STATE_CUSTOMER_MENU;
    }
}
