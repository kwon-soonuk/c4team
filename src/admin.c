/*
 * 파일: admin.c
 * 담당: 송영준
 * 내용: F7 관리자 로그인(시도 제한), 도서·학번·좌석 관리 규칙
 */

#include "library.h"
#include <string.h>
#include <ctype.h>

int is_valid_password(const char *password)
{
    int length = (int)strlen(password);
    int i;

    if (length < PASSWORD_MIN || length >= PASSWORD_LEN) {
        return 0;
    }
    for (i = 0; i < length; i++) {
        if (!isalnum((unsigned char)password[i])) {
            return 0;
        }
    }
    return 1;
}

int check_admin_password(const LibraryData *data, const char *input)
{
    char input_hash[HASH_HEX_LEN];

    if (strlen(input) >= PASSWORD_LEN) {
        return 0;
    }
    hash_password(input, data->admin_salt, input_hash);
    return same_hash(input_hash, data->admin_hash);
}

Result change_admin_password(LibraryData *data, const char *new_password)
{
    if (!is_valid_password(new_password)) {
        return ERR_PASSWORD;
    }
    make_salt(data->admin_salt);
    hash_password(new_password, data->admin_salt, data->admin_hash);
    return RESULT_OK;
}

int login_wait_seconds(const LoginGuard *guard, long long now)
{
    if (guard->locked_until > now) {
        return (int)(guard->locked_until - now);
    }
    return 0;
}

Result login_admin(const LibraryData *data, LoginGuard *guard, const char *input,
                   long long now, int *wait_seconds)
{
    *wait_seconds = login_wait_seconds(guard, now);
    if (*wait_seconds > 0) {
        return ERR_LOGIN_LOCKED;
    }

    return login_result(guard, check_admin_password(data, input), now, wait_seconds);
}

Result login_result(LoginGuard *guard, int password_ok, long long now, int *wait_seconds)
{
    if (password_ok) {
        guard->fail_count = 0;
        guard->locked_until = 0;
        return RESULT_OK;
    }

    guard->fail_count++;
    if (guard->fail_count >= LOGIN_MAX_FAILS) {
        guard->locked_until = now + LOGIN_LOCK_SECONDS;
        *wait_seconds = LOGIN_LOCK_SECONDS;
        return ERR_LOGIN_LOCKED;
    }
    return ERR_LOGIN_FAILED;
}

static int is_valid_text(const char *text, int max_len)
{
    int length = (int)strlen(text);

    if (length == 0 || length >= max_len || text[0] == ' ') {
        return 0;
    }
    if (strchr(text, ',') != NULL) {
        return 0;
    }
    return 1;
}

Result admin_add_book(LibraryData *data, int book_id, const char *title, const char *author)
{
    Book book;

    if (book_id <= 0 || !is_valid_text(title, TITLE_LEN) || !is_valid_text(author, AUTHOR_LEN)) {
        return ERR_INPUT;
    }
    if (find_book_index(data->books, data->book_count, book_id) != -1) {
        return ERR_DUPLICATE;
    }

    book.id = book_id;
    strcpy(book.title, title);
    strcpy(book.author, author);
    book.state = BOOK_AVAILABLE;
    book.borrower_id = 0;
    return add_book(data, &book);
}

Result admin_remove_book(LibraryData *data, int book_id)
{
    int index = find_book_index(data->books, data->book_count, book_id);
    int i;

    if (index == -1) {
        return ERR_BOOK_NOT_FOUND;
    }
    if (data->books[index].state == BOOK_BORROWED) {
        return ERR_IN_USE;
    }

    for (i = index; i < data->book_count - 1; i++) {
        data->books[i] = data->books[i + 1];
    }
    data->book_count--;
    return RESULT_OK;
}

Result admin_return_book(LibraryData *data, int book_id)
{
    int index = find_book_index(data->books, data->book_count, book_id);

    if (index == -1) {
        return ERR_BOOK_NOT_FOUND;
    }
    if (data->books[index].state != BOOK_BORROWED) {
        return ERR_NOT_BORROWED;
    }
    data->books[index].state = BOOK_AVAILABLE;
    data->books[index].borrower_id = 0;
    return RESULT_OK;
}

int find_user_seat(const LibraryData *data, int student_id)
{
    int i;

    for (i = 0; i < SEAT_COUNT; i++) {
        if (data->seats[i].state == SEAT_RESERVED && data->seats[i].reserver_id == student_id) {
            return data->seats[i].number;
        }
    }
    return 0;
}

static int has_time_slot(const LibraryData *data, int student_id)
{
    int i, j;

    for (i = 0; i < SEAT_COUNT; i++) {
        for (j = 0; j < data->seats[i].slot_count; j++) {
            if (data->seats[i].slots[j].student_id == student_id) {
                return 1;
            }
        }
    }
    return 0;
}

Result admin_add_user(LibraryData *data, int student_id, char temp_password[TEMP_PASSWORD_LEN])
{
    if (student_id < STUDENT_ID_MIN || student_id > STUDENT_ID_MAX) {
        return ERR_INPUT;
    }
    if (is_registered(data->users, data->user_count, student_id)) {
        return ERR_DUPLICATE;
    }
    if (data->user_count >= MAX_USERS) {
        return ERR_FULL;
    }
    data->users[data->user_count].id = student_id;
    make_temp_password(temp_password);
    set_user_password(&data->users[data->user_count], temp_password, 1);
    data->user_count++;
    return RESULT_OK;
}

Result admin_reset_password(LibraryData *data, int student_id,
                            char temp_password[TEMP_PASSWORD_LEN])
{
    int index = find_user_index(data->users, data->user_count, student_id);

    if (index == -1) {
        return ERR_NOT_REGISTERED;
    }
    make_temp_password(temp_password);
    set_user_password(&data->users[index], temp_password, 1);
    return RESULT_OK;
}

Result admin_remove_user(LibraryData *data, int student_id)
{
    int index = find_user_index(data->users, data->user_count, student_id);
    int i;

    if (index == -1) {
        return ERR_NOT_REGISTERED;
    }
    if (count_student_loans(data->books, data->book_count, student_id) > 0
        || find_user_seat(data, student_id) != 0
        || has_time_slot(data, student_id)) {
        return ERR_IN_USE;
    }

    for (i = index; i < data->user_count - 1; i++) {
        data->users[i] = data->users[i + 1];
    }
    data->user_count--;
    return RESULT_OK;
}

Result admin_clear_seat(LibraryData *data, int seat_number)
{
    Seat *seat;

    if (seat_number < 1 || seat_number > SEAT_COUNT) {
        return ERR_SEAT_NOT_FOUND;
    }
    seat = &data->seats[seat_number - 1];
    if (seat->state != SEAT_RESERVED) {
        return ERR_NOT_RESERVED;
    }
    seat->state = SEAT_EMPTY;
    seat->reserver_id = 0;
    return RESULT_OK;
}

void admin_close_day(LibraryData *data)
{
    int i;

    for (i = 0; i < SEAT_COUNT; i++) {
        data->seats[i].state = SEAT_EMPTY;
        data->seats[i].reserver_id = 0;
        data->seats[i].slot_count = 0;
    }
}
