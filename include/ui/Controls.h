#pragma once
#include <windows.h>
#include <string>
#include <vector>
using namespace std;

// Cac ham tien ich giao dien Win32 dung chung, khong chua nghiep vu.
namespace ui {

// ---------- Doi chuoi UTF-8 <-> UTF-16 ----------
wstring W(const string& s);
string U(const wstring& s);

// ---------- Control ----------
wstring ReadText(HWND h);
void SetText(HWND h, const wstring& text);
void Show(HWND h, bool visible);

HWND MakeControl(HWND parent, HFONT font,
                 const wchar_t* cls, const wchar_t* text,
                 int x, int y, int w, int h,
                 int id = 0, DWORD style = 0, DWORD extra = 0);

// ---------- ListView dang bang ----------
void AddColumn(HWND list, int index, const wchar_t* name, int width);
void AddRow(HWND list, const vector<wstring>& cells);
void ClearListView(HWND list);
int SelectedRow(HWND list);   // -1 neu chua chon dong nao

// ---------- So ----------
wstring FormatScore(float value);        // "8.40"
int ParseInt(const string& text);        // throw neu khong phai so nguyen
float ParseScore(const string& text);    // throw neu khong phai diem 0-10

} // namespace ui
