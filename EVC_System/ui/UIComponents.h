#pragma once
#include "Theme.h"
#include "Models.h"
#include <string>

using namespace std;

// =====================================================================
// THU VIEN THANH PHAN GIAO DIEN TAI SU DUNG (UI COMPONENTS)
// =====================================================================

namespace UI {

    enum ButtonStyle {
        BTN_PRIMARY,    // Xanh duong dam (#1D63DC)
        BTN_SECONDARY,  // Trang vien xam (nhu nut Dang xuat tren Header)
        BTN_ACCENT,     // Vang cam
        BTN_SUCCESS,    // Xanh la
        BTN_WARNING,    // Cam
        BTN_DANGER,     // Do
        BTN_GHOST       // Trong suot
    };

    enum TextBoxFlags {
        TB_NONE     = 0,
        TB_PASSWORD = 1,
        TB_NUMERIC  = 2
    };

    // --- Vong doi khung hinh ---
    void BeginFrame();
    void EndFrame();

    // --- Quan ly dau vao (100% ban phim - khong dung chuot) ---
    void SetInputEnabled(bool enabled);
    bool InputEnabled();
    void SetArrowNavEnabled(bool enabled);
    void BeginClip(Rectangle r);
    void EndClip();
    bool MouseIn(Rectangle r);
    bool Clicked(Rectangle r);
    bool IsItemFocused(Rectangle r, const string& tag = "");
    bool IsAnyTextBoxFocused();
    void ResetFocus();
    void ConsumeActivation();
    float HelpBarHeight();
    void DrawHelpBar(const string& text);

    // --- Thanh phan co ban ---
    bool Button(Rectangle r, const string& label, ButtonStyle style = BTN_PRIMARY,
                bool disabled = false, float fontSize = 0.0f);
    bool TextBox(Rectangle r, char* buf, int bufSize, const string& placeholder,
                 int flags = TB_NONE, bool revealPassword = false, bool hasError = false,
                 float fontSize = 0.0f);
    bool Checkbox(float x, float y, bool& checked, const string& label, float fontSize = 15.5f);
    void FocusTextBox(char* buf);
    void ClearFocus();
    bool IsFocused(const char* buf);

    void Card(Rectangle r, float radius = Theme::RADIUS_LG, Color bg = Theme::SURFACE, bool shadow = true);
    float BadgeWidth(const string& text, float fontSize = 0.0f);
    float Badge(float x, float y, const string& text, Color fg, Color bg, float fontSize = 0.0f);
    float LegendDot(float x, float y, Color dotColor, const string& label, float fontSize = 15.5f);
    void ProgressBar(Rectangle r, float t, Color fill, Color bg);
    void SortArrow(float cx, float cy, int state, Color c);
    bool SortButton(Rectangle r, const string& label, int state);
    bool TabButton(Rectangle r, const string& label, bool selected);
    bool NavItem(Rectangle r, const string& label, bool selected);
    void ScrollArea(Rectangle view, float contentHeight, float& scroll);
    void FieldLabel(float x, float y, const string& label, bool required = false);
    void FieldError(float x, float y, const string& error);

    // --- Hop thoai ---
    void Backdrop();
    Rectangle ModalPanel(const string& title, float w, float h, Color accent = Theme::PRIMARY);
    int Dialog(const string& title, const string& message, const string& okLabel,
               const string& cancelLabel, bool danger);

    // --- Bang du lieu ---
    struct TableColumn {
        const char* title;
        float weight;
        bool alignRight;
    };

    class Table {
    public:
        Table(Rectangle area, const TableColumn* cols, int nCols, float rowH = Theme::ROW_H);
        void SetSortIndicator(int col, int state);
        void Begin(int rowCount, float& scroll);
        bool IsRowVisible(int row) const;
        int FirstVisibleRow() const { return firstRow; }
        int LastVisibleRow() const { return lastRow; }
        Rectangle CellRect(int row, int col) const;
        void Cell(int row, int col, const string& text, Color c = Theme::TEXT,
                  Theme::FontWeight w = Theme::REGULAR, float fs = 15.0f);
        void EmptyMessage(const string& msg);
        void End();

    private:
        Rectangle area;
        const TableColumn* cols;
        int nCols;
        float rowH;
        float headerH;
        float colX[16];
        float colW[16];
        int sortCol;
        int sortState;
        int rowCount;
        int firstRow;
        int lastRow;
        float* scrollPtr;
        Rectangle body;
    };

    // --- Thong bao toast (su dung MyQueue<ToastItem> FIFO Ring Buffer) ---
    enum ToastType { TOAST_SUCCESS, TOAST_ERROR, TOAST_INFO };

    struct ToastItem {
        string message;
        ToastType type;
        double duration;
    };

    class ToastManager {
    public:
        ToastManager();
        void Show(const string& msg, ToastType type, double duration = 3.8);
        void Draw();
    private:
        MyQueue<ToastItem> queue;
        ToastItem current;
        double startTime;
        bool active;
    };
}
