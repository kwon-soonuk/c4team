/*
 * 파일: page_admin.c
 * 담당: 송영준
 * 내용: F7 관리자 로그인 화면, 관리자 화면
 */

#include "library.h"
#include "ui.h"
#include <stdio.h>
#include <time.h>

#define MAX_SLOT_ROWS (SEAT_COUNT * MAX_TIME_SLOTS)

#define LEFT_WIDTH   390
#define RIGHT_X      (CONTENT_X + 420)
#define RIGHT_WIDTH  (CONTENT_WIDTH - 420)

static HWND g_login_edit;
static HWND g_login_button;
static HWND g_login_result;
static LoginGuard g_login_guard = { 0, 0 };

static HWND g_book_id_edit;
static HWND g_title_edit;
static HWND g_author_edit;
static HWND g_student_edit;
static HWND g_seat_edit;
static HWND g_password_edit;
static HWND g_result_label;
static HWND g_user_table;
static HWND g_summary_label;
static HWND g_slot_table;
static int g_slot_seat[MAX_SLOT_ROWS];
static int g_slot_start[MAX_SLOT_ROWS];
static int g_slot_student[MAX_SLOT_ROWS];
static int g_slot_row_count = 0;

static void show_lock_message(int wait_seconds)
{
    wchar_t text[80];

    swprintf(text, 80, L"%d번 이상 틀렸습니다. %d초 뒤에 다시 시도할 수 있습니다",
             LOGIN_MAX_FAILS, wait_seconds);
    ui_set_label(g_login_result, text, COLOR_RED);
}

static void start_lock(int wait_seconds)
{
    EnableWindow(g_login_edit, FALSE);
    EnableWindow(g_login_button, FALSE);
    show_lock_message(wait_seconds);
    SetTimer(ui_main_window(), TIMER_LOGIN_LOCK, 1000, NULL);
}

void admin_page_timer(void)
{
    int wait_seconds = login_wait_seconds(&g_login_guard, (long long)time(NULL));

    if (wait_seconds > 0) {
        show_lock_message(wait_seconds);
        return;
    }
    KillTimer(ui_main_window(), TIMER_LOGIN_LOCK);
    EnableWindow(g_login_edit, TRUE);
    EnableWindow(g_login_button, TRUE);
    ui_set_label(g_login_result, L"다시 로그인할 수 있습니다", COLOR_GRAY);
    if (ui_current_page() == PAGE_LOGIN) {
        SetFocus(g_login_edit);
    }
}

static void do_login(void)
{
    char password[PASSWORD_LEN];
    wchar_t text[80];
    int wait_seconds = 0;
    Result result;

    ui_get_text(g_login_edit, password, PASSWORD_LEN);
    SetWindowTextW(g_login_edit, L"");

    result = login_admin(&g_data, &g_login_guard, password, (long long)time(NULL),
                         &wait_seconds);

    if (result == RESULT_OK) {
        student_logout();
        g_is_admin = 1;
        append_admin_log("로그인 성공");
        ui_set_label(g_login_result, L"", COLOR_TEXT);
        ui_set_label(g_result_label, L"관리자 모드로 로그인했습니다", COLOR_GREEN);
        ui_refresh_sidebar();
        app_go_to_page(PAGE_ADMIN);
    } else if (result == ERR_LOGIN_LOCKED) {
        append_admin_log("로그인 실패 - 여러 번 틀려서 잠금");
        start_lock(wait_seconds);
    } else {
        append_admin_log("로그인 실패");
        swprintf(text, 80, L"비밀번호가 틀렸습니다 (%d번 중 %d번째)", LOGIN_MAX_FAILS,
                 g_login_guard.fail_count);
        ui_set_label(g_login_result, text, COLOR_RED);
    }
}

void admin_logout(void)
{
    if (!g_is_admin) {
        return;
    }
    g_is_admin = 0;
    append_admin_log("로그아웃");

    SetWindowTextW(g_book_id_edit, L"");
    SetWindowTextW(g_title_edit, L"");
    SetWindowTextW(g_author_edit, L"");
    SetWindowTextW(g_student_edit, L"");
    SetWindowTextW(g_seat_edit, L"");
    SetWindowTextW(g_password_edit, L"");
    ui_set_label(g_result_label, L"", COLOR_TEXT);
    loan_page_reset();
    seat_page_reset();
    ui_refresh_sidebar();
}

static void finish(Result result, const wchar_t *success_text)
{
    ui_show_result(g_result_label, result, success_text);
    if (result == RESULT_OK) {
        home_add_log(success_text);
    }
    admin_page_refresh();
}

static void do_save(void)
{
    Result result = save_all(&g_data);

    ui_show_result(g_result_label, result, L"data 폴더에 저장했습니다");
}

static void do_add_book(void)
{
    char title[TITLE_LEN];
    char author[AUTHOR_LEN];
    int book_id = ui_get_number(g_book_id_edit);
    wchar_t text[100];
    Result result;

    ui_get_text(g_title_edit, title, TITLE_LEN);
    ui_get_text(g_author_edit, author, AUTHOR_LEN);
    result = admin_add_book(&g_data, book_id, title, author);

    swprintf(text, 100, L"[관리자] 도서 추가: %d번", book_id);
    finish(result, text);
    if (result == RESULT_OK) {
        SetWindowTextW(g_book_id_edit, L"");
        SetWindowTextW(g_title_edit, L"");
        SetWindowTextW(g_author_edit, L"");
    }
}

static void do_remove_book(void)
{
    int book_id = ui_get_number(g_book_id_edit);
    wchar_t text[100];

    swprintf(text, 100, L"[관리자] 도서 삭제: %d번", book_id);
    finish(admin_remove_book(&g_data, book_id), text);
}

static void do_return_book(void)
{
    int book_id = ui_get_number(g_book_id_edit);
    wchar_t text[100];

    swprintf(text, 100, L"[관리자] 반납 처리: %d번 도서", book_id);
    finish(admin_return_book(&g_data, book_id), text);
}

static void show_temp_password(int student_id, const char *temp_password)
{
    wchar_t wide_password[TEMP_PASSWORD_LEN];
    wchar_t text[200];

    ui_utf8_to_wide(temp_password, wide_password, TEMP_PASSWORD_LEN);
    swprintf(text, 200,
             L"학번: %d\n임시 비밀번호: %ls\n\n학생에게 전달하세요. 이 창을 닫으면 다시 볼 수 없습니다.\n"
             L"학생은 이 비밀번호로 로그인한 뒤 새 비밀번호로 바꿔야 합니다.",
             student_id, wide_password);
    MessageBoxW(ui_main_window(), text, L"임시 비밀번호 발급", MB_OK | MB_ICONINFORMATION);
}

static void do_add_user(void)
{
    int student_id = ui_get_number(g_student_edit);
    char temp_password[TEMP_PASSWORD_LEN];
    wchar_t text[100];
    Result result = admin_add_user(&g_data, student_id, temp_password);

    swprintf(text, 100, L"[관리자] 학번 등록: %d", student_id);
    finish(result, text);
    if (result == RESULT_OK) {
        SetWindowTextW(g_student_edit, L"");
        show_temp_password(student_id, temp_password);
    }
}

static void do_remove_user(void)
{
    int student_id = ui_get_number(g_student_edit);
    wchar_t text[100];

    swprintf(text, 100, L"[관리자] 학번 삭제: %d", student_id);
    finish(admin_remove_user(&g_data, student_id), text);
}

static void do_reset_password(void)
{
    int student_id = ui_get_number(g_student_edit);
    char temp_password[TEMP_PASSWORD_LEN];
    wchar_t text[100];
    Result result = admin_reset_password(&g_data, student_id, temp_password);

    swprintf(text, 100, L"[관리자] 비밀번호 초기화: %d", student_id);
    finish(result, text);
    if (result == RESULT_OK) {
        SetWindowTextW(g_student_edit, L"");
        show_temp_password(student_id, temp_password);
    }
}

static void do_clear_seat(void)
{
    int seat_number = ui_get_number(g_seat_edit);
    wchar_t text[100];

    swprintf(text, 100, L"[관리자] 좌석 비우기: %02d번", seat_number);
    finish(admin_clear_seat(&g_data, seat_number), text);
}

static void do_close_day(void)
{
    int answer = MessageBoxW(ui_main_window(),
                             L"모든 좌석 예약과 시간대 예약을 비웁니다.\n(도서 대출은 그대로 둡니다) 계속할까요?",
                             L"하루 마감", MB_YESNO | MB_ICONQUESTION);

    if (answer == IDYES) {
        admin_close_day(&g_data);
        finish(RESULT_OK, L"[관리자] 하루 마감: 모든 좌석 예약을 비웠습니다");
    }
}

static void do_cancel_slot(void)
{
    int row = ui_table_selected_row(g_slot_table);
    wchar_t text[100];
    Result result;

    if (row < 0 || row >= g_slot_row_count) {
        ui_set_label(g_result_label, L"먼저 시간대 예약 현황 표에서 취소할 예약을 고르세요", COLOR_RED);
        return;
    }
    result = cancel_time_slot(&g_data.seats[g_slot_seat[row] - 1], g_slot_start[row],
                              g_slot_student[row]);

    swprintf(text, 100, L"[관리자] 시간대 예약 취소: %02d번 좌석 %d시", g_slot_seat[row],
             g_slot_start[row]);
    finish(result, text);
}

static void do_change_password(void)
{
    char password[PASSWORD_LEN];
    Result result;

    ui_get_text(g_password_edit, password, PASSWORD_LEN);
    SetWindowTextW(g_password_edit, L"");
    result = change_admin_password(&g_data, password);

    ui_show_result(g_result_label, result,
                   L"비밀번호를 바꿨습니다 (저장해야 다음 실행에도 적용돼요)");
}

static void create_login_page(void)
{
    ui_label(PAGE_LOGIN, L"관리자 로그인", CONTENT_X, 28, 400, 40, FONT_TITLE, COLOR_TEXT);
    ui_label(PAGE_LOGIN, L"도서·학번·좌석 관리와 저장 후 종료는 관리자(조교·근로학생)만 할 수 있어요",
             CONTENT_X, 76, CONTENT_WIDTH, 24, FONT_NORMAL, COLOR_GRAY);

    ui_label(PAGE_LOGIN, L"관리자 비밀번호", CONTENT_X, 126, 300, 22, FONT_BOLD, COLOR_GRAY);
    g_login_edit = ui_edit(PAGE_LOGIN, ID_LOGIN_EDIT, CONTENT_X, 150, 300, 32, EDIT_PASSWORD);
    g_login_button = ui_button(PAGE_LOGIN, ID_LOGIN_BUTTON, L"로그인", CONTENT_X + 315, 150, 130,
                               32);
    g_login_result = ui_label(PAGE_LOGIN, L"", CONTENT_X, 196, CONTENT_WIDTH, 24, FONT_BOLD,
                              COLOR_TEXT);

    ui_label(PAGE_LOGIN, L"학생은 왼쪽 메뉴의 [학생 로그인]에서 학번과 비밀번호로 로그인하세요",
             CONTENT_X, 250, CONTENT_WIDTH, 24, FONT_NORMAL, COLOR_GRAY);
    ui_label(PAGE_LOGIN, L"비밀번호를 5번 연속으로 틀리면 10초 동안 로그인할 수 없고, 로그인 기록은 파일에 남아요",
             CONTENT_X, 278, CONTENT_WIDTH, 24, FONT_NORMAL, COLOR_GRAY);
}

static void create_admin_page(void)
{
    ui_label(PAGE_ADMIN, L"관리자", CONTENT_X, 28, 300, 40, FONT_TITLE, COLOR_TEXT);
    ui_button(PAGE_ADMIN, ID_ADMIN_SAVE, L"지금 저장", CONTENT_X + 516, 32, 120, 34);
    ui_button(PAGE_ADMIN, ID_ADMIN_LOGOUT, L"로그아웃", CONTENT_X + 650, 32, 120, 34);
    ui_label(PAGE_ADMIN, L"바꾼 내용은 [지금 저장]이나 [저장 후 종료]를 눌러야 파일에 남아요",
             CONTENT_X, 76, CONTENT_WIDTH, 24, FONT_NORMAL, COLOR_GRAY);

    ui_label(PAGE_ADMIN, L"도서 관리 (삭제와 반납은 번호만 입력)", CONTENT_X, 112, LEFT_WIDTH, 22,
             FONT_BOLD, COLOR_TEXT);
    ui_label(PAGE_ADMIN, L"번호", CONTENT_X, 138, 80, 20, FONT_NORMAL, COLOR_GRAY);
    ui_label(PAGE_ADMIN, L"제목", CONTENT_X + 90, 138, 180, 20, FONT_NORMAL, COLOR_GRAY);
    ui_label(PAGE_ADMIN, L"저자", CONTENT_X + 280, 138, 110, 20, FONT_NORMAL, COLOR_GRAY);
    g_book_id_edit = ui_edit(PAGE_ADMIN, ID_ADMIN_BOOK_ID, CONTENT_X, 160, 80, 30, EDIT_NUMBER);
    g_title_edit = ui_edit(PAGE_ADMIN, ID_ADMIN_TITLE, CONTENT_X + 90, 160, 180, 30, EDIT_TEXT);
    g_author_edit = ui_edit(PAGE_ADMIN, ID_ADMIN_AUTHOR, CONTENT_X + 280, 160, 110, 30, EDIT_TEXT);
    ui_edit_limit(g_title_edit, (TITLE_LEN - 1) / 3);
    ui_edit_limit(g_author_edit, (AUTHOR_LEN - 1) / 3);
    ui_button(PAGE_ADMIN, ID_ADMIN_BOOK_ADD, L"도서 추가", CONTENT_X, 200, 122, 34);
    ui_button(PAGE_ADMIN, ID_ADMIN_BOOK_REMOVE, L"도서 삭제", CONTENT_X + 134, 200, 122, 34);
    ui_button(PAGE_ADMIN, ID_ADMIN_BOOK_RETURN, L"관리자 반납", CONTENT_X + 268, 200, 122, 34);

    ui_label(PAGE_ADMIN, L"학생 계정 (학번 8자리, 등록하면 임시 비밀번호 발급)", CONTENT_X, 252,
             LEFT_WIDTH, 22, FONT_BOLD, COLOR_TEXT);
    g_student_edit = ui_edit(PAGE_ADMIN, ID_ADMIN_STUDENT, CONTENT_X, 278, 100, 32, EDIT_NUMBER);
    ui_button(PAGE_ADMIN, ID_ADMIN_USER_ADD, L"학번 등록", CONTENT_X + 108, 278, 90, 32);
    ui_button(PAGE_ADMIN, ID_ADMIN_USER_REMOVE, L"학번 삭제", CONTENT_X + 204, 278, 90, 32);
    ui_button(PAGE_ADMIN, ID_ADMIN_USER_RESET, L"비번 초기화", CONTENT_X + 300, 278, 90, 32);

    ui_label(PAGE_ADMIN, L"좌석 관리 (좌석 번호 1~12)", CONTENT_X, 328, LEFT_WIDTH, 22, FONT_BOLD,
             COLOR_TEXT);
    g_seat_edit = ui_edit(PAGE_ADMIN, ID_ADMIN_SEAT, CONTENT_X, 354, 140, 32, EDIT_NUMBER);
    ui_button(PAGE_ADMIN, ID_ADMIN_SEAT_CLEAR, L"좌석 비우기", CONTENT_X + 154, 354, 112, 32);
    ui_button(PAGE_ADMIN, ID_ADMIN_CLOSE_DAY, L"하루 마감", CONTENT_X + 278, 354, 112, 32);

    ui_label(PAGE_ADMIN, L"비밀번호 변경 (영문·숫자 4~20글자)", CONTENT_X, 404, LEFT_WIDTH, 22,
             FONT_BOLD, COLOR_TEXT);
    g_password_edit = ui_edit(PAGE_ADMIN, ID_ADMIN_PASSWORD, CONTENT_X, 430, 266, 32,
                              EDIT_PASSWORD);
    ui_button(PAGE_ADMIN, ID_ADMIN_PW_CHANGE, L"변경", CONTENT_X + 278, 430, 112, 32);

    g_result_label = ui_label(PAGE_ADMIN, L"", CONTENT_X, 482, LEFT_WIDTH, 70, FONT_BOLD,
                              COLOR_TEXT);

    ui_label(PAGE_ADMIN, L"등록 학번 현황", RIGHT_X, 112, RIGHT_WIDTH, 22, FONT_BOLD, COLOR_TEXT);
    g_user_table = ui_table(PAGE_ADMIN, ID_ADMIN_USER_TABLE, RIGHT_X, 138, RIGHT_WIDTH, 176);
    ui_table_add_column(g_user_table, 0, L"학번", 100);
    ui_table_add_column(g_user_table, 1, L"대출", 60);
    ui_table_add_column(g_user_table, 2, L"좌석", 60);
    ui_table_add_column(g_user_table, 3, L"비밀번호", 90);

    ui_label(PAGE_ADMIN, L"시간대 예약 현황 (줄을 고르고 취소)", RIGHT_X, 328, RIGHT_WIDTH, 22,
             FONT_BOLD, COLOR_TEXT);
    g_slot_table = ui_table(PAGE_ADMIN, ID_ADMIN_SLOT_TABLE, RIGHT_X, 354, RIGHT_WIDTH, 160);
    ui_table_add_column(g_slot_table, 0, L"좌석", 60);
    ui_table_add_column(g_slot_table, 1, L"시간", 110);
    ui_table_add_column(g_slot_table, 2, L"학번", 120);
    ui_button(PAGE_ADMIN, ID_ADMIN_SLOT_CANCEL, L"선택한 예약 취소", RIGHT_X, 522, 170, 32);

    g_summary_label = ui_label(PAGE_ADMIN, L"", RIGHT_X, 566, RIGHT_WIDTH, 48, FONT_NORMAL,
                               COLOR_GRAY);
}

void admin_page_create(void)
{
    create_login_page();
    create_admin_page();
}

static void fill_slot_table(void)
{
    int i, j;

    ui_table_clear(g_slot_table);
    g_slot_row_count = 0;
    for (i = 0; i < SEAT_COUNT; i++) {
        const Seat *seat = &g_data.seats[i];

        for (j = 0; j < seat->slot_count && g_slot_row_count < MAX_SLOT_ROWS; j++) {
            wchar_t seat_text[12];
            wchar_t time_text[24];
            wchar_t student_text[16];
            const wchar_t *cells[3];

            swprintf(seat_text, 12, L"%02d번", seat->number);
            swprintf(time_text, 24, L"%d시 ~ %d시", seat->slots[j].start_hour,
                     seat->slots[j].end_hour);
            swprintf(student_text, 16, L"%d", seat->slots[j].student_id);
            cells[0] = seat_text;
            cells[1] = time_text;
            cells[2] = student_text;
            ui_table_add_row(g_slot_table, cells, 3);

            g_slot_seat[g_slot_row_count] = seat->number;
            g_slot_start[g_slot_row_count] = seat->slots[j].start_hour;
            g_slot_student[g_slot_row_count] = seat->slots[j].student_id;
            g_slot_row_count++;
        }
    }
}

void admin_page_refresh(void)
{
    wchar_t summary[120];
    int i;

    fill_slot_table();

    ui_table_clear(g_user_table);
    for (i = 0; i < g_data.user_count; i++) {
        int student_id = g_data.users[i].id;
        int seat_number = find_user_seat(&g_data, student_id);
        wchar_t id_text[12];
        wchar_t book_text[12];
        wchar_t seat_text[12];
        const wchar_t *cells[4];

        swprintf(id_text, 12, L"%d", student_id);
        swprintf(book_text, 12, L"%d권",
                 count_student_loans(g_data.books, g_data.book_count, student_id));
        if (seat_number == 0) {
            swprintf(seat_text, 12, L"-");
        } else {
            swprintf(seat_text, 12, L"%02d번", seat_number);
        }
        cells[0] = id_text;
        cells[1] = book_text;
        cells[2] = seat_text;
        if (g_data.users[i].must_change) {
            cells[3] = L"임시";
        } else {
            cells[3] = L"변경함";
        }
        ui_table_add_row(g_user_table, cells, 4);
    }

    swprintf(summary, 120, L"등록 학번 %d명 · 도서 %d권\n도서 배열 크기 %d칸 (꽉 차면 2배로 늘어남)",
             g_data.user_count, g_data.book_count, g_data.book_capacity);
    ui_set_label(g_summary_label, summary, COLOR_GRAY);
}

void admin_page_focus_login(void)
{
    SetWindowTextW(g_login_edit, L"");
    SetFocus(g_login_edit);
}

void admin_page_command(int id, int code)
{
    if (code != BN_CLICKED) {
        return;
    }
    if (id == ID_LOGIN_BUTTON) {
        if (!g_is_admin) {
            do_login();
        }
        return;
    }
    if (!g_is_admin) {
        return;
    }

    if (id == ID_ADMIN_SAVE) {
        do_save();
    } else if (id == ID_ADMIN_LOGOUT) {
        admin_logout();
        app_go_to_page(PAGE_HOME);
    } else if (id == ID_ADMIN_BOOK_ADD) {
        do_add_book();
    } else if (id == ID_ADMIN_BOOK_REMOVE) {
        do_remove_book();
    } else if (id == ID_ADMIN_BOOK_RETURN) {
        do_return_book();
    } else if (id == ID_ADMIN_USER_ADD) {
        do_add_user();
    } else if (id == ID_ADMIN_USER_REMOVE) {
        do_remove_user();
    } else if (id == ID_ADMIN_USER_RESET) {
        do_reset_password();
    } else if (id == ID_ADMIN_SEAT_CLEAR) {
        do_clear_seat();
    } else if (id == ID_ADMIN_CLOSE_DAY) {
        do_close_day();
    } else if (id == ID_ADMIN_SLOT_CANCEL) {
        do_cancel_slot();
    } else if (id == ID_ADMIN_PW_CHANGE) {
        do_change_password();
    }
}
