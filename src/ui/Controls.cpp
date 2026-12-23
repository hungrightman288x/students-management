#include "ui/Controls.h"

#include <commctrl.h>
#include <cmath>
#include <cwchar>
#include <stdexcept>
using namespace std;

namespace ui {

// =====================================================
// DOI CHUOI
// =====================================================

wstring W(const string& s) {
    if (s.empty()) return L"";

    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);

    if (!n) return wstring(s.begin(), s.end());

    wstring v(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &v[0], n);
    v.pop_back();
    return v;
}

string U(const wstring& s) {
    if (s.empty()) return "";

    int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), -1, nullptr, 0, nullptr, nullptr);

    if (n <= 0) throw invalid_argument("Invalid Unicode text");
    string v(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, s.c_str(), -1, &v[0], n, nullptr, nullptr);
    v.pop_back();
    return v;
}

// =====================================================
// CONTROL
// =====================================================

wstring ReadText(HWND h) {
    int n = GetWindowTextLengthW(h);
    wstring t(n + 1, L'\0');

    GetWindowTextW(h, &t[0], n + 1);
    t.resize(n);
    return t;
}

void SetText(HWND h, const wstring& text) {
    SetWindowTextW(h, text.c_str());
}

void Show(HWND h, bool visible) {
    ShowWindow(h, visible ? SW_SHOW : SW_HIDE);
}

HWND MakeControl(HWND parent, HFONT font, const wchar_t* cls, const wchar_t* text, int x, int y, int w,
                 int h, int id, DWORD style, DWORD extra) {
    HWND control = CreateWindowExW(extra, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h, parent,
                                   (HMENU)(INT_PTR)id, GetModuleHandleW(nullptr), nullptr);

    if (!control) throw runtime_error("Cannot create window control");
    SendMessageW(control, WM_SETFONT, (WPARAM)font, TRUE);
    return control;
}

// =====================================================
// LISTVIEW
// =====================================================

void AddColumn(HWND list, int index, const wchar_t* name, int width) {
    LVCOLUMNW c{};

    c.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
    c.pszText = (LPWSTR)name;
    c.cx = width;
    c.iSubItem = index;

    ListView_InsertColumn(list, index, &c);
}

void AddRow(HWND list, const vector<wstring>& cells) {
    if (cells.empty()) return;

    int i = ListView_GetItemCount(list);

    LVITEMW it{};
    it.mask = LVIF_TEXT;
    it.iItem = i;
    it.pszText = (LPWSTR)cells[0].c_str();

    ListView_InsertItem(list, &it);

    for (int c = 1; c < (int)cells.size(); ++c) {
        ListView_SetItemText(list, i, c, (LPWSTR)cells[c].c_str());
    }
}

void ClearListView(HWND list) {
    ListView_DeleteAllItems(list);
    while (ListView_DeleteColumn(list, 0)) {
    }
}

int SelectedRow(HWND list) {
    return ListView_GetNextItem(list, -1, LVNI_SELECTED);
}

// =====================================================
// SO
// =====================================================

wstring FormatScore(float value) {
    wchar_t b[40];
    swprintf(b, 40, L"%.2f", (double)value);
    return b;
}

int ParseInt(const string& text) {
    size_t n = 0;
    int x;
    try {
        x = stoi(text, &n);
    } catch (const exception&) {
        throw invalid_argument("Enter a valid integer");
    }

    if (n != text.size()) {
        throw invalid_argument("Invalid integer");
    }
    return x;
}

float ParseScore(const string& text) {
    size_t n = 0;
    float x;
    try {
        x = stof(text, &n);
    } catch (const exception&) {
        throw invalid_argument("Enter a score between 0 and 10");
    }

    if (n != text.size() || !isfinite(x) || x < 0 || x > 10) {
        throw invalid_argument("Grade must be between 0 and 10");
    }
    return x;
}

} // namespace ui
