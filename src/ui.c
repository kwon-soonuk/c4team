/*
 * 파일: ui.c
 * 담당: 권순욱 (한글 변환·학번 가리기·결과 안내 부분 설명: 유강훈)
 * 내용: 모든 화면이 함께 쓰는 Win32 도구 (컨트롤, 화면 전환, 표, 그리기)
 */

#include "library.h"
#include "ui.h"
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>

#pragma comment(lib, "comctl32.lib")
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

#define MAX_CONTROLS  200
#define MENU_COUNT    7

typedef struct {
    HWND hwnd;
    int page;
} PageControl;

static PageControl g_controls[MAX_CONTROLS];
static int g_control_count = 0;
static HWND g_main_window = NULL;
static HINSTANCE g_instance = NULL;
static int g_current_page = PAGE_HOME;
static HFONT g_fonts[3];
static HBRUSH g_white_brush = NULL;
static HWND g_menu_buttons[MENU_COUNT];

static HFONT make_font(int size, int weight)
{
    return CreateFontW(-size, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                       DEFAULT_PITCH | FF_DONTCARE, L"Malgun Gothic");
}

void ui_init(HWND main_window, HINSTANCE instance)
{
    INITCOMMONCONTROLSEX icc;

    g_main_window = main_window;
    g_instance = instance;

    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_LISTVIEW_CLASSES;
    InitCommonControlsEx(&icc);

    g_fonts[FONT_NORMAL] = make_font(17, FW_NORMAL);
    g_fonts[FONT_BOLD] = make_font(17, FW_BOLD);
    g_fonts[FONT_TITLE] = make_font(30, FW_BOLD);
    g_white_brush = CreateSolidBrush(COLOR_WHITE);
}

void ui_free(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        DeleteObject(g_fonts[i]);
    }
    DeleteObject(g_white_brush);
}

HFONT ui_font(int font_kind)
{
    return g_fonts[font_kind];
}

HWND ui_main_window(void)
{
    return g_main_window;
}

int ui_current_page(void)
{
    return g_current_page;
}

static HWND add_control(int page, DWORD ex_style, const wchar_t *class_name,
                        const wchar_t *text, DWORD style, int id,
                        int x, int y, int w, int h, int font_kind)
{
    HWND hwnd = CreateWindowExW(ex_style, class_name, text, WS_CHILD | style,
                                x, y, w, h, g_main_window,
                                (HMENU)(INT_PTR)id,
                                g_instance, NULL);

    SendMessageW(hwnd, WM_SETFONT, (WPARAM)g_fonts[font_kind], TRUE);

    if (g_control_count < MAX_CONTROLS) {
        g_controls[g_control_count].hwnd = hwnd;
        g_controls[g_control_count].page = page;
        g_control_count++;
    }
    return hwnd;
}

HWND ui_label(int page, const wchar_t *text, int x, int y, int w, int h,
              int font_kind, COLORREF color)
{
    HWND label = add_control(page, 0, L"STATIC", text, SS_LEFT | SS_NOPREFIX, 0,
                             x, y, w, h, font_kind);

    SetWindowLongPtrW(label, GWLP_USERDATA, (LONG_PTR)color);
    return label;
}

HWND ui_edit(int page, int id, int x, int y, int w, int h, int kind)
{
    DWORD style = WS_TABSTOP | ES_AUTOHSCROLL;
    HWND edit;

    if (kind == EDIT_NUMBER) {
        style = style | ES_NUMBER;
    } else if (kind == EDIT_PASSWORD) {
        style = style | ES_PASSWORD;
    }
    edit = add_control(page, WS_EX_CLIENTEDGE, L"EDIT", L"", style, id, x, y, w, h,
                       FONT_NORMAL);
    if (kind == EDIT_NUMBER) {
        ui_edit_limit(edit, 9);
    } else if (kind == EDIT_PASSWORD) {
        ui_edit_limit(edit, PASSWORD_LEN - 1);
    } else {
        ui_edit_limit(edit, 30);
    }
    return edit;
}

void ui_edit_limit(HWND edit, int max_chars)
{
    SendMessageW(edit, EM_LIMITTEXT, (WPARAM)max_chars, 0);
}

HWND ui_button(int page, int id, const wchar_t *text, int x, int y, int w, int h)
{
    return add_control(page, 0, L"BUTTON", text, WS_TABSTOP | BS_PUSHBUTTON, id,
                       x, y, w, h, FONT_BOLD);
}

HWND ui_color_button(int page, int id, int x, int y, int w, int h)
{
    return add_control(page, 0, L"BUTTON", L"", BS_OWNERDRAW, id, x, y, w, h, FONT_BOLD);
}

HWND ui_combo(int page, int id, int x, int y, int w, int h)
{
    return add_control(page, 0, L"COMBOBOX", L"",
                       WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST, id, x, y, w, h,
                       FONT_NORMAL);
}

HWND ui_table(int page, int id, int x, int y, int w, int h)
{
    HWND table = add_control(page, WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                             WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                             id, x, y, w, h, FONT_NORMAL);

    SendMessageW(table, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    return table;
}

void ui_create_sidebar(void)
{
    const wchar_t *names[6] = { L"홈", L"도서 검색", L"대출 · 반납", L"좌석 예약", L"학생 로그인",
                                L"관리자" };
    int i;

    for (i = 0; i < 6; i++) {
        g_menu_buttons[i] = add_control(PAGE_ALL, 0, L"BUTTON", names[i], BS_OWNERDRAW,
                                        ID_MENU_HOME + i, 16, 126 + i * 52,
                                        SIDEBAR_WIDTH - 32, 44, FONT_BOLD);
    }
    g_menu_buttons[6] = add_control(PAGE_ALL, 0, L"BUTTON", L"저장 후 종료", BS_OWNERDRAW,
                                    ID_MENU_EXIT, 16, WINDOW_HEIGHT - 64,
                                    SIDEBAR_WIDTH - 32, 44, FONT_BOLD);
}

void ui_refresh_sidebar(void)
{
    RECT sidebar = { 0, 0, SIDEBAR_WIDTH, WINDOW_HEIGHT };
    int i;

    if (g_student_id != 0) {
        SetWindowTextW(g_menu_buttons[4], L"내 정보");
    } else {
        SetWindowTextW(g_menu_buttons[4], L"학생 로그인");
    }

    InvalidateRect(g_main_window, &sidebar, TRUE);
    for (i = 0; i < MENU_COUNT; i++) {
        InvalidateRect(g_menu_buttons[i], NULL, TRUE);
    }
}

void ui_show_page(int page)
{
    int i;

    g_current_page = page;
    for (i = 0; i < g_control_count; i++) {
        if (g_controls[i].page == PAGE_ALL || g_controls[i].page == page) {
            ShowWindow(g_controls[i].hwnd, SW_SHOW);
        } else {
            ShowWindow(g_controls[i].hwnd, SW_HIDE);
        }
    }
    if (GetFocus() != NULL && !IsWindowVisible(GetFocus())) {
        SetFocus(g_main_window);
    }

    for (i = 0; i < MENU_COUNT; i++) {
        InvalidateRect(g_menu_buttons[i], NULL, TRUE);
    }
}

void ui_set_label(HWND label, const wchar_t *text, COLORREF color)
{
    SetWindowLongPtrW(label, GWLP_USERDATA, (LONG_PTR)color);
    SetWindowTextW(label, text);
    InvalidateRect(label, NULL, TRUE);
}

const wchar_t *ui_result_text(Result result)
{
    switch (result) {
    case RESULT_OK:            return L"처리했습니다";
    case ERR_INPUT:            return L"입력값을 확인하세요 (빈칸이거나 범위를 벗어났어요)";
    case ERR_NOT_REGISTERED:   return L"등록되지 않은 학번입니다";
    case ERR_BOOK_NOT_FOUND:   return L"없는 도서 번호입니다";
    case ERR_ALREADY_BORROWED: return L"이미 대출 중인 도서라서 대출할 수 없습니다";
    case ERR_NOT_BORROWED:     return L"대출 중이 아닌 도서입니다";
    case ERR_NOT_BORROWER:     return L"대출한 학생만 반납할 수 있습니다";
    case ERR_SEAT_NOT_FOUND:   return L"없는 좌석 번호입니다";
    case ERR_ALREADY_RESERVED: return L"이미 예약된 좌석입니다";
    case ERR_HAS_SEAT:         return L"이 학번은 이미 다른 좌석을 예약했습니다";
    case ERR_NOT_RESERVED:     return L"예약되지 않은 좌석입니다";
    case ERR_NOT_RESERVER:     return L"예약한 학생만 취소할 수 있습니다";
    case ERR_TIME_OVERLAP:     return L"기존 예약과 시간이 겹칩니다. 다른 시간을 고르세요";
    case ERR_TIME_FULL:        return L"이 좌석의 시간대 예약이 가득 찼습니다";
    case ERR_FILE:             return L"파일을 열거나 저장할 수 없습니다";
    case ERR_MEMORY:           return L"메모리가 부족합니다";
    case ERR_DUPLICATE:        return L"이미 있는 번호입니다 (도서 번호나 학번이 겹쳐요)";
    case ERR_IN_USE:           return L"대출이나 예약이 남아 있어서 삭제할 수 없습니다";
    case ERR_FULL:             return L"학번 명단이 가득 찼습니다";
    case ERR_PASSWORD:         return L"비밀번호는 영문·숫자 4~20글자로 정하세요";
    case ERR_LOGIN_FAILED:     return L"비밀번호가 틀렸습니다";
    case ERR_LOGIN_LOCKED:     return L"여러 번 틀려서 잠시 로그인할 수 없습니다";
    case ERR_LOAN_LIMIT:       return L"한 사람이 빌릴 수 있는 10권을 모두 빌렸습니다";
    case ERR_SAME_PASSWORD:    return L"지금 쓰는 비밀번호와 다른 비밀번호로 정하세요";
    default:                   return L"알 수 없는 오류입니다";
    }
}

void ui_show_result(HWND label, Result result, const wchar_t *success_text)
{
    if (result == RESULT_OK) {
        ui_set_label(label, success_text, COLOR_GREEN);
    } else {
        ui_set_label(label, ui_result_text(result), COLOR_RED);
    }
}

void ui_table_add_column(HWND table, int column, const wchar_t *title, int width)
{
    LVCOLUMNW col = {0};

    col.mask = LVCF_TEXT | LVCF_WIDTH;
    col.cx = width;
    col.pszText = (LPWSTR)title;
    SendMessageW(table, LVM_INSERTCOLUMNW, (WPARAM)column, (LPARAM)&col);
}

void ui_table_clear(HWND table)
{
    SendMessageW(table, LVM_DELETEALLITEMS, 0, 0);
}

int ui_table_add_row(HWND table, const wchar_t *cells[], int cell_count)
{
    LVITEMW item = {0};
    int row = (int)SendMessageW(table, LVM_GETITEMCOUNT, 0, 0);
    int i;

    item.mask = LVIF_TEXT;
    item.iItem = row;
    item.iSubItem = 0;
    item.pszText = (LPWSTR)cells[0];
    row = (int)SendMessageW(table, LVM_INSERTITEMW, 0, (LPARAM)&item);

    for (i = 1; i < cell_count; i++) {
        item.iSubItem = i;
        item.pszText = (LPWSTR)cells[i];
        SendMessageW(table, LVM_SETITEMTEXTW, (WPARAM)row, (LPARAM)&item);
    }
    return row;
}

int ui_table_selected_row(HWND table)
{
    return (int)SendMessageW(table, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED);
}

void ui_utf8_to_wide(const char *utf8, wchar_t *wide, int wide_count)
{
    if (MultiByteToWideChar(CP_UTF8, 0, utf8, -1, wide, wide_count) == 0) {
        wide[0] = L'\0';
    }
}

void ui_wide_to_utf8(const wchar_t *wide, char *utf8, int utf8_count)
{
    if (WideCharToMultiByte(CP_UTF8, 0, wide, -1, utf8, utf8_count, NULL, NULL) == 0) {
        utf8[0] = '\0';
    }
}

void ui_get_text(HWND edit, char *utf8, int utf8_count)
{
    wchar_t wide[100];

    GetWindowTextW(edit, wide, 100);
    ui_wide_to_utf8(wide, utf8, utf8_count);
}

int ui_get_number(HWND edit)
{
    wchar_t text[20];

    GetWindowTextW(edit, text, 20);
    return (int)wcstol(text, NULL, 10);
}

void ui_set_number(HWND edit, int number)
{
    wchar_t text[20];

    swprintf(text, 20, L"%d", number);
    SetWindowTextW(edit, text);
}

void ui_student_text(int student_id, wchar_t *text, int text_count)
{
    if (g_is_admin || student_id == g_student_id) {
        swprintf(text, text_count, L"%d", student_id);
    } else {
        swprintf(text, text_count, L"%d****", student_id / 10000);
    }
}

void ui_student_input_mode(HWND label, HWND edit)
{
    wchar_t text[60];

    if (g_is_admin) {
        ui_set_label(label, L"학번 (관리자: 대신 처리할 학번)", COLOR_GRAY);
        ShowWindow(edit, SW_SHOW);
    } else if (g_student_id != 0) {
        swprintf(text, 60, L"로그인한 학번: %d", g_student_id);
        ui_set_label(label, text, COLOR_BLUE);
        ShowWindow(edit, SW_HIDE);
    } else {
        ui_set_label(label, L"학생 로그인 후 이용할 수 있습니다", COLOR_GRAY);
        ShowWindow(edit, SW_HIDE);
    }
}

static COLORREF darker(COLORREF color)
{
    return RGB(GetRValue(color) * 85 / 100, GetGValue(color) * 85 / 100,
               GetBValue(color) * 85 / 100);
}

void ui_draw_text(HDC hdc, const wchar_t *text, RECT *rect, int font_kind,
                  COLORREF color, UINT format)
{
    HGDIOBJ old_font = SelectObject(hdc, g_fonts[font_kind]);

    SetTextColor(hdc, color);
    SetBkMode(hdc, TRANSPARENT);
    DrawTextW(hdc, text, -1, rect, format);
    SelectObject(hdc, old_font);
}

void ui_fill_round_rect(HDC hdc, const RECT *rect, COLORREF back, COLORREF fill)
{
    HBRUSH back_brush = CreateSolidBrush(back);
    HBRUSH fill_brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, fill);
    HGDIOBJ old_brush, old_pen;

    FillRect(hdc, rect, back_brush);
    old_brush = SelectObject(hdc, fill_brush);
    old_pen = SelectObject(hdc, pen);
    RoundRect(hdc, rect->left, rect->top, rect->right, rect->bottom, 16, 16);
    SelectObject(hdc, old_brush);
    SelectObject(hdc, old_pen);

    DeleteObject(back_brush);
    DeleteObject(fill_brush);
    DeleteObject(pen);
}

void ui_draw_box(const DRAWITEMSTRUCT *dis, COLORREF back, COLORREF fill,
                 COLORREF text_color, const wchar_t *text)
{
    RECT rect = dis->rcItem;
    RECT text_rect;
    int text_height;

    if (dis->itemState & ODS_SELECTED) {
        fill = darker(fill);
    }
    ui_fill_round_rect(dis->hDC, &rect, back, fill);

    text_rect = rect;
    ui_draw_text(dis->hDC, text, &text_rect, FONT_BOLD, text_color,
                 DT_CENTER | DT_WORDBREAK | DT_CALCRECT);
    text_height = text_rect.bottom - text_rect.top;

    text_rect = rect;
    text_rect.top = rect.top + (rect.bottom - rect.top - text_height) / 2;
    ui_draw_text(dis->hDC, text, &text_rect, FONT_BOLD, text_color, DT_CENTER | DT_WORDBREAK);
}

void ui_draw_menu_button(const DRAWITEMSTRUCT *dis)
{
    wchar_t text[30];
    int id = (int)dis->CtlID;
    COLORREF fill = COLOR_NAVY;
    COLORREF text_color = COLOR_SIDEBAR_TEXT;

    GetWindowTextW(dis->hwndItem, text, 30);
    if (id == ID_MENU_EXIT) {
        fill = COLOR_NAVY_LIGHT;
        text_color = COLOR_WHITE;
    } else if (id - ID_MENU_HOME == g_current_page
               || (id == ID_MENU_ADMIN && g_current_page == PAGE_LOGIN)
               || (id == ID_MENU_STUDENT && g_current_page == PAGE_STUDENT_LOGIN)) {
        fill = COLOR_BLUE;
        text_color = COLOR_WHITE;
    }
    ui_draw_box(dis, COLOR_NAVY, fill, text_color, text);
}

void ui_paint_sidebar(HDC hdc)
{
    RECT sidebar = { 0, 0, SIDEBAR_WIDTH, WINDOW_HEIGHT };
    RECT title = { 22, 26, SIDEBAR_WIDTH - 8, 52 };
    RECT sub = { 22, 54, SIDEBAR_WIDTH - 8, 78 };
    RECT mode = { 22, 86, SIDEBAR_WIDTH - 8, 110 };
    HBRUSH brush = CreateSolidBrush(COLOR_NAVY);

    FillRect(hdc, &sidebar, brush);
    DeleteObject(brush);
    ui_draw_text(hdc, L"도서관 관리 프로그램", &title, FONT_BOLD, COLOR_WHITE,
                 DT_LEFT | DT_SINGLELINE);
    ui_draw_text(hdc, L"컴퓨터공학과 자료실", &sub, FONT_NORMAL, COLOR_SIDEBAR_TEXT,
                 DT_LEFT | DT_SINGLELINE);
    if (g_is_admin) {
        ui_draw_text(hdc, L"● 관리자 모드", &mode, FONT_BOLD, COLOR_ADMIN_MODE,
                     DT_LEFT | DT_SINGLELINE);
    } else if (g_student_id != 0) {
        wchar_t text[40];

        swprintf(text, 40, L"● %d 로그인 중", g_student_id);
        ui_draw_text(hdc, text, &mode, FONT_BOLD, COLOR_WHITE, DT_LEFT | DT_SINGLELINE);
    } else {
        ui_draw_text(hdc, L"● 로그인하지 않음", &mode, FONT_BOLD, COLOR_SIDEBAR_TEXT,
                     DT_LEFT | DT_SINGLELINE);
    }
}

LRESULT ui_static_color(HDC hdc, HWND control)
{
    COLORREF color = (COLORREF)GetWindowLongPtrW(control, GWLP_USERDATA);

    SetTextColor(hdc, color);
    SetBkColor(hdc, COLOR_WHITE);
    return (LRESULT)g_white_brush;
}
