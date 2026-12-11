/*
 * 파일: main.c
 * 담당: 권순욱
 * 내용: 프로그램 시작점(WinMain), 메시지 처리, 화면 이동, 자동 로그아웃
 */

#include "library.h"
#include "ui.h"
#include <wchar.h>

LibraryData g_data;
int g_is_admin = 0;
int g_student_id = 0;

static DWORD g_last_input = 0;

void app_go_to_page(int page)
{
    if (page == PAGE_ADMIN && !g_is_admin) {
        page = PAGE_LOGIN;
    }
    if (page == PAGE_STUDENT && g_student_id == 0) {
        page = PAGE_STUDENT_LOGIN;
    }
    if (g_student_id != 0 && must_change_password(&g_data, g_student_id)) {
        page = PAGE_STUDENT;
    }

    ui_show_page(page);

    if (page == PAGE_HOME) {
        home_refresh();
    } else if (page == PAGE_SEARCH) {
        search_page_refresh();
    } else if (page == PAGE_LOAN) {
        loan_page_refresh();
    } else if (page == PAGE_SEAT) {
        seat_page_refresh();
    } else if (page == PAGE_ADMIN || page == PAGE_LOGIN) {
        admin_page_refresh();
    } else if (page == PAGE_STUDENT || page == PAGE_STUDENT_LOGIN) {
        student_page_refresh();
    }

    if (page == PAGE_LOGIN) {
        admin_page_focus_login();
    } else if (page == PAGE_STUDENT_LOGIN) {
        student_page_focus_login();
    }
}

int app_acting_student(HWND student_edit)
{
    if (g_is_admin) {
        return ui_get_number(student_edit);
    }
    if (g_student_id != 0) {
        return g_student_id;
    }
    student_page_ask_login();
    return -1;
}

static void check_idle_logout(void)
{
    DWORD idle_seconds = (GetTickCount() - g_last_input) / 1000;

    if (g_student_id != 0 && idle_seconds >= AUTO_LOGOUT_SECONDS) {
        student_logout();
        home_set_notice(L"오랫동안 사용하지 않아 자동으로 로그아웃했습니다");
        app_go_to_page(PAGE_HOME);
    }
}

static int require_admin(HWND hwnd)
{
    if (g_is_admin) {
        return 1;
    }
    MessageBoxW(hwnd, L"프로그램 종료는 관리자만 할 수 있습니다.\n관리자 로그인 화면으로 이동합니다.",
                L"관리자 전용", MB_OK | MB_ICONINFORMATION);
    app_go_to_page(PAGE_LOGIN);
    return 0;
}

static void save_and_exit(HWND hwnd)
{
    if (save_all(&g_data) == RESULT_OK) {
        MessageBoxW(hwnd, L"data 폴더에 저장했습니다.\n다음에 실행하면 지금 상태 그대로 불러옵니다.",
                    L"저장 완료", MB_OK | MB_ICONINFORMATION);
        DestroyWindow(hwnd);
    } else {
        MessageBoxW(hwnd, L"저장에 실패했습니다.\n홈 화면으로 돌아갑니다.",
                    L"저장 실패", MB_OK | MB_ICONERROR);
        app_go_to_page(PAGE_HOME);
    }
}

static void ask_before_close(HWND hwnd)
{
    int answer = MessageBoxW(hwnd, L"종료하기 전에 저장할까요?", L"종료",
                             MB_YESNOCANCEL | MB_ICONQUESTION);

    if (answer == IDYES) {
        save_and_exit(hwnd);
    } else if (answer == IDNO) {
        DestroyWindow(hwnd);
    }
}

static void on_enter_key(void)
{
    if (ui_current_page() == PAGE_SEARCH) {
        search_page_command(ID_SEARCH_BUTTON, BN_CLICKED);
    } else if (ui_current_page() == PAGE_LOGIN) {
        admin_page_command(ID_LOGIN_BUTTON, BN_CLICKED);
    } else if (ui_current_page() == PAGE_STUDENT_LOGIN) {
        student_page_command(ID_STUDENT_LOGIN, BN_CLICKED);
    } else if (ui_current_page() == PAGE_STUDENT) {
        student_page_command(ID_STUDENT_PW_CHANGE, BN_CLICKED);
    }
}

static void on_command(HWND hwnd, int id, int code)
{
    if (id == IDOK) {
        on_enter_key();
    } else if (id >= ID_MENU_HOME && id <= ID_MENU_ADMIN) {
        app_go_to_page(id - ID_MENU_HOME);   /* 메뉴 ID - 10 = 화면 번호 */
    } else if (id == ID_MENU_EXIT) {
        if (require_admin(hwnd)) {
            save_and_exit(hwnd);
        }
    } else if (id >= 100 && id < 200) {
        home_command(id, code);
    } else if (id >= 200 && id < 300) {
        search_page_command(id, code);
    } else if (id >= 300 && id < 400) {
        loan_page_command(id, code);
    } else if (id >= 400 && id < 500) {
        seat_page_command(id, code);
    } else if (id >= 500 && id < 600) {
        admin_page_command(id, code);
    } else if (id >= 600 && id < 700) {
        student_page_command(id, code);
    }
}

static void on_draw_item(const DRAWITEMSTRUCT *dis)
{
    int id = (int)dis->CtlID;

    if (id >= ID_MENU_HOME && id <= ID_MENU_EXIT) {
        ui_draw_menu_button(dis);
    } else if (id >= ID_HOME_TILE_SEARCH && id <= ID_HOME_TILE_SEAT) {
        home_draw(dis);
    } else if (id >= ID_SEAT_FIRST && id <= ID_SEAT_LAST) {
        seat_page_draw(dis);
    }
}

static LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_COMMAND:
        on_command(hwnd, LOWORD(wParam), HIWORD(wParam));
        return 0;

    case WM_NOTIFY:
        search_page_notify((const NMHDR *)lParam);
        return 0;

    case WM_DRAWITEM:
        on_draw_item((const DRAWITEMSTRUCT *)lParam);
        return TRUE;

    case WM_CTLCOLORSTATIC:
        return ui_static_color((HDC)wParam, (HWND)lParam);

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        ui_paint_sidebar(hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_TIMER:
        if (wParam == TIMER_LOGIN_LOCK) {
            admin_page_timer();
        } else if (wParam == TIMER_IDLE) {
            check_idle_logout();
        }
        return 0;

    case WM_CLOSE:
        if (require_admin(hwnd)) {
            ask_before_close(hwnd);
        }
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static int data_folder_exists(void)
{
    return GetFileAttributesW(L"data") != INVALID_FILE_ATTRIBUTES;
}

static void find_data_folder(void)
{
    wchar_t exe_folder[MAX_PATH];
    wchar_t *last_slash;
    int i;

    if (data_folder_exists()) {
        return;
    }

    GetModuleFileNameW(NULL, exe_folder, MAX_PATH);
    last_slash = wcsrchr(exe_folder, L'\\');
    if (last_slash == NULL) {
        return;
    }
    *last_slash = L'\0';

    SetCurrentDirectoryW(exe_folder);
    for (i = 0; i < 3; i++) {
        if (data_folder_exists()) {
            return;
        }
        SetCurrentDirectoryW(L"..");
    }
    SetCurrentDirectoryW(exe_folder);
}

int WINAPI WinMain(_In_ HINSTANCE instance, _In_opt_ HINSTANCE prev_instance,
                   _In_ LPSTR command_line, _In_ int show_command)
{
    WNDCLASSW wc = {0};
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT rect = { 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT };
    int width, height, x, y;
    HWND hwnd;
    MSG msg;
    Result load_result;

    (void)prev_instance;
    (void)command_line;

    find_data_folder();
    load_result = load_all(&g_data);

    wc.lpfnWndProc = window_proc;
    wc.hInstance = instance;
    wc.lpszClassName = L"LibraryProgramWindow";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
    RegisterClassW(&wc);

    AdjustWindowRect(&rect, style, FALSE);
    width = rect.right - rect.left;
    height = rect.bottom - rect.top;
    x = (GetSystemMetrics(SM_CXSCREEN) - width) / 2;
    y = (GetSystemMetrics(SM_CYSCREEN) - height) / 3;
    if (x < 0) {
        x = 0;
    }
    if (y < 0) {
        y = 0;
    }
    hwnd = CreateWindowW(L"LibraryProgramWindow", L"도서관 관리 프로그램 - 4팀", style,
                         x, y, width, height, NULL, NULL, instance, NULL);
    if (hwnd == NULL) {
        free_all(&g_data);
        return 1;
    }

    ui_init(hwnd, instance);
    ui_create_sidebar();
    home_create();
    search_page_create();
    loan_page_create();
    seat_page_create();
    student_page_create();
    admin_page_create();

    if (load_result == RESULT_OK) {
        home_add_log(L"data 폴더의 저장 파일을 불러왔습니다");
    } else {
        home_add_log(L"저장 파일이 없어 초기 데이터로 시작했습니다");
    }
    app_go_to_page(PAGE_HOME);

    ShowWindow(hwnd, show_command);
    UpdateWindow(hwnd);

    g_last_input = GetTickCount();
    SetTimer(hwnd, TIMER_IDLE, 1000, NULL);

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (msg.message == WM_KEYDOWN || msg.message == WM_LBUTTONDOWN
            || msg.message == WM_MOUSEWHEEL) {
            g_last_input = GetTickCount();
        }
        if (!IsDialogMessageW(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    ui_free();
    free_all(&g_data);
    return 0;
}
