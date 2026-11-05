#include "UI.h"
#define RAYGUI_IMPLEMENTATION
#include "raygui.h"
#include <string.h>
#include <iostream>
#include <algorithm>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <cmath>

using namespace std;

// =====================================================================
// BẢNG MÃ UNICODE TIẾNG VIỆT ĐẦY ĐỦ CHO PHÔNG CHỮ (DÙNG MyVector<int>)
// =====================================================================

static MyVector<int> getVietnameseCodepoints() {
    MyVector<int> cp;
    for (int i = 32; i <= 126; i++) cp.push_back(i);        // Ký tự ASCII cơ bản (32 - 126)
    for (int i = 160; i <= 255; i++) cp.push_back(i);       // Latin-1 Supplement (À, Á, Â,...)
    for (int i = 0x0100; i <= 0x024F; i++) cp.push_back(i); // Latin Extended-A và Latin Extended-B (Toàn bộ Ơ, ơ, Ư, ư, Ă, ă, Đ, đ...)
    for (int i = 0x1EA0; i <= 0x1EF9; i++) cp.push_back(i); // Latin Extended Additional (Toàn bộ âm tiết tiếng Việt có dấu)
    cp.push_back(0x2010);
    cp.push_back(0x2013);
    cp.push_back(0x2014);
    cp.push_back(0x2018);
    cp.push_back(0x2019);
    cp.push_back(0x201C);
    cp.push_back(0x201D);
    cp.push_back(0x2022);
    cp.push_back(0x2026);
    cp.push_back(0x20AB);
    cp.push_back(0x2212);
    return cp;
}

// =====================================================================
// CAC HAM HO TRO DINH DANG (FORMAT HELPERS)
// =====================================================================

static string formatMoney(float amount) {
    long long val = (long long)amount;
    string s = to_string(val);
    int n = (int)s.length();
    string res = "";
    int count = 0;
    for (int i = n - 1; i >= 0; --i) {
        res = s[i] + res;
        count++;
        if (count == 3 && i != 0) {
            res = "," + res;
            count = 0;
        }
    }
    return res + " VNĐ";
}

static string formatTime(long long ts) {
    if (ts <= 0) return "--:--";
    time_t t = (time_t)ts;
    struct tm* tm_info = localtime(&t);
    char buf[32];
    strftime(buf, sizeof(buf), "%d/%m/%Y %H:%M", tm_info);
    return string(buf);
}

static string toLower(const string& str) {
    string res = str;
    for (char &c : res) c = (char)tolower((unsigned char)c);
    return res;
}

// =====================================================================
// CAI DAT CONSTRUCTOR VA KHOI TAO APP UI
// =====================================================================

AppUI::AppUI(UserManager& u, StationManager& s, SessionManager& se)
    : um(u), sm(s), sem(se), currentState(STATE_LOGIN),
      loginUsernameActive(false), loginPasswordActive(false), showLoginPassword(false), loginError(false), loginErrorMsg(""),
      scrollAdminDashboard(0.0f), scrollAdminStations(0.0f), scrollAdminCustomers(0.0f),
      scrollAdminInvoices(0.0f), scrollCustomerStations(0.0f), scrollCustomerInvoices(0.0f),
      adminMenuSelected(0),
      activeStationName(false), activeStationAddress(false), stationStatusMsg(""), showAddStationForm(false),
      showEditStationForm(false), editStationId(""), activeEditStationName(false), activeEditStationAddress(false),
      showAddSwapForm(false), showEditSwapForm(false), editSwapStationId(""), activeSwapField(0),
      targetStationIdForPort(""), selectedPortType(0), activePortPower(false), activePortPrice(false), showAddPortForm(false),
      showEditPortPriceForm(false), editPortStationId(""), editPortId(""), activeEditPortPrice(false),
      activeCustomerSearch(false), showAddCustomerForm(false), newCustVehicleType(0), activeCustField(0), customerStatusMsg(""),
      showEditCustomerForm(false), editCustId(""), editCustVehicleType(0), activeEditCustField(0),
      activeInvoiceSearch(false),
      showTopupModal(false), topupTargetCustomerId(""), activeAdminTopup(false), adminTopupMsg(""),
      customerTab(0), customerErrorMsg(""), customerSuccessMsg(""),
      custProfileVehicleType(0), activeCustProfileField(0),
      receiptInvoiceId(""), receiptStationName(""), receiptPortId(""), receiptKWh(0.0f), receiptCost(0.0f),
      receiptRemainingBal(0.0f), receiptFinalBatPct(0.0f), receiptStopReason("")
{
    uiFont.texture.id = 0;
    loginBgTexture.id = 0;

    memset(loginUsername, 0, sizeof(loginUsername));
    memset(loginPassword, 0, sizeof(loginPassword));
    memset(newStationName, 0, sizeof(newStationName));
    memset(newStationAddress, 0, sizeof(newStationAddress));
    memset(editStationName, 0, sizeof(editStationName));
    memset(editStationAddress, 0, sizeof(editStationAddress));
    memset(swapStationName, 0, sizeof(swapStationName));
    memset(swapStationAddress, 0, sizeof(swapStationAddress));
    memset(swapStationSlots, 0, sizeof(swapStationSlots));
    memset(swapStationFee, 0, sizeof(swapStationFee));
    memset(newPortPower, 0, sizeof(newPortPower));
    memset(newPortPrice, 0, sizeof(newPortPrice));
    memset(editPortPriceBuf, 0, sizeof(editPortPriceBuf));
    memset(customerSearch, 0, sizeof(customerSearch));
    memset(newCustUsername, 0, sizeof(newCustUsername));
    memset(newCustPassword, 0, sizeof(newCustPassword));
    memset(newCustName, 0, sizeof(newCustName));
    memset(newCustPhone, 0, sizeof(newCustPhone));
    memset(newCustPlate, 0, sizeof(newCustPlate));
    memset(newCustCarModel, 0, sizeof(newCustCarModel));
    memset(newCustBattery, 0, sizeof(newCustBattery));
    memset(newCustBalance, 0, sizeof(newCustBalance));
    memset(editCustName, 0, sizeof(editCustName));
    memset(editCustPhone, 0, sizeof(editCustPhone));
    memset(editCustPlate, 0, sizeof(editCustPlate));
    memset(editCustCarModel, 0, sizeof(editCustCarModel));
    memset(editCustBattery, 0, sizeof(editCustBattery));
    memset(editCustBatPct, 0, sizeof(editCustBatPct));
    memset(editCustPassword, 0, sizeof(editCustPassword));
    memset(invoiceSearch, 0, sizeof(invoiceSearch));
    memset(adminTopupAmount, 0, sizeof(adminTopupAmount));
    memset(custProfileName, 0, sizeof(custProfileName));
    memset(custProfilePhone, 0, sizeof(custProfilePhone));
    memset(custProfilePlate, 0, sizeof(custProfilePlate));
    memset(custProfileCarModel, 0, sizeof(custProfileCarModel));
    memset(custProfileBattery, 0, sizeof(custProfileBattery));
    memset(custProfileBatPct, 0, sizeof(custProfileBatPct));
    memset(custOldPassword, 0, sizeof(custOldPassword));
    memset(custNewPassword, 0, sizeof(custNewPassword));

    strcpy(newPortPower, "22");
    strcpy(newPortPrice, "3500");
    strcpy(swapStationSlots, "10");
    strcpy(swapStationFee, "25000");
    strcpy(newCustBattery, "80");
    strcpy(newCustBalance, "500000");
    strcpy(adminTopupAmount, "100000");
}

AppUI::~AppUI() {
    if (uiFont.texture.id != 0) {
        UnloadFont(uiFont);
        uiFont.texture.id = 0;
    }
    if (loginBgTexture.id != 0) {
        UnloadTexture(loginBgTexture);
        loginBgTexture.id = 0;
    }
}

void AppUI::Init() {
    GuiLoadStyleDefault();

    MyVector<int> vnCodepoints = getVietnameseCodepoints();

    if (FileExists("C:\\Windows\\Fonts\\segoeui.ttf")) {
        uiFont = LoadFontEx("C:\\Windows\\Fonts\\segoeui.ttf", 36, vnCodepoints.begin(), (int)vnCodepoints.size());
        if (uiFont.texture.id != 0) {
            GenTextureMipmaps(&uiFont.texture);
            SetTextureFilter(uiFont.texture, TEXTURE_FILTER_BILINEAR);
            GuiSetFont(uiFont);
        }
    } else if (FileExists("C:\\Windows\\Fonts\\arial.ttf")) {
        uiFont = LoadFontEx("C:\\Windows\\Fonts\\arial.ttf", 36, vnCodepoints.begin(), (int)vnCodepoints.size());
        if (uiFont.texture.id != 0) {
            GenTextureMipmaps(&uiFont.texture);
            SetTextureFilter(uiFont.texture, TEXTURE_FILTER_BILINEAR);
            GuiSetFont(uiFont);
        }
    }

    if (FileExists("assets/login_bg.png")) {
        loginBgTexture = LoadTexture("assets/login_bg.png");
        if (loginBgTexture.id != 0) {
            SetTextureFilter(loginBgTexture, TEXTURE_FILTER_BILINEAR);
        }
    } else if (FileExists("assets/login_bg.jpg")) {
        loginBgTexture = LoadTexture("assets/login_bg.jpg");
        if (loginBgTexture.id != 0) {
            SetTextureFilter(loginBgTexture, TEXTURE_FILTER_BILINEAR);
        }
    }

    GuiSetStyle(DEFAULT, TEXT_SIZE, 19);
}

void AppUI::loadCustomerProfileFields(Customer* c) {
    if (!c) return;
    strncpy(custProfileName, c->getName().c_str(), sizeof(custProfileName) - 1);
    strncpy(custProfilePhone, c->getPhone().c_str(), sizeof(custProfilePhone) - 1);
    strncpy(custProfilePlate, c->getLicensePlate().c_str(), sizeof(custProfilePlate) - 1);
    strncpy(custProfileCarModel, c->getCarModel().c_str(), sizeof(custProfileCarModel) - 1);
    snprintf(custProfileBattery, sizeof(custProfileBattery), "%.1f", c->getBatteryCapacity());
    snprintf(custProfileBatPct, sizeof(custProfileBatPct), "%.0f", c->getBatteryPercent());
    custProfileVehicleType = (int)c->getVehicleType();
    memset(custOldPassword, 0, sizeof(custOldPassword));
    memset(custNewPassword, 0, sizeof(custNewPassword));
}

void AppUI::DrawVerticalScrollbar(Rectangle viewArea, float contentHeight, float& scrollOffset) {
    float maxScroll = contentHeight - viewArea.height;
    if (maxScroll < 0.0f) maxScroll = 0.0f;

    if (!showTopupModal && CheckCollisionPointRec(GetMousePosition(), viewArea)) {
        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f) {
            scrollOffset -= wheel * 42.0f;
        }
    }

    if (scrollOffset < 0.0f) scrollOffset = 0.0f;
    if (scrollOffset > maxScroll) scrollOffset = maxScroll;

    if (maxScroll > 0.0f) {
        float barX = viewArea.x + viewArea.width - 8.0f;
        DrawRectangleRounded((Rectangle){ barX, viewArea.y + 2.0f, 6.0f, viewArea.height - 4.0f }, 0.5f, 4, (Color){ 226, 232, 240, 255 });
        float thumbH = fmaxf(30.0f, (viewArea.height / contentHeight) * (viewArea.height - 4.0f));
        float thumbY = viewArea.y + 2.0f + (scrollOffset / maxScroll) * (viewArea.height - 4.0f - thumbH);
        DrawRectangleRounded((Rectangle){ barX, thumbY, 6.0f, thumbH }, 0.5f, 4, (Color){ 100, 116, 139, 220 });
    }
}

void AppUI::DrawTextUI(const string& text, float posX, float posY, float fontSize, Color color) {
    if (uiFont.texture.id != 0) {
        float spacing = (fontSize <= 15.0f) ? 0.0f : 0.5f;
        DrawTextEx(uiFont, text.c_str(), (Vector2){ posX, posY }, fontSize, spacing, color);
    } else {
        DrawText(text.c_str(), (int)posX, (int)posY, (int)fontSize, color);
    }
}

void AppUI::DrawTextUICentered(const string& text, float posY, float fontSize, Color color) {
    float textW = 0.0f;
    float spacing = (fontSize <= 15.0f) ? 0.0f : 0.5f;
    if (uiFont.texture.id != 0) {
        Vector2 sz = MeasureTextEx(uiFont, text.c_str(), fontSize, spacing);
        textW = sz.x;
    } else {
        textW = (float)MeasureText(text.c_str(), (int)fontSize);
    }
    float posX = ((float)GetScreenWidth() - textW) / 2.0f;
    DrawTextUI(text, posX, posY, fontSize, color);
}

void AppUI::UpdateDrawFrame() {
    BeginDrawing();
    ClearBackground((Color){ 245, 247, 250, 255 });

    switch (currentState) {
        case STATE_LOGIN:             DrawLogin(); break;
        case STATE_ADMIN_DASHBOARD:   DrawAdminDashboard(); break;
        case STATE_ADMIN_STATIONS:    DrawAdminStations(); break;
        case STATE_ADMIN_CUSTOMERS:   DrawAdminCustomers(); break;
        case STATE_ADMIN_INVOICES:    DrawAdminInvoices(); break;
        case STATE_CUSTOMER_MENU:     DrawCustomerMenu(); break;
        case STATE_CUSTOMER_CHARGING: DrawCustomerCharging(); break;
        case STATE_CUSTOMER_RECEIPT:  DrawCustomerReceipt(); break;
    }

    if (showTopupModal) {
        DrawAdminTopupModal();
    }

    EndDrawing();
}

// =====================================================================
// 1. MAN HINH DANG NHAP (LOGIN SCREEN) - CHE MAT KHAU & NUT HIEN/AN
// =====================================================================

void AppUI::DrawLogin() {
    float screenW = (float)GetScreenWidth();
    float screenH = (float)GetScreenHeight();

    float splitX = screenW * 0.50f;
    Color rightBg = (Color){ 241, 246, 254, 255 };

    float fadeW = 290.0f;
    float fadeStart = splitX - 160.0f;
    float fadeEnd = fadeStart + fadeW;

    if (loginBgTexture.id != 0) {
        float tw = (float)loginBgTexture.width;
        float th = (float)loginBgTexture.height;
        float scale = fmaxf(fadeEnd / tw, screenH / th);
        float sw = fadeEnd / scale;
        float sh = screenH / scale;
        float sx = (tw - sw) / 2.0f;
        float sy = (th - sh) / 2.0f;

        Rectangle sourceRec = { sx, sy, sw, sh };
        Rectangle destRec = { 0, 0, fadeEnd, screenH };
        DrawTexturePro(loginBgTexture, sourceRec, destRec, (Vector2){ 0, 0 }, 0.0f, WHITE);

        DrawRectangleGradientV(0, (int)(screenH * 0.45f), (int)fadeEnd, (int)(screenH * 0.55f), (Color){ 0, 0, 0, 0 }, (Color){ 15, 30, 65, 245 });
        DrawRectangleGradientV(0, 0, (int)fadeEnd, 130, (Color){ 15, 30, 65, 180 }, (Color){ 0, 0, 0, 0 });
    } else {
        DrawRectangleGradientV(0, 0, (int)fadeEnd, (int)screenH, (Color){ 30, 64, 175, 255 }, (Color){ 15, 30, 65, 255 });
    }

    DrawRectangleGradientH((int)fadeStart, 0, (int)fadeW, (int)screenH, (Color){ rightBg.r, rightBg.g, rightBg.b, 0 }, rightBg);
    DrawRectangleGradientH((int)(fadeStart + fadeW * 0.45f), 0, (int)(fadeW * 0.55f), (int)screenH, (Color){ rightBg.r, rightBg.g, rightBg.b, 0 }, (Color){ rightBg.r, rightBg.g, rightBg.b, 200 });
    DrawRectangle((int)fadeEnd - 1, 0, (int)(screenW - fadeEnd + 2), (int)screenH, rightBg);

    DrawTextUI("TRƯỜNG ĐẠI HỌC BÁCH KHOA – ĐẠI HỌC ĐÀ NẴNG", 35, 30, 16, WHITE);
    DrawTextUI("KHOA CÔNG NGHỆ THÔNG TIN", 35, 56, 15, (Color){ 250, 204, 21, 255 });

    float bottomTextY = screenH - 135.0f;
    DrawRectangleRounded((Rectangle){ 35, bottomTextY - 34, 250, 28 }, 0.3f, 4, (Color){ 234, 179, 8, 240 });
    DrawTextUI("ĐỒ ÁN CƠ SỞ LẬP TRÌNH (PBL2)", 48, bottomTextY - 28, 14, (Color){ 15, 23, 42, 255 });

    DrawTextUI("HỆ THỐNG QUẢN LÝ TRẠM SẠC XE ĐIỆN", 35, bottomTextY, 26, WHITE);
    DrawTextUI("Mô hình điều phối trạm sạc, tủ đổi pin xe máy và thanh toán thông minh", 35, bottomTextY + 38, 15, (Color){ 191, 219, 254, 255 });
    DrawTextUI("Ngôn ngữ lập trình C++ • Đồ họa Raylib • Kiến trúc Hướng đối tượng OOP", 35, bottomTextY + 66, 14, (Color){ 147, 197, 253, 255 });

    float rightW = screenW - splitX;
    float formW = 390.0f;
    float cardW = formW + 70.0f;
    float cardH = 460.0f;
    float cardX = splitX + (rightW - cardW) / 2.0f;
    float cardY = (screenH - cardH) / 2.0f;
    if (cardY < 30.0f) cardY = 30.0f;

    DrawRectangleRounded((Rectangle){ cardX, cardY, cardW, cardH }, 0.04f, 4, WHITE);
    DrawRectangleRoundedLines((Rectangle){ cardX, cardY, cardW, cardH }, 0.04f, 4, (Color){ 219, 234, 254, 255 });
    DrawRectangleRounded((Rectangle){ cardX + 25, cardY, cardW - 50, 5 }, 0.5f, 4, (Color){ 234, 179, 8, 255 });

    float formX = cardX + 35.0f;

    DrawRectangleRounded((Rectangle){ formX, cardY + 30, 265, 30 }, 0.3f, 4, (Color){ 254, 243, 199, 255 });
    DrawRectangleRoundedLines((Rectangle){ formX, cardY + 30, 265, 30 }, 0.3f, 4, (Color){ 245, 158, 11, 255 });
    DrawTextUI("PBL2 • DỰ ÁN HỆ THỐNG TRẠM SẠC", formX + 14, cardY + 36, 14, (Color){ 180, 83, 9, 255 });

    DrawTextUI("ĐĂNG NHẬP HỆ THỐNG", formX, cardY + 72, 28, (Color){ 30, 58, 138, 255 });
    DrawTextUI("Quản lý và vận hành trạm sạc & tủ đổi pin xe điện", formX, cardY + 106, 14, (Color){ 100, 116, 139, 255 });

    Rectangle userBox = { formX, cardY + 164, formW, 44 };
    Rectangle passBox = { formX, cardY + 248, formW - 78.0f, 44 };
    Rectangle togglePassBtn = { formX + formW - 72.0f, cardY + 248, 72.0f, 44 };
    Rectangle loginBtn = { formX, cardY + 316, formW, 48 };

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        Vector2 mouse = GetMousePosition();
        if (CheckCollisionPointRec(mouse, userBox)) {
            loginUsernameActive = true;
            loginPasswordActive = false;
        } else if (CheckCollisionPointRec(mouse, passBox)) {
            loginPasswordActive = true;
            loginUsernameActive = false;
        } else if (!CheckCollisionPointRec(mouse, loginBtn) && !CheckCollisionPointRec(mouse, togglePassBtn)) {
            loginUsernameActive = false;
            loginPasswordActive = false;
        }
    }

    if (IsKeyPressed(KEY_TAB)) {
        if (loginUsernameActive) {
            loginUsernameActive = false;
            loginPasswordActive = true;
        } else if (loginPasswordActive) {
            loginPasswordActive = false;
            loginUsernameActive = true;
        }
    }

    bool enterTriggeredLogin = false;
    if (IsKeyPressed(KEY_ENTER)) {
        if (loginUsernameActive) {
            loginUsernameActive = false;
            loginPasswordActive = true;
        } else if (loginPasswordActive) {
            enterTriggeredLogin = true;
        }
    }

    DrawTextUI("Tên đăng nhập (Username):", formX, cardY + 140, 15, (Color){ 30, 41, 59, 255 });
    GuiTextBox(userBox, loginUsername, 64, loginUsernameActive);
    if (loginUsernameActive) {
        DrawRectangleRoundedLines((Rectangle){ userBox.x - 2, userBox.y - 2, userBox.width + 4, userBox.height + 4 }, 0.1f, 4, (Color){ 234, 179, 8, 255 });
    }

    DrawTextUI("Mật khẩu (Password):", formX, cardY + 224, 15, (Color){ 30, 41, 59, 255 });
    GuiTextBox(passBox, loginPassword, 64, loginPasswordActive);
    if (!showLoginPassword) {
        DrawRectangle((int)passBox.x + 2, (int)passBox.y + 2, (int)passBox.width - 4, (int)passBox.height - 4,
                      loginPasswordActive ? (Color){ 255, 255, 255, 255 } : (Color){ 248, 250, 252, 255 });
        string masked(strlen(loginPassword), '*');
        if (loginPasswordActive && ((int)(GetTime() * 2.0) % 2 == 0)) {
            masked += "|";
        }
        DrawTextUI(masked, passBox.x + 8, passBox.y + 12, 19, (Color){ 30, 41, 59, 255 });
    }
    if (loginPasswordActive) {
        DrawRectangleRoundedLines((Rectangle){ passBox.x - 2, passBox.y - 2, passBox.width + 4, passBox.height + 4 }, 0.1f, 4, (Color){ 234, 179, 8, 255 });
    }

    if (GuiButton(togglePassBtn, showLoginPassword ? "Ẩn" : "Hiện")) {
        showLoginPassword = !showLoginPassword;
    }

    Vector2 mousePos = GetMousePosition();
    bool btnHover = CheckCollisionPointRec(mousePos, loginBtn);
    bool btnClick = btnHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

    Color btnBg = btnHover ? (Color){ 37, 99, 235, 255 } : (Color){ 30, 64, 175, 255 };
    Color btnBorder = btnHover ? (Color){ 250, 204, 21, 255 } : (Color){ 234, 179, 8, 255 };
    DrawRectangleRounded(loginBtn, 0.15f, 4, btnBg);
    DrawRectangleRoundedLines(loginBtn, 0.15f, 4, btnBorder);

    float btnTxtW = 120.0f;
    if (uiFont.texture.id != 0) {
        btnTxtW = MeasureTextEx(uiFont, "ĐĂNG NHẬP", 18, 1.0f).x;
    }
    DrawTextUI("ĐĂNG NHẬP", loginBtn.x + (loginBtn.width - btnTxtW) / 2.0f, loginBtn.y + 14, 18, (Color){ 254, 240, 138, 255 });

    if (btnClick || enterTriggeredLogin) {
        loginUsernameActive = false;
        loginPasswordActive = false;
        if (um.login(loginUsername, loginPassword)) {
            loginError = false;
            loginErrorMsg = "";
            if (um.getLoggedInUser()->getRole() == ROLE_ADMIN) {
                currentState = STATE_ADMIN_DASHBOARD;
            } else {
                Customer* c = (Customer*)um.getLoggedInUser();
                loadCustomerProfileFields(c);
                if (c && sem.getActiveSession(c->getId()) != nullptr) {
                    currentState = STATE_CUSTOMER_CHARGING;
                } else {
                    customerTab = 0;
                    currentState = STATE_CUSTOMER_MENU;
                }
            }
        } else {
            loginError = true;
            loginErrorMsg = "Sai tên đăng nhập hoặc mật khẩu!";
        }
    }

    if (loginError) {
        float errW = 240.0f;
        if (uiFont.texture.id != 0) errW = MeasureTextEx(uiFont, loginErrorMsg.c_str(), 15, 1.0f).x;
        DrawTextUI(loginErrorMsg, formX + (formW - errW) / 2.0f, cardY + 382.0f, 15, (Color){ 220, 38, 38, 255 });
    }

    DrawTextUI("Dự án PBL2: Lập trình hướng đối tượng (OOP) • Khoa Công nghệ Thông tin", formX - 10, cardY + cardH + 18.0f, 13, (Color){ 100, 116, 139, 255 });
}

// =====================================================================
// THANH SIDEBAR DIEU HUONG CHO ADMIN
// =====================================================================

void AppUI::DrawAdminSidebar() {
    float sideW = 240.0f;
    float screenH = (float)GetScreenHeight();

    DrawRectangle(0, 0, (int)sideW, (int)screenH, (Color){ 30, 41, 59, 255 });

    DrawRectangle(15, 25, (int)sideW - 30, 60, (Color){ 15, 23, 42, 255 });
    DrawTextUI("EVC ADMIN", 50, 40, 24, (Color){ 56, 189, 248, 255 });

    if (GuiButton((Rectangle){ 15, 115, sideW - 30, 48 }, "Bảng điều khiển")) {
        currentState = STATE_ADMIN_DASHBOARD;
    }
    if (GuiButton((Rectangle){ 15, 175, sideW - 30, 48 }, "Trạm Sạc & Đổi Pin")) {
        currentState = STATE_ADMIN_STATIONS;
    }
    if (GuiButton((Rectangle){ 15, 235, sideW - 30, 48 }, "Khách hàng")) {
        currentState = STATE_ADMIN_CUSTOMERS;
    }
    if (GuiButton((Rectangle){ 15, 295, sideW - 30, 48 }, "Hóa đơn & Phiên sạc")) {
        currentState = STATE_ADMIN_INVOICES;
    }

    if (GuiButton((Rectangle){ 15, screenH - 70, sideW - 30, 48 }, "ĐĂNG XUẤT")) {
        um.logout();
        currentState = STATE_LOGIN;
        memset(loginUsername, 0, sizeof(loginUsername));
        memset(loginPassword, 0, sizeof(loginPassword));
        loginUsernameActive = false;
        loginPasswordActive = false;
        autoSave();
    }
}

// =====================================================================
// 2. ADMIN DASHBOARD (THONG KE TONG QUAN TOAN MAN HINH)
// =====================================================================

void AppUI::DrawAdminDashboard() {
    DrawAdminSidebar();

    float startX = 265.0f;
    float contentW = (float)GetScreenWidth() - startX - 30.0f;

    DrawTextUI("BẢNG THỐNG KÊ TỔNG QUAN HỆ THỐNG", startX, 25, 28, (Color){ 15, 23, 42, 255 });

    int totalStations = sm.getTotalStations();
    int totalSwaps = sm.getTotalSwapStations();
    int totalPorts = sm.getTotalPorts();
    int avail = sm.getPortsByStatus(AVAILABLE);
    int occ = sm.getPortsByStatus(OCCUPIED);
    int maint = sm.getPortsByStatus(MAINTENANCE);
    float revenue = sem.getTotalRevenue();
    float energy = sem.getTotalEnergyConsumed();

    float cardSpacing = 20.0f;
    float cardW = (contentW - 3.0f * cardSpacing) / 4.0f;
    float cardH = 115.0f;
    float cardY = 75.0f;

    DrawRectangleRounded((Rectangle){ startX, cardY, cardW, cardH }, 0.1f, 4, (Color){ 224, 242, 254, 255 });
    DrawTextUI("Trạm sạc / Tủ đổi pin", startX + 18, cardY + 16, 16, (Color){ 3, 105, 161, 255 });
    DrawTextUI(TextFormat("%d / %d", totalStations, totalSwaps), startX + 18, cardY + 45, 42, (Color){ 2, 132, 199, 255 });

    float c2X = startX + (cardW + cardSpacing);
    DrawRectangleRounded((Rectangle){ c2X, cardY, cardW, cardH }, 0.1f, 4, (Color){ 220, 252, 231, 255 });
    DrawTextUI("Cổng trống (Available)", c2X + 18, cardY + 16, 16, (Color){ 21, 128, 61, 255 });
    DrawTextUI(TextFormat("%d / %d", avail, totalPorts), c2X + 18, cardY + 45, 42, (Color){ 22, 163, 74, 255 });

    float c3X = startX + 2.0f * (cardW + cardSpacing);
    DrawRectangleRounded((Rectangle){ c3X, cardY, cardW, cardH }, 0.1f, 4, (Color){ 254, 243, 199, 255 });
    DrawTextUI("Đang sạc (Occupied)", c3X + 18, cardY + 16, 16, (Color){ 180, 83, 9, 255 });
    DrawTextUI(TextFormat("%d", occ), c3X + 18, cardY + 45, 42, (Color){ 217, 119, 6, 255 });

    float c4X = startX + 3.0f * (cardW + cardSpacing);
    DrawRectangleRounded((Rectangle){ c4X, cardY, cardW, cardH }, 0.1f, 4, (Color){ 254, 226, 226, 255 });
    DrawTextUI("Bảo trì (Maintenance)", c4X + 18, cardY + 16, 16, (Color){ 185, 28, 28, 255 });
    DrawTextUI(TextFormat("%d", maint), c4X + 18, cardY + 45, 42, (Color){ 220, 38, 38, 255 });

    float boxW = (contentW - 20.0f) / 2.0f;
    float boxH = 95.0f;
    float boxY = cardY + cardH + 18.0f;

    DrawRectangleRounded((Rectangle){ startX, boxY, boxW, boxH }, 0.1f, 4, (Color){ 238, 242, 255, 255 });
    DrawTextUI("Tổng doanh thu hệ thống", startX + 22, boxY + 15, 17, (Color){ 67, 56, 202, 255 });
    DrawTextUI(formatMoney(revenue), startX + 22, boxY + 45, 28, (Color){ 79, 70, 229, 255 });

    DrawRectangleRounded((Rectangle){ startX + boxW + 20.0f, boxY, boxW, boxH }, 0.1f, 4, (Color){ 243, 232, 255, 255 });
    DrawTextUI("Tổng điện năng tiêu thụ (Đồng hồ điện tổng)", startX + boxW + 42, boxY + 15, 17, (Color){ 126, 34, 206, 255 });
    DrawTextUI(TextFormat("%.2f kWh", energy), startX + boxW + 42, boxY + 45, 28, (Color){ 147, 51, 234, 255 });

    float tableY = boxY + boxH + 35.0f;
    float tableH = (float)GetScreenHeight() - tableY - 25.0f;

    DrawTextUI("CÁC PHIÊN SẠC ĐANG DIỄN RA (LIVE SESSIONS)", startX, tableY - 28.0f, 20, (Color){ 30, 41, 59, 255 });
    DrawRectangle((int)startX, (int)tableY, (int)contentW, (int)tableH, WHITE);
    DrawRectangleLines((int)startX, (int)tableY, (int)contentW, (int)tableH, (Color){ 203, 213, 225, 255 });

    DrawRectangle((int)startX, (int)tableY, (int)contentW, 40, (Color){ 241, 245, 249, 255 });
    DrawTextUI("Mã Phiên", startX + 20, tableY + 10, 16, (Color){ 71, 85, 105, 255 });
    DrawTextUI("Khách Hàng", startX + contentW * 0.22f, tableY + 10, 16, (Color){ 71, 85, 105, 255 });
    DrawTextUI("Trạm Sạc", startX + contentW * 0.44f, tableY + 10, 16, (Color){ 71, 85, 105, 255 });
    DrawTextUI("Cổng", startX + contentW * 0.68f, tableY + 10, 16, (Color){ 71, 85, 105, 255 });
    DrawTextUI("Thời Gian Bắt Đầu", startX + contentW * 0.80f, tableY + 10, 16, (Color){ 71, 85, 105, 255 });

    Rectangle viewArea = { startX, tableY + 40.0f, contentW, tableH - 40.0f };
    int liveCount = 0;
    for (auto& s : sem.getSessions()) {
        if (s.getIsActive()) liveCount++;
    }
    float totalContentH = liveCount * 36.0f + 20.0f;
    DrawVerticalScrollbar(viewArea, totalContentH, scrollAdminDashboard);

    BeginScissorMode((int)viewArea.x, (int)viewArea.y, (int)viewArea.width - 10, (int)viewArea.height);
    float py = viewArea.y + 12.0f - scrollAdminDashboard;
    for (auto& s : sem.getSessions()) {
        if (s.getIsActive()) {
            Customer* c = um.getCustomerById(s.getCustomerId());
            string custName = c ? c->getName() : s.getCustomerId();
            ChargingStation* st = sm.getStationById(s.getStationId());
            string stName = st ? st->getName() : s.getStationId();

            DrawTextUI(s.getSessionId(), startX + 20, py, 16, (Color){ 15, 23, 42, 255 });
            DrawTextUI(custName, startX + contentW * 0.22f, py, 16, (Color){ 15, 23, 42, 255 });
            DrawTextUI(stName, startX + contentW * 0.44f, py, 16, (Color){ 15, 23, 42, 255 });
            DrawTextUI(s.getPortId(), startX + contentW * 0.68f, py, 16, (Color){ 217, 119, 6, 255 });
            DrawTextUI(formatTime(s.getStartTime()), startX + contentW * 0.80f, py, 16, (Color){ 100, 116, 139, 255 });

            py += 36.0f;
        }
    }
    if (liveCount == 0) {
        DrawTextUI("Hiện không có phiên sạc nào đang diễn ra trên hệ thống.", startX + contentW * 0.28f, viewArea.y + viewArea.height * 0.40f, 18, (Color){ 148, 163, 184, 255 });
    }
    EndScissorMode();
}

// =====================================================================
// 3. ADMIN: QUAN LY TRAM SAC DIEN & TU DOI PIN XE MAY
// =====================================================================

void AppUI::DrawAdminStations() {
    DrawAdminSidebar();

    float startX = 265.0f;
    float contentW = (float)GetScreenWidth() - startX - 30.0f;

    DrawTextUI("QUẢN LÝ TRẠM SẠC & TỦ ĐỔI PIN", startX, 25, 28, (Color){ 15, 23, 42, 255 });

    float addSwapBtnW = 220.0f;
    float addBtnW = 220.0f;
    if (GuiButton((Rectangle){ startX + contentW - addBtnW - addSwapBtnW - 12.0f, 20, addSwapBtnW, 40 }, "+ THÊM TỦ ĐỔI PIN")) {
        showAddSwapForm = !showAddSwapForm;
        showEditSwapForm = false;
        showAddStationForm = false;
        showEditStationForm = false;
        showAddPortForm = false;
        showEditPortPriceForm = false;
        memset(swapStationName, 0, sizeof(swapStationName));
        memset(swapStationAddress, 0, sizeof(swapStationAddress));
        strcpy(swapStationSlots, "10");
        strcpy(swapStationFee, "25000");
        stationStatusMsg = "";
    }
    if (GuiButton((Rectangle){ startX + contentW - addBtnW, 20, addBtnW, 40 }, "+ THÊM TRẠM SẠC MỚI")) {
        showAddStationForm = !showAddStationForm;
        showEditStationForm = false;
        showAddSwapForm = false;
        showEditSwapForm = false;
        showAddPortForm = false;
        showEditPortPriceForm = false;
        stationStatusMsg = "";
    }

    if (!stationStatusMsg.empty()) {
        DrawTextUI(stationStatusMsg, startX, 62, 16, (stationStatusMsg.find("thành công") != string::npos || stationStatusMsg.find("Đã nạp") != string::npos) ? GREEN : RED);
    }

    // FORM THÊM TRẠM SẠC MỚI
    if (showAddStationForm) {
        float formY = 85.0f;
        float formH = 125.0f;
        DrawRectangleRounded((Rectangle){ startX, formY, contentW, formH }, 0.05f, 4, (Color){ 241, 245, 249, 255 });
        DrawRectangleRoundedLines((Rectangle){ startX, formY, contentW, formH }, 0.05f, 4, (Color){ 148, 163, 184, 255 });
        DrawTextUI("NHẬP THÔNG TIN TRẠM SẠC MỚI:", startX + 20, formY + 12, 17, (Color){ 30, 41, 59, 255 });

        Rectangle nameBox = { startX + 105, formY + 42, 260, 34 };
        Rectangle addrBox = { startX + 460, formY + 42, contentW - 480, 34 };

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 m = GetMousePosition();
            if (CheckCollisionPointRec(m, nameBox)) {
                activeStationName = true;
                activeStationAddress = false;
            } else if (CheckCollisionPointRec(m, addrBox)) {
                activeStationAddress = true;
                activeStationName = false;
            }
        }

        DrawTextUI("Tên trạm:", startX + 20, formY + 48, 16, DARKGRAY);
        GuiTextBox(nameBox, newStationName, 128, activeStationName);

        DrawTextUI("Địa chỉ:", startX + 390, formY + 48, 16, DARKGRAY);
        GuiTextBox(addrBox, newStationAddress, 128, activeStationAddress);

        if (GuiButton((Rectangle){ startX + contentW - 270, formY + 82, 145, 34 }, "Xác Nhận Thêm")) {
            if (strlen(newStationName) == 0 || strlen(newStationAddress) == 0) {
                stationStatusMsg = "Vui lòng nhập đầy đủ tên và địa chỉ trạm!";
            } else {
                string newId = sm.generateNextStationId();
                ChargingStation st(newId, newStationName, newStationAddress);
                sm.addStation(st);
                autoSave();
                stationStatusMsg = "Thêm trạm sạc " + newId + " thành công!";
                memset(newStationName, 0, sizeof(newStationName));
                memset(newStationAddress, 0, sizeof(newStationAddress));
                showAddStationForm = false;
            }
        }
        if (GuiButton((Rectangle){ startX + contentW - 115, formY + 82, 95, 34 }, "Hủy")) {
            showAddStationForm = false;
        }
    }

    // FORM SỬA THÔNG TIN TRẠM SẠC (StationManager::updateStation)
    if (showEditStationForm) {
        float formY = 85.0f;
        float formH = 125.0f;
        DrawRectangleRounded((Rectangle){ startX, formY, contentW, formH }, 0.05f, 4, (Color){ 224, 242, 254, 255 });
        DrawRectangleRoundedLines((Rectangle){ startX, formY, contentW, formH }, 0.05f, 4, (Color){ 2, 132, 199, 255 });
        DrawTextUI(TextFormat("CẬP NHẬT THÔNG TIN TRẠM SẠC: %s", editStationId.c_str()), startX + 20, formY + 12, 17, (Color){ 3, 105, 161, 255 });

        Rectangle nameBox = { startX + 105, formY + 42, 260, 34 };
        Rectangle addrBox = { startX + 460, formY + 42, contentW - 480, 34 };

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 m = GetMousePosition();
            if (CheckCollisionPointRec(m, nameBox)) {
                activeEditStationName = true;
                activeEditStationAddress = false;
            } else if (CheckCollisionPointRec(m, addrBox)) {
                activeEditStationAddress = true;
                activeEditStationName = false;
            }
        }

        DrawTextUI("Tên trạm:", startX + 20, formY + 48, 16, DARKGRAY);
        GuiTextBox(nameBox, editStationName, 128, activeEditStationName);

        DrawTextUI("Địa chỉ:", startX + 390, formY + 48, 16, DARKGRAY);
        GuiTextBox(addrBox, editStationAddress, 128, activeEditStationAddress);

        if (GuiButton((Rectangle){ startX + contentW - 270, formY + 82, 145, 34 }, "Lưu Cập Nhật")) {
            if (strlen(editStationName) == 0 || strlen(editStationAddress) == 0) {
                stationStatusMsg = "Vui lòng nhập đầy đủ tên và địa chỉ trạm!";
            } else {
                sm.updateStation(editStationId, editStationName, editStationAddress);
                autoSave();
                stationStatusMsg = "Cập nhật thông tin trạm " + editStationId + " thành công!";
                showEditStationForm = false;
            }
        }
        if (GuiButton((Rectangle){ startX + contentW - 115, formY + 82, 95, 34 }, "Hủy")) {
            showEditStationForm = false;
        }
    }

    // FORM THÊM / SỬA TỦ ĐỔI PIN XE MÁY (SwapStation)
    if (showAddSwapForm || showEditSwapForm) {
        float formY = 85.0f;
        float formH = 135.0f;
        DrawRectangleRounded((Rectangle){ startX, formY, contentW, formH }, 0.05f, 4, (Color){ 243, 232, 255, 255 });
        DrawRectangleRoundedLines((Rectangle){ startX, formY, contentW, formH }, 0.05f, 4, (Color){ 147, 51, 234, 255 });
        DrawTextUI(showAddSwapForm ? "THÊM TỦ ĐỔI PIN XE MÁY ĐIỆN MỚI:" : TextFormat("CẬP NHẬT TỦ ĐỔI PIN: %s", editSwapStationId.c_str()),
                   startX + 20, formY + 12, 17, (Color){ 107, 33, 168, 255 });

        Rectangle bName = { startX + 95, formY + 44, 220, 34 };
        Rectangle bAddr = { startX + 395, formY + 44, 270, 34 };
        Rectangle bSlots = { startX + 760, formY + 44, 70, 34 };
        Rectangle bFee = { startX + 935, formY + 44, 105, 34 };

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 m = GetMousePosition();
            if (CheckCollisionPointRec(m, bName)) activeSwapField = 1;
            else if (CheckCollisionPointRec(m, bAddr)) activeSwapField = 2;
            else if (CheckCollisionPointRec(m, bSlots)) activeSwapField = 3;
            else if (CheckCollisionPointRec(m, bFee)) activeSwapField = 4;
        }

        DrawTextUI("Tên tủ:", startX + 20, formY + 50, 15, DARKGRAY);
        GuiTextBox(bName, swapStationName, 128, activeSwapField == 1);

        DrawTextUI("Địa chỉ:", startX + 330, formY + 50, 15, DARKGRAY);
        GuiTextBox(bAddr, swapStationAddress, 128, activeSwapField == 2);

        DrawTextUI("Số ngăn:", startX + 680, formY + 50, 15, DARKGRAY);
        GuiTextBox(bSlots, swapStationSlots, 32, activeSwapField == 3);

        DrawTextUI("Phí đổi (đ):", startX + 845, formY + 50, 15, DARKGRAY);
        GuiTextBox(bFee, swapStationFee, 32, activeSwapField == 4);

        if (GuiButton((Rectangle){ startX + contentW - 270, formY + 88, 145, 34 }, showAddSwapForm ? "Xác Nhận Thêm" : "Lưu Cập Nhật")) {
            if (strlen(swapStationName) == 0 || strlen(swapStationAddress) == 0) {
                stationStatusMsg = "Vui lòng nhập đầy đủ tên và địa chỉ tủ đổi pin!";
            } else {
                int slots = atoi(swapStationSlots);
                if (slots <= 0) slots = 10;
                float fee = (float)atof(swapStationFee);
                if (fee <= 0.0f) fee = 25000.0f;

                if (showAddSwapForm) {
                    string newSwId = sm.generateNextSwapStationId();
                    sm.addSwapStation(SwapStation(newSwId, swapStationName, swapStationAddress, slots, slots, fee, 0.0f));
                    autoSave();
                    stationStatusMsg = "Thêm tủ đổi pin " + newSwId + " thành công!";
                    showAddSwapForm = false;
                } else {
                    sm.updateSwapStation(editSwapStationId, swapStationName, swapStationAddress, slots, fee);
                    autoSave();
                    stationStatusMsg = "Cập nhật tủ đổi pin " + editSwapStationId + " thành công!";
                    showEditSwapForm = false;
                }
            }
        }
        if (GuiButton((Rectangle){ startX + contentW - 115, formY + 88, 95, 34 }, "Hủy")) {
            showAddSwapForm = false;
            showEditSwapForm = false;
        }
    }

    // FORM THÊM CỔNG SẠC MỚI VÀO TRẠM CỤ THỂ
    if (showAddPortForm) {
        float formY = 85.0f;
        float formH = 135.0f;
        DrawRectangleRounded((Rectangle){ startX, formY, contentW, formH }, 0.05f, 4, (Color){ 254, 243, 199, 255 });
        DrawRectangleRoundedLines((Rectangle){ startX, formY, contentW, formH }, 0.05f, 4, (Color){ 217, 119, 6, 255 });
        DrawTextUI(TextFormat("THÊM CỔNG SẠC CHO TRẠM: %s", targetStationIdForPort.c_str()), startX + 20, formY + 12, 17, (Color){ 180, 83, 9, 255 });

        DrawTextUI("Loại cổng:", startX + 20, formY + 48, 16, DARKGRAY);
        if (GuiButton((Rectangle){ startX + 110, formY + 44, 125, 32 }, selectedPortType == 0 ? "[AC Standard]" : "AC Standard")) selectedPortType = 0;
        if (GuiButton((Rectangle){ startX + 245, formY + 44, 110, 32 }, selectedPortType == 1 ? "[DC Fast]" : "DC Fast")) selectedPortType = 1;
        if (GuiButton((Rectangle){ startX + 365, formY + 44, 145, 32 }, selectedPortType == 2 ? "[Supercharge]" : "Supercharge")) selectedPortType = 2;

        Rectangle pwrBox = { startX + 660, formY + 44, 80, 32 };
        Rectangle prcBox = { startX + 840, formY + 44, 90, 32 };

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 m = GetMousePosition();
            if (CheckCollisionPointRec(m, pwrBox)) {
                activePortPower = true;
                activePortPrice = false;
            } else if (CheckCollisionPointRec(m, prcBox)) {
                activePortPrice = true;
                activePortPower = false;
            }
        }

        DrawTextUI("Công suất (kW):", startX + 530, formY + 48, 16, DARKGRAY);
        GuiTextBox(pwrBox, newPortPower, 32, activePortPower);

        DrawTextUI("Giá/kWh:", startX + 760, formY + 48, 16, DARKGRAY);
        GuiTextBox(prcBox, newPortPrice, 32, activePortPrice);

        if (GuiButton((Rectangle){ startX + contentW - 270, formY + 90, 145, 34 }, "Xác Nhận Thêm")) {
            float pwr = (float)atof(newPortPower);
            float prc = (float)atof(newPortPrice);
            if (pwr <= 0) pwr = 22.0f;
            if (prc <= 0) prc = 3500.0f;

            string portId = sm.generateNextPortId(targetStationIdForPort);
            ChargingPort cp(portId, (PortType)selectedPortType, pwr, prc, AVAILABLE, "");
            sm.addPortToStation(targetStationIdForPort, cp);
            autoSave();
            stationStatusMsg = "Thêm cổng " + portId + " vào trạm " + targetStationIdForPort + " thành công!";
            showAddPortForm = false;
        }
        if (GuiButton((Rectangle){ startX + contentW - 115, formY + 90, 95, 34 }, "Hủy")) {
            showAddPortForm = false;
        }
    }

    // FORM SỬA ĐƠN GIÁ CỔNG SẠC (StationManager::updatePortPrice)
    if (showEditPortPriceForm) {
        float formY = 85.0f;
        float formH = 110.0f;
        DrawRectangleRounded((Rectangle){ startX, formY, contentW, formH }, 0.05f, 4, (Color){ 220, 252, 231, 255 });
        DrawRectangleRoundedLines((Rectangle){ startX, formY, contentW, formH }, 0.05f, 4, (Color){ 22, 163, 74, 255 });
        DrawTextUI(TextFormat("CẬP NHẬT ĐƠN GIÁ ĐIỆN CHO CỔNG %s (TRẠM %s):", editPortId.c_str(), editPortStationId.c_str()), startX + 20, formY + 14, 17, (Color){ 21, 128, 61, 255 });

        Rectangle prcBox = { startX + 215, formY + 50, 160, 34 };
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 m = GetMousePosition();
            activeEditPortPrice = CheckCollisionPointRec(m, prcBox);
        }

        DrawTextUI("Đơn giá mới (VNĐ/kWh):", startX + 20, formY + 56, 16, DARKGRAY);
        GuiTextBox(prcBox, editPortPriceBuf, 32, activeEditPortPrice);

        if (GuiButton((Rectangle){ startX + 395, formY + 50, 150, 34 }, "Lưu Đơn Giá")) {
            float newPrc = (float)atof(editPortPriceBuf);
            if (newPrc <= 0.0f) {
                stationStatusMsg = "Đơn giá điện phải lớn hơn 0 VNĐ/kWh!";
            } else {
                sm.updatePortPrice(editPortStationId, editPortId, newPrc);
                autoSave();
                stationStatusMsg = "Cập nhật đơn giá cổng " + editPortId + " (Trạm " + editPortStationId + ") thành công!";
                showEditPortPriceForm = false;
            }
        }
        if (GuiButton((Rectangle){ startX + 555, formY + 50, 95, 34 }, "Hủy")) {
            showEditPortPriceForm = false;
        }
    }

    // VÙNG CUỘN DANH SÁCH TRẠM SẠC & TỦ ĐỔI PIN
    bool anyFormOpen = (showAddStationForm || showEditStationForm || showAddSwapForm || showEditSwapForm || showAddPortForm || showEditPortPriceForm);
    float listStartY = anyFormOpen ? 235.0f : 90.0f;
    float listH = (float)GetScreenHeight() - listStartY - 20.0f;
    Rectangle viewArea = { startX, listStartY, contentW, listH };

    float totalContentH = 40.0f;
    for (auto& st : sm.getStations()) {
        totalContentH += 50.0f;
        if (st.getPorts().empty()) totalContentH += 35.0f;
        else totalContentH += (float)st.getPorts().size() * 44.0f;
        totalContentH += 10.0f;
    }
    totalContentH += 45.0f + (float)sm.getSwapStations().size() * 52.0f + 20.0f;

    DrawVerticalScrollbar(viewArea, totalContentH, scrollAdminStations);
    float listW = contentW - 14.0f;

    BeginScissorMode((int)viewArea.x, (int)viewArea.y, (int)viewArea.width, (int)viewArea.height);
    float y = listStartY - scrollAdminStations;

    DrawTextUI("I. DANH SÁCH TRẠM SẠC ĐIỆN (HỖ TRỢ Ô TÔ ĐIỆN & XE MÁY ĐIỆN)", startX, y, 18, (Color){ 30, 58, 138, 255 });
    y += 30.0f;

    for (auto& st : sm.getStations()) {
        DrawRectangleRounded((Rectangle){ startX, y, listW, 44 }, 0.05f, 4, (Color){ 226, 232, 240, 255 });
        DrawRectangleRoundedLines((Rectangle){ startX, y, listW, 44 }, 0.05f, 4, (Color){ 203, 213, 225, 255 });

        float stationKWh = sem.getStationTotalKWh(st.getStationId());
        DrawTextUI(TextFormat("[%s] %s", st.getStationId().c_str(), st.getName().c_str()), startX + 15, y + 11, 18, (Color){ 15, 23, 42, 255 });
        DrawTextUI(TextFormat("Địa chỉ: %s", st.getAddress().c_str()), startX + 235, y + 12, 15, (Color){ 71, 85, 105, 255 });
        DrawTextUI(TextFormat("Đồng hồ điện: %.2f kWh", stationKWh), startX + listW - 555, y + 12, 15, (Color){ 126, 34, 206, 255 });

        if (GuiButton((Rectangle){ startX + listW - 350, y + 6, 100, 32 }, "Sửa Trạm")) {
            editStationId = st.getStationId();
            strncpy(editStationName, st.getName().c_str(), sizeof(editStationName) - 1);
            strncpy(editStationAddress, st.getAddress().c_str(), sizeof(editStationAddress) - 1);
            showEditStationForm = true;
            showAddStationForm = false;
            showAddSwapForm = false;
            showEditSwapForm = false;
            showAddPortForm = false;
            showEditPortPriceForm = false;
            stationStatusMsg = "";
        }

        if (GuiButton((Rectangle){ startX + listW - 240, y + 6, 125, 32 }, "+ Thêm Cổng")) {
            targetStationIdForPort = st.getStationId();
            showAddPortForm = true;
            showAddStationForm = false;
            showEditStationForm = false;
            showAddSwapForm = false;
            showEditSwapForm = false;
            showEditPortPriceForm = false;
            stationStatusMsg = "";
        }

        if (GuiButton((Rectangle){ startX + listW - 105, y + 6, 95, 32 }, "Xóa Trạm")) {
            if (sm.deleteStation(st.getStationId())) {
                autoSave();
                stationStatusMsg = "Xóa trạm " + st.getStationId() + " thành công!";
                break;
            } else {
                stationStatusMsg = "Không thể xóa trạm vì đang có cổng đang được sạc!";
            }
        }
        y += 50.0f;

        if (st.getPorts().empty()) {
            DrawTextUI("  (Trạm chưa có cổng sạc nào. Nhấn '+ Thêm Cổng' để bổ sung)", startX + 30, y + 5, 15, (Color){ 148, 163, 184, 255 });
            y += 35.0f;
        } else {
            for (auto& p : st.getPorts()) {
                DrawRectangleRounded((Rectangle){ startX + 20, y, listW - 20, 38 }, 0.05f, 4, WHITE);
                DrawRectangleRoundedLines((Rectangle){ startX + 20, y, listW - 20, 38 }, 0.05f, 4, (Color){ 241, 245, 249, 255 });

                string typeStr = (p.getType() == AC_STANDARD) ? "AC Standard" : ((p.getType() == DC_FAST) ? "DC Fast" : "DC Supercharge");
                string statusStr = (p.getStatus() == AVAILABLE) ? "TRỐNG (Available)" : ((p.getStatus() == OCCUPIED) ? "ĐANG SẠC" : "BẢO TRÌ (Maintenance)");
                Color stColor = (p.getStatus() == AVAILABLE) ? (Color){ 22, 163, 74, 255 } : ((p.getStatus() == OCCUPIED) ? (Color){ 217, 119, 6, 255 } : (Color){ 220, 38, 38, 255 });

                DrawTextUI(TextFormat("Cổng %s: %s | %.0f kW | %.0f đ/kWh", p.getPortId().c_str(), typeStr.c_str(), p.getPowerKW(), p.getPricePerKWh()), startX + 40, y + 9, 16, (Color){ 30, 41, 59, 255 });
                DrawTextUI(statusStr, startX + listW * 0.45f, y + 9, 16, stColor);

                if (p.getStatus() != OCCUPIED) {
                    if (GuiButton((Rectangle){ startX + listW - 315, y + 4, 85, 30 }, "Sửa Giá")) {
                        editPortStationId = st.getStationId();
                        editPortId = p.getPortId();
                        snprintf(editPortPriceBuf, sizeof(editPortPriceBuf), "%.0f", p.getPricePerKWh());
                        showEditPortPriceForm = true;
                        showAddStationForm = false;
                        showEditStationForm = false;
                        showAddSwapForm = false;
                        showEditSwapForm = false;
                        showAddPortForm = false;
                        stationStatusMsg = "";
                    }
                    const char* btnLabel = (p.getStatus() == AVAILABLE) ? "Đặt Bảo Trì" : "Mở Hoạt Động";
                    if (GuiButton((Rectangle){ startX + listW - 220, y + 4, 125, 30 }, btnLabel)) {
                        PortStatus newSt = (p.getStatus() == AVAILABLE) ? MAINTENANCE : AVAILABLE;
                        sm.updatePortStatus(st.getStationId(), p.getPortId(), newSt);
                        autoSave();
                    }
                    if (GuiButton((Rectangle){ startX + listW - 85, y + 4, 75, 30 }, "Xóa")) {
                        sm.deletePort(st.getStationId(), p.getPortId());
                        autoSave();
                        break;
                    }
                } else {
                    DrawTextUI("[Đang phục vụ xe sạc]", startX + listW - 200, y + 9, 15, (Color){ 217, 119, 6, 255 });
                }
                y += 44.0f;
            }
        }
        y += 10.0f;
    }

    y += 10.0f;
    DrawTextUI("II. DANH SÁCH TRẠM / TỦ ĐỔI PIN NHANH (DÀNH RIÊNG CHO XE MÁY ĐIỆN)", startX, y, 18, (Color){ 107, 33, 168, 255 });
    y += 30.0f;

    for (auto& sw : sm.getSwapStations()) {
        DrawRectangleRounded((Rectangle){ startX, y, listW, 44 }, 0.05f, 4, (Color){ 243, 232, 255, 255 });
        DrawRectangleRoundedLines((Rectangle){ startX, y, listW, 44 }, 0.05f, 4, (Color){ 216, 180, 254, 255 });

        float swKWh = fmaxf(sw.getTotalKWh(), sem.getStationTotalKWh(sw.getStationId()));
        DrawTextUI(TextFormat("[%s] %s – %s", sw.getStationId().c_str(), sw.getName().c_str(), sw.getAddress().c_str()), startX + 15, y + 11, 16, (Color){ 15, 23, 42, 255 });
        DrawTextUI(TextFormat("Pin đầy: %d/%d | Phí: %s | Đồng hồ: %.2f kWh",
                   sw.getAvailableBatteries(), sw.getTotalSlots(), formatMoney(sw.getSwapFee()).c_str(), swKWh),
                   startX + listW * 0.42f, y + 12, 15, (Color){ 107, 33, 168, 255 });

        if (GuiButton((Rectangle){ startX + listW - 315, y + 6, 110, 32 }, "Nạp Đầy Pin")) {
            sm.restockSwapStation(sw.getStationId());
            autoSave();
            stationStatusMsg = "Đã nạp đầy toàn bộ pin cho tủ " + sw.getStationId() + " thành công!";
        }
        if (GuiButton((Rectangle){ startX + listW - 195, y + 6, 90, 32 }, "Sửa Tủ")) {
            editSwapStationId = sw.getStationId();
            strncpy(swapStationName, sw.getName().c_str(), sizeof(swapStationName) - 1);
            strncpy(swapStationAddress, sw.getAddress().c_str(), sizeof(swapStationAddress) - 1);
            snprintf(swapStationSlots, sizeof(swapStationSlots), "%d", sw.getTotalSlots());
            snprintf(swapStationFee, sizeof(swapStationFee), "%.0f", sw.getSwapFee());
            showEditSwapForm = true;
            showAddSwapForm = false;
            showAddStationForm = false;
            showEditStationForm = false;
            showAddPortForm = false;
            showEditPortPriceForm = false;
            stationStatusMsg = "";
        }
        if (GuiButton((Rectangle){ startX + listW - 95, y + 6, 85, 32 }, "Xóa Tủ")) {
            string delSwId = sw.getStationId();
            if (sm.deleteSwapStation(delSwId)) {
                autoSave();
                stationStatusMsg = "Xóa tủ đổi pin " + delSwId + " thành công!";
                break;
            }
        }
        y += 52.0f;
    }

    EndScissorMode();
}

// =====================================================================
// 4. ADMIN: QUAN LY KHACH HANG & PHAN LOAI XE (O TO / XE MAY)
// =====================================================================

void AppUI::DrawAdminCustomers() {
    DrawAdminSidebar();

    float startX = 265.0f;
    float contentW = (float)GetScreenWidth() - startX - 30.0f;

    DrawTextUI("QUẢN LÝ KHÁCH HÀNG & TÀI KHOẢN", startX, 25, 28, (Color){ 15, 23, 42, 255 });

    Rectangle searchBox = { startX + 260, 65, 240, 36 };
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        Vector2 m = GetMousePosition();
        activeCustomerSearch = CheckCollisionPointRec(m, searchBox);
    }

    DrawTextUI("Tìm kiếm (Tên / SĐT / Biển số):", startX, 72, 16, DARKGRAY);
    GuiTextBox(searchBox, customerSearch, 128, activeCustomerSearch);

    // Nút sắp xếp khách hàng theo số dư ví sử dụng MyVector::sort và operator< / operator>
    if (GuiButton((Rectangle){ startX + 510, 65, 110, 36 }, "Ví Tăng Dần")) {
        um.sortCustomersByBalance(true);
    }
    if (GuiButton((Rectangle){ startX + 628, 65, 115, 36 }, "Ví Giảm Dần")) {
        um.sortCustomersByBalance(false);
    }

    float addCustBtnW = 235.0f;
    if (GuiButton((Rectangle){ startX + contentW - addCustBtnW, 63, addCustBtnW, 38 }, "+ THÊM TÀI KHOẢN KHÁCH")) {
        showAddCustomerForm = !showAddCustomerForm;
        showEditCustomerForm = false;
        customerStatusMsg = "";
    }

    if (!customerStatusMsg.empty()) {
        DrawTextUI(customerStatusMsg, startX, 108, 16, (customerStatusMsg.find("thành công") != string::npos) ? GREEN : RED);
    }

    // FORM THÊM TÀI KHOẢN KHÁCH HÀNG MỚI (CÓ CHỌN Ô TÔ ĐIỆN / XE MÁY ĐIỆN)
    if (showAddCustomerForm) {
        float formY = 130.0f;
        float formH = 190.0f;
        DrawRectangleRounded((Rectangle){ startX, formY, contentW, formH }, 0.05f, 4, (Color){ 241, 245, 249, 255 });
        DrawRectangleRoundedLines((Rectangle){ startX, formY, contentW, formH }, 0.05f, 4, (Color){ 148, 163, 184, 255 });
        DrawTextUI("THÔNG TIN TÀI KHOẢN KHÁCH HÀNG MỚI:", startX + 20, formY + 12, 17, (Color){ 30, 41, 59, 255 });

        Rectangle bUser = { startX + 110, formY + 42, 140, 32 };
        Rectangle bPass = { startX + 355, formY + 42, 140, 32 };
        Rectangle bName = { startX + 585, formY + 42, contentW - 605, 32 };
        Rectangle bPhone = { startX + 110, formY + 89, 140, 32 };
        Rectangle bPlate = { startX + 355, formY + 89, 140, 32 };
        Rectangle bCar = { startX + 585, formY + 89, 130, 32 };
        Rectangle bBat = { startX + 810, formY + 89, 85, 32 };
        Rectangle bBal = { startX + 185, formY + 136, 160, 32 };

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 m = GetMousePosition();
            if (CheckCollisionPointRec(m, bUser)) activeCustField = 1;
            else if (CheckCollisionPointRec(m, bPass)) activeCustField = 2;
            else if (CheckCollisionPointRec(m, bName)) activeCustField = 3;
            else if (CheckCollisionPointRec(m, bPhone)) activeCustField = 4;
            else if (CheckCollisionPointRec(m, bPlate)) activeCustField = 5;
            else if (CheckCollisionPointRec(m, bCar)) activeCustField = 6;
            else if (CheckCollisionPointRec(m, bBat)) activeCustField = 7;
            else if (CheckCollisionPointRec(m, bBal)) activeCustField = 8;
        }

        DrawTextUI("Tài khoản:", startX + 20, formY + 48, 15, DARKGRAY);
        GuiTextBox(bUser, newCustUsername, 64, activeCustField == 1);

        DrawTextUI("Mật khẩu:", startX + 270, formY + 48, 15, DARKGRAY);
        GuiTextBox(bPass, newCustPassword, 64, activeCustField == 2);

        DrawTextUI("Họ Tên:", startX + 515, formY + 48, 15, DARKGRAY);
        GuiTextBox(bName, newCustName, 64, activeCustField == 3);

        DrawTextUI("SĐT:", startX + 20, formY + 95, 15, DARKGRAY);
        GuiTextBox(bPhone, newCustPhone, 32, activeCustField == 4);

        DrawTextUI("Biển số xe:", startX + 270, formY + 95, 15, DARKGRAY);
        GuiTextBox(bPlate, newCustPlate, 32, activeCustField == 5);

        DrawTextUI("Dòng xe:", startX + 515, formY + 95, 15, DARKGRAY);
        GuiTextBox(bCar, newCustCarModel, 32, activeCustField == 6);

        DrawTextUI("Pin kWh:", startX + 735, formY + 95, 15, DARKGRAY);
        GuiTextBox(bBat, newCustBattery, 32, activeCustField == 7);

        DrawTextUI("Số dư ban đầu (VNĐ):", startX + 20, formY + 142, 15, DARKGRAY);
        GuiTextBox(bBal, newCustBalance, 32, activeCustField == 8);

        DrawTextUI("Loại xe:", startX + 365, formY + 142, 15, DARKGRAY);
        if (GuiButton((Rectangle){ startX + 430, formY + 136, 115, 32 }, newCustVehicleType == 0 ? "[Ô tô điện]" : "Ô tô điện")) {
            newCustVehicleType = 0;
            strcpy(newCustBattery, "80");
        }
        if (GuiButton((Rectangle){ startX + 555, formY + 136, 125, 32 }, newCustVehicleType == 1 ? "[Xe máy điện]" : "Xe máy điện")) {
            newCustVehicleType = 1;
            strcpy(newCustBattery, "3.5");
        }

        if (GuiButton((Rectangle){ startX + contentW - 270, formY + 136, 150, 36 }, "Xác Nhận Tạo")) {
            if (strlen(newCustUsername) == 0 || strlen(newCustPassword) == 0 || strlen(newCustName) == 0) {
                customerStatusMsg = "Vui lòng nhập ít nhất Tên đăng nhập, Mật khẩu và Họ Tên!";
            } else if (um.usernameExists(newCustUsername)) {
                customerStatusMsg = "Tên đăng nhập này đã tồn tại trong hệ thống!";
            } else {
                string nextId = um.generateNextCustomerId();
                float bat = (float)atof(newCustBattery);
                if (bat <= 0) bat = (newCustVehicleType == 1) ? 3.5f : 75.0f;
                float bal = (float)atof(newCustBalance);
                if (bal < 0) bal = 0.0f;

                Customer c(nextId, newCustUsername, newCustPassword, newCustName,
                           newCustPhone, newCustPlate, newCustCarModel, bat, bal, 30.0f,
                           (VehicleType)newCustVehicleType);
                um.addCustomer(c);
                autoSave();
                customerStatusMsg = "Tạo tài khoản " + string(newCustUsername) + " (Mã: " + nextId + ") thành công!";
                showAddCustomerForm = false;
                memset(newCustUsername, 0, sizeof(newCustUsername));
                memset(newCustPassword, 0, sizeof(newCustPassword));
                memset(newCustName, 0, sizeof(newCustName));
            }
        }
        if (GuiButton((Rectangle){ startX + contentW - 110, formY + 136, 95, 36 }, "Hủy")) {
            showAddCustomerForm = false;
        }
    }

    // FORM SỬA THÔNG TIN KHÁCH HÀNG (Admin CRUD)
    if (showEditCustomerForm) {
        float formY = 130.0f;
        float formH = 190.0f;
        DrawRectangleRounded((Rectangle){ startX, formY, contentW, formH }, 0.05f, 4, (Color){ 224, 242, 254, 255 });
        DrawRectangleRoundedLines((Rectangle){ startX, formY, contentW, formH }, 0.05f, 4, (Color){ 2, 132, 199, 255 });
        DrawTextUI(TextFormat("CHỈNH SỬA THÔNG TIN KHÁCH HÀNG: %s", editCustId.c_str()), startX + 20, formY + 12, 17, (Color){ 3, 105, 161, 255 });

        Rectangle bName = { startX + 100, formY + 42, 210, 32 };
        Rectangle bPhone = { startX + 390, formY + 42, 150, 32 };
        Rectangle bPass = { startX + 665, formY + 42, 160, 32 };
        Rectangle bPlate = { startX + 100, formY + 89, 150, 32 };
        Rectangle bCar = { startX + 345, formY + 89, 160, 32 };
        Rectangle bBat = { startX + 610, formY + 89, 85, 32 };
        Rectangle bPct = { startX + 795, formY + 89, 80, 32 };

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 m = GetMousePosition();
            if (CheckCollisionPointRec(m, bName)) activeEditCustField = 1;
            else if (CheckCollisionPointRec(m, bPhone)) activeEditCustField = 2;
            else if (CheckCollisionPointRec(m, bPass)) activeEditCustField = 3;
            else if (CheckCollisionPointRec(m, bPlate)) activeEditCustField = 4;
            else if (CheckCollisionPointRec(m, bCar)) activeEditCustField = 5;
            else if (CheckCollisionPointRec(m, bBat)) activeEditCustField = 6;
            else if (CheckCollisionPointRec(m, bPct)) activeEditCustField = 7;
        }

        DrawTextUI("Họ Tên:", startX + 20, formY + 48, 15, DARKGRAY);
        GuiTextBox(bName, editCustName, 64, activeEditCustField == 1);

        DrawTextUI("SĐT:", startX + 330, formY + 48, 15, DARKGRAY);
        GuiTextBox(bPhone, editCustPhone, 32, activeEditCustField == 2);

        DrawTextUI("Mật khẩu mới:", startX + 555, formY + 48, 15, DARKGRAY);
        GuiTextBox(bPass, editCustPassword, 64, activeEditCustField == 3);

        DrawTextUI("Biển số:", startX + 20, formY + 95, 15, DARKGRAY);
        GuiTextBox(bPlate, editCustPlate, 32, activeEditCustField == 4);

        DrawTextUI("Dòng xe:", startX + 270, formY + 95, 15, DARKGRAY);
        GuiTextBox(bCar, editCustCarModel, 32, activeEditCustField == 5);

        DrawTextUI("Pin (kWh):", startX + 525, formY + 95, 15, DARKGRAY);
        GuiTextBox(bBat, editCustBattery, 32, activeEditCustField == 6);

        DrawTextUI("% Pin:", startX + 725, formY + 95, 15, DARKGRAY);
        GuiTextBox(bPct, editCustBatPct, 32, activeEditCustField == 7);

        DrawTextUI("Loại phương tiện:", startX + 20, formY + 142, 15, DARKGRAY);
        if (GuiButton((Rectangle){ startX + 160, formY + 136, 120, 32 }, editCustVehicleType == 0 ? "[Ô tô điện]" : "Ô tô điện")) {
            editCustVehicleType = 0;
        }
        if (GuiButton((Rectangle){ startX + 290, formY + 136, 130, 32 }, editCustVehicleType == 1 ? "[Xe máy điện]" : "Xe máy điện")) {
            editCustVehicleType = 1;
        }

        if (GuiButton((Rectangle){ startX + contentW - 270, formY + 136, 150, 36 }, "Lưu Thay Đổi")) {
            float cap = (float)atof(editCustBattery);
            if (cap <= 0.0f) cap = (editCustVehicleType == 1) ? 3.5f : 75.0f;
            float pct = (float)atof(editCustBatPct);
            if (pct < 0.0f) pct = 0.0f;
            if (pct > 100.0f) pct = 100.0f;

            if (um.updateCustomer(editCustId, editCustName, editCustPhone, editCustPlate, editCustCarModel, cap, pct, editCustPassword, editCustVehicleType)) {
                autoSave();
                customerStatusMsg = "Cập nhật thông tin khách hàng " + editCustId + " thành công!";
                showEditCustomerForm = false;
            }
        }
        if (GuiButton((Rectangle){ startX + contentW - 110, formY + 136, 95, 36 }, "Hủy")) {
            showEditCustomerForm = false;
        }
    }

    // DANH SÁCH BẢNG KHÁCH HÀNG TOÀN MÀN HÌNH (CÓ CUỘN CHUỘT)
    float tableStartY = (showAddCustomerForm || showEditCustomerForm) ? 335.0f : 130.0f;
    float tableH = (float)GetScreenHeight() - tableStartY - 30.0f;

    DrawRectangle((int)startX, (int)tableStartY, (int)contentW, (int)tableH, WHITE);
    DrawRectangleLines((int)startX, (int)tableStartY, (int)contentW, (int)tableH, (Color){ 203, 213, 225, 255 });

    DrawRectangle((int)startX, (int)tableStartY, (int)contentW, 40, (Color){ 241, 245, 249, 255 });
    DrawTextUI("Mã KH", startX + 15, tableStartY + 10, 16, (Color){ 71, 85, 105, 255 });
    DrawTextUI("Họ Tên", startX + contentW * 0.08f, tableStartY + 10, 16, (Color){ 71, 85, 105, 255 });
    DrawTextUI("SĐT", startX + contentW * 0.23f, tableStartY + 10, 16, (Color){ 71, 85, 105, 255 });
    DrawTextUI("Biển Số", startX + contentW * 0.34f, tableStartY + 10, 16, (Color){ 71, 85, 105, 255 });
    DrawTextUI("Phương Tiện & Pin", startX + contentW * 0.44f, tableStartY + 10, 16, (Color){ 71, 85, 105, 255 });
    DrawTextUI("Số Dư Ví", startX + contentW * 0.67f, tableStartY + 10, 16, (Color){ 22, 163, 74, 255 });
    DrawTextUI("Thao Tác", startX + contentW - 260, tableStartY + 10, 16, (Color){ 71, 85, 105, 255 });

    string kw = toLower(customerSearch);
    int matchedCount = 0;
    for (auto& c : um.getCustomers()) {
        if (!kw.empty()) {
            if (toLower(c.getName()).find(kw) == string::npos &&
                toLower(c.getPhone()).find(kw) == string::npos &&
                toLower(c.getLicensePlate()).find(kw) == string::npos) {
                continue;
            }
        }
        matchedCount++;
    }

    Rectangle viewArea = { startX, tableStartY + 40.0f, contentW, tableH - 40.0f };
    DrawVerticalScrollbar(viewArea, matchedCount * 38.0f + 16.0f, scrollAdminCustomers);

    BeginScissorMode((int)viewArea.x, (int)viewArea.y, (int)viewArea.width - 10, (int)viewArea.height);
    float rowY = viewArea.y + 10.0f - scrollAdminCustomers;
    for (auto& c : um.getCustomers()) {
        if (!kw.empty()) {
            if (toLower(c.getName()).find(kw) == string::npos &&
                toLower(c.getPhone()).find(kw) == string::npos &&
                toLower(c.getLicensePlate()).find(kw) == string::npos) {
                continue;
            }
        }

        DrawTextUI(c.getId(), startX + 15, rowY, 16, (Color){ 15, 23, 42, 255 });
        DrawTextUI(c.getName(), startX + contentW * 0.08f, rowY, 16, (Color){ 15, 23, 42, 255 });
        DrawTextUI(c.getPhone(), startX + contentW * 0.23f, rowY, 16, (Color){ 100, 116, 139, 255 });
        DrawTextUI(c.getLicensePlate(), startX + contentW * 0.34f, rowY, 16, (Color){ 15, 23, 42, 255 });
        DrawTextUI(TextFormat("[%s] %s (%.1fkWh - %.0f%%)",
                   c.getVehicleTypeName().c_str(), c.getCarModel().c_str(),
                   c.getBatteryCapacity(), c.getBatteryPercent()),
                   startX + contentW * 0.44f, rowY, 15, (Color){ 71, 85, 105, 255 });
        DrawTextUI(formatMoney(c.getBalance()), startX + contentW * 0.67f, rowY, 16, (Color){ 22, 163, 74, 255 });

        if (GuiButton((Rectangle){ startX + contentW - 265, rowY - 4, 95, 28 }, "+ Nạp Tiền")) {
            showTopupModal = true;
            topupTargetCustomerId = c.getId();
            adminTopupMsg = "";
            strcpy(adminTopupAmount, "100000");
        }

        if (GuiButton((Rectangle){ startX + contentW - 162, rowY - 4, 68, 28 }, "Sửa")) {
            editCustId = c.getId();
            strncpy(editCustName, c.getName().c_str(), sizeof(editCustName) - 1);
            strncpy(editCustPhone, c.getPhone().c_str(), sizeof(editCustPhone) - 1);
            strncpy(editCustPlate, c.getLicensePlate().c_str(), sizeof(editCustPlate) - 1);
            strncpy(editCustCarModel, c.getCarModel().c_str(), sizeof(editCustCarModel) - 1);
            snprintf(editCustBattery, sizeof(editCustBattery), "%.1f", c.getBatteryCapacity());
            snprintf(editCustBatPct, sizeof(editCustBatPct), "%.0f", c.getBatteryPercent());
            editCustVehicleType = (int)c.getVehicleType();
            memset(editCustPassword, 0, sizeof(editCustPassword));
            showEditCustomerForm = true;
            showAddCustomerForm = false;
            customerStatusMsg = "";
        }

        if (GuiButton((Rectangle){ startX + contentW - 86, rowY - 4, 65, 28 }, "Xóa")) {
            if (sem.getActiveSession(c.getId()) != nullptr) {
                customerStatusMsg = "Không thể xóa khách hàng đang có phiên sạc hoạt động!";
            } else {
                string delId = c.getId();
                if (um.deleteCustomer(delId)) {
                    autoSave();
                    customerStatusMsg = "Đã xóa khách hàng " + delId + " thành công!";
                    break;
                }
            }
        }

        rowY += 38.0f;
    }
    EndScissorMode();
}

// =====================================================================
// MODAL HOP THOAI NAP TIEN CHO KHACH HANG (CAN GIUA TOAN MAN HINH)
// =====================================================================

void AppUI::DrawAdminTopupModal() {
    float screenW = (float)GetScreenWidth();
    float screenH = (float)GetScreenHeight();

    DrawRectangle(0, 0, (int)screenW, (int)screenH, (Color){ 0, 0, 0, 160 });

    Customer* c = um.getCustomerById(topupTargetCustomerId);
    if (!c) {
        showTopupModal = false;
        return;
    }

    float modalW = 540.0f;
    float modalH = 410.0f;
    float modalX = (screenW - modalW) / 2.0f;
    float modalY = (screenH - modalH) / 2.0f;

    DrawRectangleRounded((Rectangle){ modalX, modalY, modalW, modalH }, 0.05f, 4, WHITE);
    DrawRectangleRoundedLines((Rectangle){ modalX, modalY, modalW, modalH }, 0.05f, 4, (Color){ 203, 213, 225, 255 });

    DrawRectangleRounded((Rectangle){ modalX, modalY, modalW, 60 }, 0.05f, 4, (Color){ 30, 58, 138, 255 });
    DrawRectangleRounded((Rectangle){ modalX + 20, modalY, modalW - 40, 4 }, 0.5f, 4, (Color){ 234, 179, 8, 255 });

    float tW = 270.0f;
    if (uiFont.texture.id != 0) tW = MeasureTextEx(uiFont, "NẠP TIỀN CHO KHÁCH HÀNG", 22, 1.0f).x;
    DrawTextUI("NẠP TIỀN CHO KHÁCH HÀNG", modalX + (modalW - tW) / 2.0f, modalY + 18, 22, WHITE);

    DrawTextUI(TextFormat("Khách hàng: %s  (Mã: %s)", c->getName().c_str(), c->getId().c_str()), modalX + 35, modalY + 80, 17, (Color){ 15, 23, 42, 255 });
    DrawTextUI(TextFormat("Số dư hiện tại: %s", formatMoney(c->getBalance()).c_str()), modalX + 35, modalY + 115, 18, (Color){ 22, 163, 74, 255 });

    DrawTextUI("Chọn nhanh mệnh giá:", modalX + 35, modalY + 155, 15, DARKGRAY);
    if (GuiButton((Rectangle){ modalX + 35, modalY + 180, 105, 38 }, "+ 50,000 đ")) {
        um.topupCustomerBalance(c->getId(), 50000.0f);
        autoSave();
        adminTopupMsg = "Nạp thành công 50,000 VNĐ!";
    }
    if (GuiButton((Rectangle){ modalX + 150, modalY + 180, 105, 38 }, "+ 100,000 đ")) {
        um.topupCustomerBalance(c->getId(), 100000.0f);
        autoSave();
        adminTopupMsg = "Nạp thành công 100,000 VNĐ!";
    }
    if (GuiButton((Rectangle){ modalX + 265, modalY + 180, 105, 38 }, "+ 200,000 đ")) {
        um.topupCustomerBalance(c->getId(), 200000.0f);
        autoSave();
        adminTopupMsg = "Nạp thành công 200,000 VNĐ!";
    }
    if (GuiButton((Rectangle){ modalX + 380, modalY + 180, 115, 38 }, "+ 500,000 đ")) {
        um.topupCustomerBalance(c->getId(), 500000.0f);
        autoSave();
        adminTopupMsg = "Nạp thành công 500,000 VNĐ!";
    }

    Rectangle topupBox = { modalX + 35, modalY + 260, 280, 38 };
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        Vector2 m = GetMousePosition();
        activeAdminTopup = CheckCollisionPointRec(m, topupBox);
    }

    DrawTextUI("Hoặc nhập số tiền tùy ý (VNĐ):", modalX + 35, modalY + 235, 15, DARKGRAY);
    GuiTextBox(topupBox, adminTopupAmount, 32, activeAdminTopup);

    if (GuiButton((Rectangle){ modalX + 330, modalY + 260, 165, 38 }, "Xác Nhận Nạp")) {
        float val = (float)atof(adminTopupAmount);
        if (val > 0) {
            um.topupCustomerBalance(c->getId(), val);
            autoSave();
            adminTopupMsg = "Nạp thành công " + formatMoney(val) + "!";
        } else {
            adminTopupMsg = "Vui lòng nhập số tiền hợp lệ!";
        }
    }

    if (!adminTopupMsg.empty()) {
        DrawTextUI(adminTopupMsg, modalX + 35, modalY + 315, 16, (adminTopupMsg.find("thành công") != string::npos) ? GREEN : RED);
    }

    if (GuiButton((Rectangle){ modalX + 180, modalY + 348, 180, 42 }, "Hoàn Tất / Đóng")) {
        showTopupModal = false;
        adminTopupMsg = "";
    }
}

// =====================================================================
// 5. ADMIN: LICH SU HOA DON TOAN HE THONG (TIM KIEM/LOC, SAP XEP & CUON CHUOT)
// =====================================================================

void AppUI::DrawAdminInvoices() {
    DrawAdminSidebar();

    float startX = 265.0f;
    float contentW = (float)GetScreenWidth() - startX - 30.0f;

    DrawTextUI("LỊCH SỬ HÓA ĐƠN TOÀN HỆ THỐNG", startX, 25, 28, (Color){ 15, 23, 42, 255 });

    Rectangle invSearchBox = { startX + 275, 65, 240, 36 };
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        Vector2 m = GetMousePosition();
        activeInvoiceSearch = CheckCollisionPointRec(m, invSearchBox);
    }
    DrawTextUI("Lọc Khách hàng / Trạm / Mã HĐ:", startX, 72, 16, DARKGRAY);
    GuiTextBox(invSearchBox, invoiceSearch, 128, activeInvoiceSearch);
    if (GuiButton((Rectangle){ startX + 522, 65, 82, 36 }, "Xóa Lọc")) {
        memset(invoiceSearch, 0, sizeof(invoiceSearch));
    }

    // Các nút sắp xếp hóa đơn sử dụng MyVector::sort và toán tử nạp chồng operator< / operator>
    if (GuiButton((Rectangle){ startX + 612, 65, 95, 36 }, "Tiền Tăng")) {
        sem.sortInvoicesByAmount(true);
    }
    if (GuiButton((Rectangle){ startX + 712, 65, 95, 36 }, "Tiền Giảm")) {
        sem.sortInvoicesByAmount(false);
    }
    if (GuiButton((Rectangle){ startX + 812, 65, 95, 36 }, "Mới Nhất")) {
        sem.sortInvoicesByDate(false);
    }
    if (GuiButton((Rectangle){ startX + 912, 65, 90, 36 }, "Cũ Nhất")) {
        sem.sortInvoicesByDate(true);
    }

    float tableY = 115.0f;
    float tableH = (float)GetScreenHeight() - tableY - 25.0f;

    DrawRectangle((int)startX, (int)tableY, (int)contentW, (int)tableH, WHITE);
    DrawRectangleLines((int)startX, (int)tableY, (int)contentW, (int)tableH, (Color){ 203, 213, 225, 255 });

    DrawRectangle((int)startX, (int)tableY, (int)contentW, 40, (Color){ 241, 245, 249, 255 });
    DrawTextUI("Mã Hóa Đơn", startX + 15, tableY + 10, 16, (Color){ 71, 85, 105, 255 });
    DrawTextUI("Khách Hàng", startX + contentW * 0.18f, tableY + 10, 16, (Color){ 71, 85, 105, 255 });
    DrawTextUI("Trạm Sạc / Tủ Đổi Pin", startX + contentW * 0.38f, tableY + 10, 16, (Color){ 71, 85, 105, 255 });
    DrawTextUI("Điện Năng", startX + contentW * 0.58f, tableY + 10, 16, (Color){ 71, 85, 105, 255 });
    DrawTextUI("Tổng Tiền (VNĐ)", startX + contentW * 0.70f, tableY + 10, 16, (Color){ 71, 85, 105, 255 });
    DrawTextUI("Thời Gian Lập", startX + contentW * 0.85f, tableY + 10, 16, (Color){ 71, 85, 105, 255 });

    string kw = toLower(invoiceSearch);
    auto& invs = sem.getInvoices();

    int matchedCount = 0;
    for (int i = 0; i < (int)invs.size(); ++i) {
        auto& inv = invs[i];
        Customer* cust = um.getCustomerById(inv.getCustomerId());
        string custDisplay = cust ? (inv.getCustomerId() + " - " + cust->getName()) : inv.getCustomerId();

        ChargingSession* ses = sem.getSessionById(inv.getSessionId());
        string stId = ses ? ses->getStationId() : "";
        ChargingStation* st = (!stId.empty()) ? sm.getStationById(stId) : nullptr;
        SwapStation* sw = (!stId.empty() && !st) ? sm.getSwapStationById(stId) : nullptr;
        string stName = st ? st->getName() : (sw ? sw->getName() : "");
        string stDisplay = !stName.empty() ? (stId + " - " + stName) : stId;

        if (!kw.empty()) {
            if (toLower(inv.getInvoiceId()).find(kw) == string::npos &&
                toLower(custDisplay).find(kw) == string::npos &&
                toLower(stDisplay).find(kw) == string::npos) {
                continue;
            }
        }
        matchedCount++;
    }

    Rectangle viewArea = { startX, tableY + 40.0f, contentW, tableH - 40.0f };
    DrawVerticalScrollbar(viewArea, matchedCount * 36.0f + 20.0f, scrollAdminInvoices);

    BeginScissorMode((int)viewArea.x, (int)viewArea.y, (int)viewArea.width - 10, (int)viewArea.height);
    if (matchedCount == 0) {
        DrawTextUI("Không tìm thấy hóa đơn nào phù hợp trong hệ thống.", startX + contentW * 0.28f, viewArea.y + viewArea.height * 0.40f, 18, (Color){ 148, 163, 184, 255 });
    } else {
        float y = viewArea.y + 12.0f - scrollAdminInvoices;
        for (int i = 0; i < (int)invs.size(); ++i) {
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
                if (toLower(inv.getInvoiceId()).find(kw) == string::npos &&
                    toLower(custDisplay).find(kw) == string::npos &&
                    toLower(stDisplay).find(kw) == string::npos) {
                    continue;
                }
            }

            DrawTextUI(inv.getInvoiceId(), startX + 15, y, 15, (Color){ 15, 23, 42, 255 });
            DrawTextUI(custDisplay, startX + contentW * 0.18f, y, 15, (Color){ 15, 23, 42, 255 });
            DrawTextUI(stDisplay, startX + contentW * 0.38f, y, 15, (Color){ 71, 85, 105, 255 });
            DrawTextUI(TextFormat("%.2f kWh", kwh), startX + contentW * 0.58f, y, 15, (Color){ 126, 34, 206, 255 });
            DrawTextUI(formatMoney(inv.getTotalAmount()), startX + contentW * 0.70f, y, 15, (Color){ 22, 163, 74, 255 });
            DrawTextUI(formatTime(inv.getDate()), startX + contentW * 0.85f, y, 15, (Color){ 100, 116, 139, 255 });

            y += 36.0f;
        }
    }
    EndScissorMode();
}

// =====================================================================
// 6. GIAO DIEN MENU KHACH HANG (TRAM SAC & TU DOI PIN XE MAY)
// =====================================================================

void AppUI::DrawCustomerMenu() {
    Customer* c = (Customer*)um.getLoggedInUser();
    if (!c) return;

    float screenW = (float)GetScreenWidth();
    float screenH = (float)GetScreenHeight();

    DrawRectangle(0, 0, (int)screenW, 80, (Color){ 30, 58, 138, 255 });
    DrawRectangle(0, 77, (int)screenW, 3, (Color){ 234, 179, 8, 255 });

    DrawTextUI("EVC CHARGING", 30, 26, 26, (Color){ 56, 189, 248, 255 });

    DrawTextUI(TextFormat("%s  |  [%s] %s (%s)  |  Pin: %.0f%% (%.1f kWh)",
               c->getName().c_str(), c->getVehicleTypeName().c_str(), c->getCarModel().c_str(),
               c->getLicensePlate().c_str(), c->getBatteryPercent(), c->getBatteryCapacity()),
               225, 28, 16, WHITE);

    float balBoxW = 240.0f;
    float balBoxX = screenW - balBoxW - 140.0f;
    DrawRectangleRounded((Rectangle){ balBoxX, 18, balBoxW, 44 }, 0.2f, 4, (Color){ 22, 101, 52, 255 });
    DrawTextUI(TextFormat("Số dư: %s", formatMoney(c->getBalance()).c_str()), balBoxX + 15, 28, 17, (Color){ 187, 247, 208, 255 });

    float logoutBtnW = 110.0f;
    float logoutBtnX = screenW - logoutBtnW - 20.0f;
    if (GuiButton((Rectangle){ logoutBtnX, 18, logoutBtnW, 44 }, "Đăng Xuất")) {
        um.logout();
        currentState = STATE_LOGIN;
        memset(loginUsername, 0, sizeof(loginUsername));
        memset(loginPassword, 0, sizeof(loginPassword));
        loginUsernameActive = false;
        loginPasswordActive = false;
        autoSave();
        return;
    }

    DrawRectangle(0, 80, (int)screenW, 50, (Color){ 241, 245, 249, 255 });
    if (GuiButton((Rectangle){ 30, 86, 280, 38 }, customerTab == 0 ? "[ TRẠM SẠC & TỦ ĐỔI PIN ]" : "Trạm Sạc & Tủ Đổi Pin")) {
        customerTab = 0;
        customerErrorMsg = "";
        customerSuccessMsg = "";
    }
    if (GuiButton((Rectangle){ 325, 86, 260, 38 }, customerTab == 1 ? "[ LỊCH SỬ HÓA ĐƠN ]" : "Lịch Sử Hóa Đơn")) {
        customerTab = 1;
        customerErrorMsg = "";
        customerSuccessMsg = "";
    }
    if (GuiButton((Rectangle){ 600, 86, 280, 38 }, customerTab == 2 ? "[ TÀI KHOẢN & XE CỦA TÔI ]" : "Tài Khoản & Xe Của Tôi")) {
        customerTab = 2;
        customerErrorMsg = "";
        customerSuccessMsg = "";
        loadCustomerProfileFields(c);
    }

    if (!customerErrorMsg.empty()) {
        DrawRectangle(30, 138, (int)screenW - 60, 34, (Color){ 254, 226, 226, 255 });
        DrawTextUI(customerErrorMsg, 45, 145, 16, RED);
    } else if (!customerSuccessMsg.empty()) {
        DrawRectangle(30, 138, (int)screenW - 60, 34, (Color){ 220, 252, 231, 255 });
        DrawTextUI(customerSuccessMsg, 45, 145, 16, (Color){ 21, 128, 61, 255 });
    }

    // -------------------------------------------------------------
    // TAB 0: TRA CỨU TRẠM SẠC ĐIỆN & TỦ ĐỔI PIN XE MÁY (CÓ CUỘN CHUỘT)
    // -------------------------------------------------------------
    if (customerTab == 0) {
        float topY = (customerErrorMsg.empty() && customerSuccessMsg.empty()) ? 148.0f : 182.0f;
        float fullBoxW = screenW - 60.0f;

        float listStartY = topY;
        float listH = screenH - listStartY - 20.0f;
        Rectangle viewArea = { 30.0f, listStartY, fullBoxW, listH };

        float totalContentH = 40.0f;
        for (auto& st : sm.getStations()) {
            totalContentH += 48.0f;
            if (st.getPorts().empty()) totalContentH += 32.0f;
            else totalContentH += (float)st.getPorts().size() * 48.0f;
            totalContentH += 12.0f;
        }
        totalContentH += 45.0f + (float)sm.getSwapStations().size() * 52.0f + 20.0f;

        DrawVerticalScrollbar(viewArea, totalContentH, scrollCustomerStations);
        float boxW = fullBoxW - 14.0f;

        BeginScissorMode((int)viewArea.x, (int)viewArea.y, (int)viewArea.width, (int)viewArea.height);
        float y = listStartY - scrollCustomerStations;

        DrawTextUI("I. HỆ THỐNG TRẠM SẠC ĐIỆN (PHỤC VỤ Ô TÔ ĐIỆN & XE MÁY ĐIỆN):", 30, y, 18, (Color){ 30, 58, 138, 255 });
        y += 30.0f;

        for (auto& st : sm.getStations()) {
            DrawRectangleRounded((Rectangle){ 30, y, boxW, 42 }, 0.05f, 4, (Color){ 226, 232, 240, 255 });
            DrawRectangleRoundedLines((Rectangle){ 30, y, boxW, 42 }, 0.05f, 4, (Color){ 203, 213, 225, 255 });

            float stKWh = sem.getStationTotalKWh(st.getStationId());
            DrawTextUI(TextFormat("Trạm: %s  –  Địa chỉ: %s", st.getName().c_str(), st.getAddress().c_str()), 45, y + 10, 17, (Color){ 15, 23, 42, 255 });
            DrawTextUI(TextFormat("Đồng hồ điện: %.2f kWh", stKWh), 30.0f + boxW - 230.0f, y + 11, 15, (Color){ 126, 34, 206, 255 });
            y += 48.0f;

            if (st.getPorts().empty()) {
                DrawTextUI("  (Trạm hiện chưa có cổng sạc nào)", 55, y + 5, 15, DARKGRAY);
                y += 32.0f;
            } else {
                for (auto& p : st.getPorts()) {
                    float portBoxW = boxW - 20.0f;
                    DrawRectangleRounded((Rectangle){ 50, y, portBoxW, 42 }, 0.05f, 4, WHITE);
                    DrawRectangleRoundedLines((Rectangle){ 50, y, portBoxW, 42 }, 0.05f, 4, (Color){ 241, 245, 249, 255 });

                    string typeStr = (p.getType() == AC_STANDARD) ? "AC Standard" : ((p.getType() == DC_FAST) ? "DC Fast" : "DC Supercharge");
                    string stStr = (p.getStatus() == AVAILABLE) ? "TRỐNG (Khả dụng)" : ((p.getStatus() == OCCUPIED) ? "ĐANG SẠC" : "BẢO TRÌ (Maintenance)");
                    Color stColor = (p.getStatus() == AVAILABLE) ? (Color){ 22, 163, 74, 255 } : ((p.getStatus() == OCCUPIED) ? (Color){ 217, 119, 6, 255 } : (Color){ 220, 38, 38, 255 });

                    DrawTextUI(TextFormat("Trụ %s: %s (%.0f kW)  –  Đơn giá: %.0f đ/kWh", p.getPortId().c_str(), typeStr.c_str(), p.getPowerKW(), p.getPricePerKWh()), 65, y + 11, 16, (Color){ 15, 23, 42, 255 });
                    DrawTextUI(stStr, 50.0f + portBoxW * 0.55f, y + 11, 16, stColor);

                    if (p.getStatus() == AVAILABLE) {
                        float chargeBtnW = 180.0f;
                        if (GuiButton((Rectangle){ 50.0f + portBoxW - chargeBtnW - 15.0f, y + 5, chargeBtnW, 32 }, "BẮT ĐẦU SẠC")) {
                            if (c->getBatteryPercent() >= 99.9f) {
                                customerErrorMsg = "Pin xe của bạn đã đầy 100%! Bạn có thể điều chỉnh % pin hiện tại trong mục 'Tài Khoản & Xe Của Tôi'.";
                            } else if (c->getBalance() < 10000.0f) {
                                customerErrorMsg = "Số dư tài khoản không đủ (Tối thiểu 10.000 VNĐ để bắt đầu sạc)! Vui lòng liên hệ Quản trị viên để nạp tiền.";
                            } else {
                                if (sem.startSession(c->getId(), st.getStationId(), p.getPortId(), sm, um)) {
                                    customerErrorMsg = "";
                                    customerSuccessMsg = "";
                                    autoSave();
                                    EndScissorMode();
                                    currentState = STATE_CUSTOMER_CHARGING;
                                    return;
                                }
                            }
                        }
                    } else if (p.getStatus() == OCCUPIED) {
                        DrawTextUI("(Đang có xe sạc)", 50.0f + portBoxW - 190.0f, y + 11, 15, (Color){ 217, 119, 6, 255 });
                    } else {
                        DrawTextUI("(Tạm ngưng bảo trì)", 50.0f + portBoxW - 190.0f, y + 11, 15, (Color){ 220, 38, 38, 255 });
                    }

                    y += 48.0f;
                }
            }
            y += 12.0f;
        }

        y += 8.0f;
        DrawTextUI("II. HỆ THỐNG TỦ ĐỔI PIN NHANH (CHỈ DÀNH CHO XE MÁY ĐIỆN):", 30, y, 18, (Color){ 107, 33, 168, 255 });
        y += 30.0f;

        for (auto& sw : sm.getSwapStations()) {
            DrawRectangleRounded((Rectangle){ 30, y, boxW, 44 }, 0.05f, 4, (Color){ 243, 232, 255, 255 });
            DrawRectangleRoundedLines((Rectangle){ 30, y, boxW, 44 }, 0.05f, 4, (Color){ 216, 180, 254, 255 });

            DrawTextUI(TextFormat("Tủ đổi pin: %s  –  Địa chỉ: %s", sw.getName().c_str(), sw.getAddress().c_str()), 45, y + 11, 16, (Color){ 15, 23, 42, 255 });
            DrawTextUI(TextFormat("Pin đầy sẵn sàng: %d/%d  |  Phí đổi: %s/lần",
                       sw.getAvailableBatteries(), sw.getTotalSlots(), formatMoney(sw.getSwapFee()).c_str()),
                       30.0f + boxW * 0.48f, y + 12, 15, (Color){ 107, 33, 168, 255 });

            float swapBtnW = 180.0f;
            if (GuiButton((Rectangle){ 30.0f + boxW - swapBtnW - 15.0f, y + 6, swapBtnW, 32 }, "ĐỔI PIN NGAY")) {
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
                    EndScissorMode();
                    currentState = STATE_CUSTOMER_RECEIPT;
                    return;
                } else {
                    customerSuccessMsg = "";
                    customerErrorMsg = swapMsg;
                }
            }
            y += 52.0f;
        }

        EndScissorMode();
    }

    // -------------------------------------------------------------
    // TAB 1: LỊCH SỬ HÓA ĐƠN CỦA KHÁCH HÀNG (CÓ CUỘN CHUỘT)
    // -------------------------------------------------------------
    else if (customerTab == 1) {
        float tableW = screenW - 60.0f;
        float tableH = screenH - 190.0f;

        DrawRectangle(30, 150, (int)tableW, (int)tableH, WHITE);
        DrawRectangleLines(30, 150, (int)tableW, (int)tableH, (Color){ 203, 213, 225, 255 });

        DrawTextUI("LỊCH SỬ CÁC HÓA ĐƠN SẠC & ĐỔI PIN CỦA BẠN", 50, 168, 22, (Color){ 30, 41, 59, 255 });

        DrawRectangle(45, 210, (int)tableW - 30, 40, (Color){ 241, 245, 249, 255 });
        DrawTextUI("Mã Hóa Đơn", 65, 220, 16, (Color){ 71, 85, 105, 255 });
        DrawTextUI("Mã Phiên", 45.0f + tableW * 0.25f, 220, 16, (Color){ 71, 85, 105, 255 });
        DrawTextUI("Trạm & Điện Năng", 45.0f + tableW * 0.45f, 220, 16, (Color){ 71, 85, 105, 255 });
        DrawTextUI("Số Tiền Thanh Toán", 45.0f + tableW * 0.66f, 220, 16, (Color){ 71, 85, 105, 255 });
        DrawTextUI("Thời Gian Lập", 45.0f + tableW * 0.83f, 220, 16, (Color){ 71, 85, 105, 255 });

        auto myInvs = sem.getInvoicesByCustomer(c->getId());
        Rectangle viewArea = { 45.0f, 250.0f, tableW - 30.0f, tableH - 110.0f };
        DrawVerticalScrollbar(viewArea, (float)myInvs.size() * 38.0f + 20.0f, scrollCustomerInvoices);

        BeginScissorMode((int)viewArea.x, (int)viewArea.y, (int)viewArea.width - 10, (int)viewArea.height);
        if (myInvs.empty()) {
            DrawTextUI("Bạn chưa có hóa đơn nào trong hệ thống.", tableW * 0.35f, 350, 18, (Color){ 148, 163, 184, 255 });
        } else {
            float y = viewArea.y + 12.0f - scrollCustomerInvoices;
            for (int i = (int)myInvs.size() - 1; i >= 0; --i) {
                auto& inv = myInvs[i];
                ChargingSession* ses = sem.getSessionById(inv.getSessionId());
                string stInfo = ses ? TextFormat("%s - %s (%.2f kWh)", ses->getStationId().c_str(), ses->getPortId().c_str(), ses->getEnergyKWh()) : "--";

                DrawTextUI(inv.getInvoiceId(), 65, y, 16, (Color){ 15, 23, 42, 255 });
                DrawTextUI(inv.getSessionId(), 45.0f + tableW * 0.25f, y, 16, (Color){ 100, 116, 139, 255 });
                DrawTextUI(stInfo, 45.0f + tableW * 0.45f, y, 16, (Color){ 126, 34, 206, 255 });
                DrawTextUI(formatMoney(inv.getTotalAmount()), 45.0f + tableW * 0.66f, y, 16, (Color){ 22, 163, 74, 255 });
                DrawTextUI(formatTime(inv.getDate()), 45.0f + tableW * 0.83f, y, 16, (Color){ 100, 116, 139, 255 });
                y += 38.0f;
            }
        }
        EndScissorMode();
    }

    // -------------------------------------------------------------
    // TAB 2: KHÁCH HÀNG TỰ ĐỔI MẬT KHẨU & CẬP NHẬT THÔNG TIN XE
    // -------------------------------------------------------------
    else if (customerTab == 2) {
        float startY = (customerErrorMsg.empty() && customerSuccessMsg.empty()) ? 155.0f : 190.0f;
        float colW = (screenW - 90.0f) / 2.0f;
        float boxH = 430.0f;

        Rectangle card1 = { 30, startY, colW, boxH };
        DrawRectangleRounded(card1, 0.04f, 4, WHITE);
        DrawRectangleRoundedLines(card1, 0.04f, 4, (Color){ 203, 213, 225, 255 });
        DrawTextUI("CẬP NHẬT THÔNG TIN CÁ NHÂN & PHƯƠNG TIỆN", 55, startY + 20, 20, (Color){ 30, 58, 138, 255 });

        Rectangle bName = { 215, startY + 62, colW - 215, 35 };
        Rectangle bPhone = { 215, startY + 110, colW - 215, 35 };
        Rectangle bPlate = { 215, startY + 158, colW - 215, 35 };
        Rectangle bCar = { 215, startY + 206, colW - 215, 35 };
        Rectangle bBat = { 215, startY + 254, 110, 35 };
        Rectangle bPct = { 460, startY + 254, 100, 35 };

        float col2X = 60.0f + colW;
        Rectangle card2 = { col2X, startY, colW, boxH };
        DrawRectangleRounded(card2, 0.04f, 4, WHITE);
        DrawRectangleRoundedLines(card2, 0.04f, 4, (Color){ 203, 213, 225, 255 });
        DrawTextUI("ĐỔI MẬT KHẨU ĐĂNG NHẬP", col2X + 25, startY + 20, 20, (Color){ 30, 58, 138, 255 });

        Rectangle bOldPass = { col2X + 200, startY + 85, colW - 230, 38 };
        Rectangle bNewPass = { col2X + 200, startY + 145, colW - 230, 38 };

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 m = GetMousePosition();
            if (CheckCollisionPointRec(m, bName)) activeCustProfileField = 1;
            else if (CheckCollisionPointRec(m, bPhone)) activeCustProfileField = 2;
            else if (CheckCollisionPointRec(m, bPlate)) activeCustProfileField = 3;
            else if (CheckCollisionPointRec(m, bCar)) activeCustProfileField = 4;
            else if (CheckCollisionPointRec(m, bBat)) activeCustProfileField = 5;
            else if (CheckCollisionPointRec(m, bPct)) activeCustProfileField = 6;
            else if (CheckCollisionPointRec(m, bOldPass)) activeCustProfileField = 7;
            else if (CheckCollisionPointRec(m, bNewPass)) activeCustProfileField = 8;
        }

        DrawTextUI("Họ và tên:", 55, startY + 70, 16, DARKGRAY);
        GuiTextBox(bName, custProfileName, 64, activeCustProfileField == 1);

        DrawTextUI("Số điện thoại:", 55, startY + 118, 16, DARKGRAY);
        GuiTextBox(bPhone, custProfilePhone, 32, activeCustProfileField == 2);

        DrawTextUI("Biển số xe:", 55, startY + 166, 16, DARKGRAY);
        GuiTextBox(bPlate, custProfilePlate, 32, activeCustProfileField == 3);

        DrawTextUI("Dòng xe điện:", 55, startY + 214, 16, DARKGRAY);
        GuiTextBox(bCar, custProfileCarModel, 32, activeCustProfileField == 4);

        DrawTextUI("Dung lượng Pin (kWh):", 55, startY + 262, 16, DARKGRAY);
        GuiTextBox(bBat, custProfileBattery, 32, activeCustProfileField == 5);

        DrawTextUI("% Pin hiện tại:", 345, startY + 262, 16, DARKGRAY);
        GuiTextBox(bPct, custProfileBatPct, 32, activeCustProfileField == 6);

        DrawTextUI("Loại phương tiện:", 55, startY + 312, 16, DARKGRAY);
        if (GuiButton((Rectangle){ 215, startY + 304, 155, 34 }, custProfileVehicleType == 0 ? "[Ô tô điện]" : "Ô tô điện")) {
            custProfileVehicleType = 0;
        }
        if (GuiButton((Rectangle){ 380, startY + 304, 165, 34 }, custProfileVehicleType == 1 ? "[Xe máy điện]" : "Xe máy điện")) {
            custProfileVehicleType = 1;
        }

        if (GuiButton((Rectangle){ 215, startY + 358, 240, 44 }, "LƯU THÔNG TIN XE")) {
            float cap = (float)atof(custProfileBattery);
            if (cap <= 0.0f) cap = c->getBatteryCapacity();
            float pct = (float)atof(custProfileBatPct);
            if (pct < 0.0f) pct = 0.0f;
            if (pct > 100.0f) pct = 100.0f;

            um.updateCustomer(c->getId(), custProfileName, custProfilePhone,
                              custProfilePlate, custProfileCarModel, cap, pct, "", custProfileVehicleType);
            autoSave();
            customerErrorMsg = "";
            customerSuccessMsg = "Đã cập nhật thông tin phương tiện (" + c->getVehicleTypeName() + ") và tài khoản thành công!";
        }

        DrawTextUI("Mật khẩu hiện tại:", col2X + 25, startY + 93, 16, DARKGRAY);
        GuiTextBox(bOldPass, custOldPassword, 64, activeCustProfileField == 7);

        DrawTextUI("Mật khẩu mới:", col2X + 25, startY + 153, 16, DARKGRAY);
        GuiTextBox(bNewPass, custNewPassword, 64, activeCustProfileField == 8);

        if (GuiButton((Rectangle){ col2X + 200, startY + 215, 220, 42 }, "XÁC NHẬN ĐỔI MẬT KHẨU")) {
            if (!c->checkPassword(custOldPassword)) {
                customerSuccessMsg = "";
                customerErrorMsg = "Mật khẩu hiện tại không chính xác!";
            } else if (strlen(custNewPassword) == 0) {
                customerSuccessMsg = "";
                customerErrorMsg = "Mật khẩu mới không được để trống!";
            } else {
                c->setPassword(custNewPassword);
                autoSave();
                memset(custOldPassword, 0, sizeof(custOldPassword));
                memset(custNewPassword, 0, sizeof(custNewPassword));
                customerErrorMsg = "";
                customerSuccessMsg = "Đổi mật khẩu thành công!";
            }
        }
    }
}

// =====================================================================
// 7. MAN HINH DANG SAC TRUC TIEP (CAN GIUA TOAN MAN HINH)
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
            currentState = STATE_CUSTOMER_RECEIPT;
            return;
        }
    }

    float screenW = (float)GetScreenWidth();
    float screenH = (float)GetScreenHeight();

    DrawRectangle(0, 0, (int)screenW, (int)screenH, (Color){ 15, 23, 42, 255 });

    DrawTextUICentered("XE CỦA BẠN ĐANG ĐƯỢC SẠC ĐIỆN", 40, 32, (Color){ 56, 189, 248, 255 });
    DrawTextUICentered(TextFormat("Trạm: %s  |  Địa chỉ: %s  |  Cổng sạc: %s (%.0f kW)", stName.c_str(), stAddr.c_str(), ses->getPortId().c_str(), pwr), 85, 17, (Color){ 203, 213, 225, 255 });

    float boxW = 820.0f;
    float boxH = 560.0f;
    float boxX = (screenW - boxW) / 2.0f;
    float boxY = (screenH - boxH) / 2.0f + 25.0f;

    DrawRectangleRounded((Rectangle){ boxX, boxY, boxW, boxH }, 0.05f, 4, (Color){ 30, 41, 59, 255 });

    float barW = boxW - 120.0f;
    float barH = 48.0f;
    float barX = boxX + 60.0f;
    float barY = boxY + 35.0f;

    Rectangle barRect = { barX, barY, barW, barH };
    DrawRectangleRounded(barRect, 0.2f, 4, (Color){ 15, 23, 42, 255 });
    float fillW = (barW - 4.0f) * (currentBatPct / 100.0f);
    if (fillW > 0.0f) {
        DrawRectangleRounded((Rectangle){ barX + 2.0f, barY + 2.0f, fillW, barH - 4.0f }, 0.2f, 4, (Color){ 22, 163, 74, 200 });
    }
    DrawRectangleRoundedLines(barRect, 0.2f, 4, (Color){ 56, 189, 248, 255 });

    string statusText = TextFormat("MỨC PIN HIỆN TẠI: %.1f%% / 100%% (Dung lượng tối đa: %.1f kWh)", currentBatPct, batCap);
    float stTxtW = 420.0f;
    if (uiFont.texture.id != 0) stTxtW = MeasureTextEx(uiFont, statusText.c_str(), 18, 1.0f).x;
    DrawTextUI(statusText, barX + (barW - stTxtW) / 2.0f, barY + 14, 18, WHITE);

    float col1X = boxX + 70.0f;
    float col2X = boxX + boxW / 2.0f + 30.0f;

    DrawTextUI("Thời gian đã sạc:", col1X, boxY + 115, 17, (Color){ 148, 163, 184, 255 });
    DrawTextUI(TextFormat("%02d phút %02d giây", mins, secs), col1X, boxY + 142, 30, WHITE);

    DrawTextUI("Điện năng đã nạp / Còn thiếu:", col2X, boxY + 115, 17, (Color){ 148, 163, 184, 255 });
    DrawTextUI(TextFormat("%.2f / %.2f kWh", currentKWh, maxNeededKWh), col2X, boxY + 142, 30, (Color){ 56, 189, 248, 255 });

    DrawTextUI("Chi phí tạm tính:", col1X, boxY + 215, 17, (Color){ 148, 163, 184, 255 });
    DrawTextUI(formatMoney(currentCost), col1X, boxY + 242, 30, (Color){ 250, 204, 21, 255 });

    DrawTextUI("Số dư ví hiện tại:", col2X, boxY + 215, 17, (Color){ 148, 163, 184, 255 });
    DrawTextUI(formatMoney(c->getBalance()), col2X, boxY + 242, 30, (Color){ 74, 222, 128, 255 });

    DrawTextUI("Phần trăm pin xe:", col1X, boxY + 310, 17, (Color){ 148, 163, 184, 255 });
    DrawTextUI(TextFormat("%.1f%% (Từ %.1f%%)", currentBatPct, startBatPct), col1X, boxY + 335, 26, (Color){ 74, 222, 128, 255 });

    DrawTextUI("Chế độ ngắt tự động:", col2X, boxY + 310, 17, (Color){ 148, 163, 184, 255 });
    DrawTextUI("Bật (Khi đầy 100% hoặc hết số dư)", col2X, boxY + 338, 18, (Color){ 203, 213, 225, 255 });

    DrawTextUI("Giữ an toàn – Hệ thống sẽ tự động ngắt sạc khi pin đầy 100% hoặc chạm số dư ví.", col1X, boxY + 390, 15, (Color){ 148, 163, 184, 255 });

    float stopBtnW = 440.0f;
    float stopBtnH = 58.0f;
    float stopBtnX = boxX + (boxW - stopBtnW) / 2.0f;
    if (GuiButton((Rectangle){ stopBtnX, boxY + 435, stopBtnW, stopBtnH }, "DỪNG SẠC & THANH TOÁN")) {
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
            currentState = STATE_CUSTOMER_RECEIPT;
        }
    }
}

// =====================================================================
// 8. MAN HINH BIEN LAI HOA DON (CAN GIUA TOAN MAN HINH)
// =====================================================================

void AppUI::DrawCustomerReceipt() {
    Customer* c = (Customer*)um.getLoggedInUser();
    if (!c) return;

    float screenW = (float)GetScreenWidth();
    float screenH = (float)GetScreenHeight();

    DrawRectangle(0, 0, (int)screenW, (int)screenH, (Color){ 241, 245, 249, 255 });

    float cardW = 580.0f;
    float cardH = 610.0f;
    float cardX = (screenW - cardW) / 2.0f;
    float cardY = (screenH - cardH) / 2.0f;

    DrawRectangleRounded((Rectangle){ cardX, cardY, cardW, cardH }, 0.05f, 4, WHITE);
    DrawRectangleRoundedLines((Rectangle){ cardX, cardY, cardW, cardH }, 0.05f, 4, (Color){ 203, 213, 225, 255 });

    DrawRectangleRounded((Rectangle){ cardX, cardY, cardW, 90 }, 0.05f, 4, (Color){ 22, 101, 52, 255 });
    DrawRectangleRounded((Rectangle){ cardX + 20, cardY, cardW - 40, 4 }, 0.5f, 4, (Color){ 234, 179, 8, 255 });

    string successTxt = "THANH TOÁN THÀNH CÔNG!";
    float sTxtW = 260.0f;
    if (uiFont.texture.id != 0) sTxtW = MeasureTextEx(uiFont, successTxt.c_str(), 24, 1.0f).x;
    DrawTextUI(successTxt, cardX + (cardW - sTxtW) / 2.0f, cardY + 22, 24, WHITE);

    string subTxt = "Hóa Đơn Điện Tử – PBL2 EV Station";
    float subW = 240.0f;
    if (uiFont.texture.id != 0) subW = MeasureTextEx(uiFont, subTxt.c_str(), 16, 1.0f).x;
    DrawTextUI(subTxt, cardX + (cardW - subW) / 2.0f, cardY + 54, 16, (Color){ 187, 247, 208, 255 });

    float y = cardY + 110.0f;
    float textX = cardX + 40.0f;

    if (!receiptStopReason.empty()) {
        DrawTextUI(receiptStopReason, textX, y, 15, (Color){ 3, 105, 161, 255 });
        y += 32.0f;
    }

    DrawTextUI(TextFormat("Mã hóa đơn: %s", receiptInvoiceId.c_str()), textX, y, 17, (Color){ 15, 23, 42, 255 }); y += 36.0f;
    DrawTextUI(TextFormat("Khách hàng: %s (%s)", c->getName().c_str(), c->getId().c_str()), textX, y, 17, (Color){ 15, 23, 42, 255 }); y += 36.0f;
    DrawTextUI(TextFormat("Phương tiện: [%s] %s (%s)", c->getVehicleTypeName().c_str(), c->getCarModel().c_str(), c->getLicensePlate().c_str()), textX, y, 17, (Color){ 15, 23, 42, 255 }); y += 36.0f;
    DrawTextUI(TextFormat("Điểm dịch vụ: %s  (%s)", receiptStationName.c_str(), receiptPortId.c_str()), textX, y, 17, (Color){ 15, 23, 42, 255 }); y += 36.0f;
    DrawTextUI(TextFormat("Điện năng nạp: %.2f kWh  |  Mức pin sau dịch vụ: %.1f%%", receiptKWh, receiptFinalBatPct), textX, y, 17, (Color){ 15, 23, 42, 255 }); y += 36.0f;

    DrawLine((int)textX, (int)y, (int)(cardX + cardW - 40.0f), (int)y, (Color){ 203, 213, 225, 255 }); y += 22.0f;

    DrawTextUI("TỔNG TIỀN ĐÃ TRỪ:", textX, y, 18, (Color){ 185, 28, 28, 255 });
    DrawTextUI(formatMoney(receiptCost), cardX + cardW - 220.0f, y, 20, (Color){ 185, 28, 28, 255 }); y += 40.0f;

    DrawTextUI("Số dư ví còn lại:", textX, y, 18, (Color){ 21, 128, 61, 255 });
    DrawTextUI(formatMoney(receiptRemainingBal), cardX + cardW - 220.0f, y, 20, (Color){ 21, 128, 61, 255 }); y += 50.0f;

    float backBtnW = 340.0f;
    float backBtnX = cardX + (cardW - backBtnW) / 2.0f;
    if (GuiButton((Rectangle){ backBtnX, y, backBtnW, 48 }, "QUAY LẠI MENU CHÍNH")) {
        currentState = STATE_CUSTOMER_MENU;
    }
}
