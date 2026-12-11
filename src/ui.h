/*
 * 파일: ui.h
 * 담당: 권순욱
 * 내용: 화면 번호·컨트롤 ID·색·화면 함수 선언
 */

#ifndef UI_H
#define UI_H

#include "library.h"
#include <windows.h>

#define WINDOW_WIDTH   1040
#define WINDOW_HEIGHT  640
#define SIDEBAR_WIDTH  210
#define CONTENT_X      240
#define CONTENT_WIDTH  770

#define PAGE_ALL     (-1)
#define PAGE_HOME    0
#define PAGE_SEARCH  1
#define PAGE_LOAN    2
#define PAGE_SEAT    3
#define PAGE_STUDENT 4
#define PAGE_ADMIN   5
#define PAGE_LOGIN   6
#define PAGE_STUDENT_LOGIN 7

#define ID_MENU_HOME          10
#define ID_MENU_SEARCH        11
#define ID_MENU_LOAN          12
#define ID_MENU_SEAT          13
#define ID_MENU_STUDENT       14
#define ID_MENU_ADMIN         15
#define ID_MENU_EXIT          16

#define ID_HOME_TILE_SEARCH   101
#define ID_HOME_TILE_LOAN     102
#define ID_HOME_TILE_SEAT     103
#define ID_HOME_LOG           104
#define ID_HOME_MY_TABLE      105

#define ID_SEARCH_EDIT        201
#define ID_SEARCH_BUTTON      202
#define ID_SEARCH_TABLE       203

#define ID_LOAN_BOOK_EDIT     301
#define ID_LOAN_STUDENT_EDIT  302
#define ID_LOAN_BORROW        303
#define ID_LOAN_RETURN        304
#define ID_LOAN_TABLE         305

#define ID_SEAT_FIRST         401
#define ID_SEAT_LAST          412
#define ID_SEAT_STUDENT_EDIT  420
#define ID_SEAT_RESERVE       421
#define ID_SEAT_CANCEL        422
#define ID_SLOT_START         430
#define ID_SLOT_END           431
#define ID_SLOT_RESERVE       432
#define ID_SLOT_TABLE         433

#define ID_LOGIN_EDIT         501
#define ID_LOGIN_BUTTON       502
#define ID_ADMIN_SAVE         510
#define ID_ADMIN_LOGOUT       511
#define ID_ADMIN_BOOK_ID      520
#define ID_ADMIN_TITLE        521
#define ID_ADMIN_AUTHOR       522
#define ID_ADMIN_BOOK_ADD     523
#define ID_ADMIN_BOOK_REMOVE  524
#define ID_ADMIN_BOOK_RETURN  525
#define ID_ADMIN_STUDENT      530
#define ID_ADMIN_USER_ADD     531
#define ID_ADMIN_USER_REMOVE  532
#define ID_ADMIN_USER_RESET   533
#define ID_ADMIN_SEAT         540
#define ID_ADMIN_SEAT_CLEAR   541
#define ID_ADMIN_CLOSE_DAY    542
#define ID_ADMIN_PASSWORD     550
#define ID_ADMIN_PW_CHANGE    551
#define ID_ADMIN_USER_TABLE   560
#define ID_ADMIN_SLOT_TABLE   561
#define ID_ADMIN_SLOT_CANCEL  562

#define ID_STUDENT_ID_EDIT    601
#define ID_STUDENT_PW_EDIT    602
#define ID_STUDENT_LOGIN      603
#define ID_STUDENT_NEW_PW     610
#define ID_STUDENT_NEW_PW2    611
#define ID_STUDENT_PW_CHANGE  612
#define ID_STUDENT_LOGOUT     613

#define TIMER_LOGIN_LOCK      1
#define TIMER_IDLE            2

#define COLOR_NAVY          RGB(22, 44, 92)
#define COLOR_NAVY_LIGHT    RGB(46, 72, 128)
#define COLOR_BLUE          RGB(3, 87, 255)
#define COLOR_LIGHT_BLUE    RGB(232, 240, 255)
#define COLOR_GREEN         RGB(22, 150, 80)
#define COLOR_LIGHT_GREEN   RGB(222, 245, 230)
#define COLOR_ORANGE        RGB(214, 120, 20)
#define COLOR_LIGHT_ORANGE  RGB(255, 237, 212)
#define COLOR_RED           RGB(214, 52, 52)
#define COLOR_WHITE         RGB(255, 255, 255)
#define COLOR_TEXT          RGB(30, 41, 59)
#define COLOR_GRAY          RGB(100, 112, 130)
#define COLOR_SIDEBAR_TEXT  RGB(190, 205, 235)
#define COLOR_ADMIN_MODE    RGB(255, 196, 120)

#define FONT_NORMAL  0
#define FONT_BOLD    1
#define FONT_TITLE   2

#define EDIT_TEXT      0
#define EDIT_NUMBER    1
#define EDIT_PASSWORD  2

/* main.c - 권순욱 */
extern LibraryData g_data;
extern int g_is_admin;
extern int g_student_id;

void app_go_to_page(int page);
int  app_acting_student(HWND student_edit);

/* ui.c - 권순욱 */
void  ui_init(HWND main_window, HINSTANCE instance);
void  ui_free(void);
void  ui_create_sidebar(void);
void  ui_refresh_sidebar(void);
void  ui_show_page(int page);
int   ui_current_page(void);
HWND  ui_main_window(void);
HFONT ui_font(int font_kind);

HWND ui_label(int page, const wchar_t *text, int x, int y, int w, int h,
              int font_kind, COLORREF color);
HWND ui_edit(int page, int id, int x, int y, int w, int h, int kind);
HWND ui_button(int page, int id, const wchar_t *text, int x, int y, int w, int h);
HWND ui_color_button(int page, int id, int x, int y, int w, int h);
HWND ui_combo(int page, int id, int x, int y, int w, int h);
HWND ui_table(int page, int id, int x, int y, int w, int h);

void ui_set_label(HWND label, const wchar_t *text, COLORREF color);
void ui_show_result(HWND label, Result result, const wchar_t *success_text);
const wchar_t *ui_result_text(Result result);

void ui_table_add_column(HWND table, int column, const wchar_t *title, int width);
void ui_table_clear(HWND table);
int  ui_table_add_row(HWND table, const wchar_t *cells[], int cell_count);
int  ui_table_selected_row(HWND table);

void ui_utf8_to_wide(const char *utf8, wchar_t *wide, int wide_count);
void ui_wide_to_utf8(const wchar_t *wide, char *utf8, int utf8_count);
void ui_get_text(HWND edit, char *utf8, int utf8_count);
int  ui_get_number(HWND edit);
void ui_set_number(HWND edit, int number);
void ui_edit_limit(HWND edit, int max_chars);
void ui_student_text(int student_id, wchar_t *text, int text_count);
void ui_student_input_mode(HWND label, HWND edit);

void ui_paint_sidebar(HDC hdc);
void ui_fill_round_rect(HDC hdc, const RECT *rect, COLORREF back, COLORREF fill);
void ui_draw_text(HDC hdc, const wchar_t *text, RECT *rect, int font_kind,
                  COLORREF color, UINT format);
void ui_draw_box(const DRAWITEMSTRUCT *dis, COLORREF back, COLORREF fill,
                 COLORREF text_color, const wchar_t *text);
void ui_draw_menu_button(const DRAWITEMSTRUCT *dis);
LRESULT ui_static_color(HDC hdc, HWND control);

/* page_home.c - 권순욱 */
void home_create(void);
void home_refresh(void);
void home_command(int id, int code);
void home_draw(const DRAWITEMSTRUCT *dis);
void home_add_log(const wchar_t *text);
void home_set_notice(const wchar_t *text);

/* page_search.c - 송영준 */
void search_page_create(void);
void search_page_refresh(void);
void search_page_command(int id, int code);
void search_page_notify(const NMHDR *header);

/* page_loan.c - 유강훈 */
void loan_page_create(void);
void loan_page_refresh(void);
void loan_page_command(int id, int code);
void loan_page_set_book(int book_id);
void loan_page_reset(void);

/* page_seat.c - 류지언 */
void seat_page_create(void);
void seat_page_refresh(void);
void seat_page_command(int id, int code);
void seat_page_draw(const DRAWITEMSTRUCT *dis);
void seat_page_reset(void);

/* page_admin.c - 송영준 */
void admin_page_create(void);
void admin_page_refresh(void);
void admin_page_command(int id, int code);
void admin_page_focus_login(void);
void admin_page_timer(void);
void admin_logout(void);

/* page_student.c - 최민호 */
void student_page_create(void);
void student_page_refresh(void);
void student_page_command(int id, int code);
void student_page_focus_login(void);
void student_page_ask_login(void);
void student_logout(void);

#endif
