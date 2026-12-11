/*
 * 파일: file.c
 * 담당: 최민호
 * 내용: F5 저장·불러오기, 도서 동적 배열
 */

#include "library.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <direct.h>

#define BOOKS_FILE "data/books.txt"
#define SEATS_FILE "data/seats.txt"
#define SLOTS_FILE "data/slots.txt"
#define USERS_FILE "data/users.txt"
#define ADMIN_FILE "data/admin.txt"
#define ADMIN_LOG_FILE "data/admin_log.txt"
#define LINE_LEN   256

Result add_book(LibraryData *data, const Book *book)
{
    if (data->book_count == data->book_capacity) {
        int new_capacity;
        Book *bigger;

        if (data->book_capacity == 0) {
            new_capacity = FIRST_CAPACITY;
        } else {
            new_capacity = data->book_capacity * 2;
        }

        bigger = (Book *)realloc(data->books, sizeof(Book) * new_capacity);
        if (bigger == NULL) {
            return ERR_MEMORY;   /* 실패해도 기존 배열은 그대로 남는다 */
        }
        data->books = bigger;
        data->book_capacity = new_capacity;
    }

    data->books[data->book_count] = *book;
    data->book_count++;
    return RESULT_OK;
}

void free_all(LibraryData *data)
{
    free(data->books);
    data->books = NULL;
    data->book_count = 0;
    data->book_capacity = 0;
}

static char *skip_bom(char *line)
{
    if ((unsigned char)line[0] == 0xEF && (unsigned char)line[1] == 0xBB
        && (unsigned char)line[2] == 0xBF) {
        return line + 3;
    }
    return line;
}

static Result load_books(LibraryData *data)
{
    FILE *fp = fopen(BOOKS_FILE, "r");
    char line[LINE_LEN];
    Book book;
    int state;

    if (fp == NULL) {
        return ERR_FILE;
    }
    while (fgets(line, LINE_LEN, fp) != NULL) {
        if (sscanf(skip_bom(line), "%d,%79[^,],%39[^,],%d,%d",
                   &book.id, book.title, book.author, &state, &book.borrower_id) == 5) {
            if (state == 1) {
                book.state = BOOK_BORROWED;
            } else {
                book.state = BOOK_AVAILABLE;
                book.borrower_id = 0;
            }
            if (find_book_index(data->books, data->book_count, book.id) != -1) {
                continue;
            }
            if (add_book(data, &book) != RESULT_OK) {
                break;
            }
        }
    }
    fclose(fp);
    return RESULT_OK;
}

static Result load_seats(LibraryData *data)
{
    FILE *fp = fopen(SEATS_FILE, "r");
    char line[LINE_LEN];
    int number, state, reserver_id;

    if (fp == NULL) {
        return ERR_FILE;
    }
    while (fgets(line, LINE_LEN, fp) != NULL) {
        if (sscanf(skip_bom(line), "%d,%d,%d", &number, &state, &reserver_id) == 3
            && number >= 1 && number <= SEAT_COUNT && state == 1) {
            data->seats[number - 1].state = SEAT_RESERVED;
            data->seats[number - 1].reserver_id = reserver_id;
        }
    }
    fclose(fp);
    return RESULT_OK;
}

static Result load_slots(LibraryData *data)
{
    FILE *fp = fopen(SLOTS_FILE, "r");
    char line[LINE_LEN];
    int number, start_hour, end_hour, student_id;

    if (fp == NULL) {
        return ERR_FILE;
    }
    while (fgets(line, LINE_LEN, fp) != NULL) {
        if (sscanf(skip_bom(line), "%d,%d,%d,%d", &number, &start_hour, &end_hour,
                   &student_id) == 4 && number >= 1 && number <= SEAT_COUNT
            && start_hour >= OPEN_HOUR && end_hour <= CLOSE_HOUR && start_hour < end_hour) {
            Seat *seat = &data->seats[number - 1];

            if (seat->slot_count < MAX_TIME_SLOTS) {
                seat->slots[seat->slot_count].start_hour = start_hour;
                seat->slots[seat->slot_count].end_hour = end_hour;
                seat->slots[seat->slot_count].student_id = student_id;
                seat->slot_count++;
            }
        }
    }
    fclose(fp);
    return RESULT_OK;
}

static void default_temp_password(int student_id, char password[TEMP_PASSWORD_LEN])
{
    int last4 = student_id % 10000;

    strcpy(password, "temp");
    password[4] = (char)('0' + last4 / 1000);
    password[5] = (char)('0' + last4 / 100 % 10);
    password[6] = (char)('0' + last4 / 10 % 10);
    password[7] = (char)('0' + last4 % 10);
    password[8] = '\0';
}

static Result load_users(LibraryData *data)
{
    FILE *fp = fopen(USERS_FILE, "r");
    char line[LINE_LEN];
    char salt[SALT_HEX_LEN];
    char hash[HASH_HEX_LEN];
    char password[PASSWORD_LEN];
    char temp_password[TEMP_PASSWORD_LEN];
    char *text;
    int student_id = 0;
    int must_change = 0;

    if (fp == NULL) {
        return ERR_FILE;
    }
    data->user_count = 0;
    while (data->user_count < MAX_USERS && fgets(line, LINE_LEN, fp) != NULL) {
        User *user = &data->users[data->user_count];

        text = skip_bom(line);
        if (sscanf(text, "%d,%d,%32[0-9a-f],%64[0-9a-f]", &student_id, &must_change, salt, hash) == 4
            && strlen(salt) == SALT_HEX_LEN - 1 && strlen(hash) == HASH_HEX_LEN - 1) {
            strcpy(user->salt, salt);
            strcpy(user->hash, hash);
            user->must_change = (must_change != 0);
        } else if (sscanf(text, "%d,%20s", &student_id, password) == 2
                   && is_valid_password(password)) {
            set_user_password(user, password, 1);
        } else if (sscanf(text, "%d", &student_id) == 1 && student_id > 0) {
            default_temp_password(student_id, temp_password);
            set_user_password(user, temp_password, 1);
        } else {
            continue;
        }
        if (student_id <= 0 || is_registered(data->users, data->user_count, student_id)) {
            continue;
        }
        user->id = student_id;
        data->user_count++;
    }
    fclose(fp);
    return RESULT_OK;
}

static void load_admin(LibraryData *data)
{
    FILE *fp = fopen(ADMIN_FILE, "r");
    char line[LINE_LEN];
    char name[20];
    char salt[SALT_HEX_LEN];
    char hash[HASH_HEX_LEN];
    char *text;
    int iterations;
    int loaded = 0;

    if (fp != NULL && fgets(line, LINE_LEN, fp) != NULL) {
        text = skip_bom(line);
        text[strcspn(text, "\r\n")] = '\0';

        if (sscanf(text, "%19[^,],%d,%32[0-9a-f],%64[0-9a-f]", name, &iterations, salt, hash) == 4
            && strcmp(name, HASH_NAME) == 0 && iterations == HASH_ITERATIONS
            && strlen(salt) == SALT_HEX_LEN - 1 && strlen(hash) == HASH_HEX_LEN - 1) {
            strcpy(data->admin_salt, salt);
            strcpy(data->admin_hash, hash);
            loaded = 1;
        } else if (is_valid_password(text)) {
            change_admin_password(data, text);
            loaded = 1;
        }
    }
    if (fp != NULL) {
        fclose(fp);
    }
    if (!loaded) {
        change_admin_password(data, DEFAULT_PASSWORD);
    }
}

static void init_seats(LibraryData *data)
{
    int i;

    for (i = 0; i < SEAT_COUNT; i++) {
        data->seats[i].number = i + 1;
        data->seats[i].state = SEAT_EMPTY;
        data->seats[i].reserver_id = 0;
        data->seats[i].slot_count = 0;
    }
}

static void set_default_books(LibraryData *data)
{
    Book defaults[] = {
        {101, "C언어 기초", "김코딩", BOOK_AVAILABLE, 0},
        {102, "C언어 실습", "이프로", BOOK_AVAILABLE, 0},
        {103, "자료구조 입문", "박자료", BOOK_AVAILABLE, 0},
        {104, "파이썬 첫걸음", "최파이", BOOK_AVAILABLE, 0},
        {105, "컴퓨터 구조", "정회로", BOOK_AVAILABLE, 0}
    };
    int count = (int)(sizeof(defaults) / sizeof(defaults[0]));
    int i;

    for (i = 0; i < count; i++) {
        add_book(data, &defaults[i]);
    }
}

static void set_default_users(LibraryData *data)
{
    int defaults[] = {20261234, 20261235, 20265678, 20251001, 20251002};
    int count = (int)(sizeof(defaults) / sizeof(defaults[0]));
    char temp_password[TEMP_PASSWORD_LEN];
    int i;

    data->user_count = 0;
    for (i = 0; i < count; i++) {
        data->users[i].id = defaults[i];
        default_temp_password(defaults[i], temp_password);
        set_user_password(&data->users[i], temp_password, 1);
        data->user_count++;
    }
}

Result load_all(LibraryData *data)
{
    Result result = RESULT_OK;

    init_seats(data);

    if (load_books(data) != RESULT_OK) {
        set_default_books(data);
        result = ERR_FILE;
    }
    if (load_users(data) != RESULT_OK) {
        set_default_users(data);
        result = ERR_FILE;
    }
    load_seats(data);
    load_slots(data);
    load_admin(data);
    return result;
}

static Result save_books(const LibraryData *data)
{
    FILE *fp = fopen(BOOKS_FILE, "w");
    int i;

    if (fp == NULL) {
        return ERR_FILE;
    }
    for (i = 0; i < data->book_count; i++) {
        const Book *book = &data->books[i];

        fprintf(fp, "%d,%s,%s,%d,%d\n", book->id, book->title, book->author,
                (int)book->state, book->borrower_id);
    }
    if (fclose(fp) != 0) {
        return ERR_FILE;
    }
    return RESULT_OK;
}

static Result save_seats(const LibraryData *data)
{
    FILE *fp = fopen(SEATS_FILE, "w");
    int i;

    if (fp == NULL) {
        return ERR_FILE;
    }
    for (i = 0; i < SEAT_COUNT; i++) {
        fprintf(fp, "%d,%d,%d\n", data->seats[i].number, (int)data->seats[i].state,
                data->seats[i].reserver_id);
    }
    if (fclose(fp) != 0) {
        return ERR_FILE;
    }
    return RESULT_OK;
}

static Result save_slots(const LibraryData *data)
{
    FILE *fp = fopen(SLOTS_FILE, "w");
    int i, j;

    if (fp == NULL) {
        return ERR_FILE;
    }
    for (i = 0; i < SEAT_COUNT; i++) {
        const Seat *seat = &data->seats[i];

        for (j = 0; j < seat->slot_count; j++) {
            fprintf(fp, "%d,%d,%d,%d\n", seat->number, seat->slots[j].start_hour,
                    seat->slots[j].end_hour, seat->slots[j].student_id);
        }
    }
    if (fclose(fp) != 0) {
        return ERR_FILE;
    }
    return RESULT_OK;
}

static Result save_users(const LibraryData *data)
{
    FILE *fp = fopen(USERS_FILE, "w");
    int i;

    if (fp == NULL) {
        return ERR_FILE;
    }
    for (i = 0; i < data->user_count; i++) {
        fprintf(fp, "%d,%d,%s,%s\n", data->users[i].id, data->users[i].must_change,
                data->users[i].salt, data->users[i].hash);
    }
    if (fclose(fp) != 0) {
        return ERR_FILE;
    }
    return RESULT_OK;
}

static Result save_admin(const LibraryData *data)
{
    FILE *fp = fopen(ADMIN_FILE, "w");

    if (fp == NULL) {
        return ERR_FILE;
    }
    fprintf(fp, "%s,%d,%s,%s\n", HASH_NAME, HASH_ITERATIONS, data->admin_salt, data->admin_hash);
    if (fclose(fp) != 0) {
        return ERR_FILE;
    }
    return RESULT_OK;
}

Result append_admin_log(const char *event)
{
    FILE *fp;
    time_t now = time(NULL);
    struct tm *local = localtime(&now);
    char when[32];

    if (local == NULL) {
        return ERR_FILE;
    }
    strftime(when, sizeof(when), "%Y-%m-%d %H:%M:%S", local);

    _mkdir("data");
    fp = fopen(ADMIN_LOG_FILE, "a");
    if (fp == NULL) {
        return ERR_FILE;
    }
    fprintf(fp, "%s,%s\n", when, event);
    if (fclose(fp) != 0) {
        return ERR_FILE;
    }
    return RESULT_OK;
}

Result save_all(const LibraryData *data)
{
    _mkdir("data");

    if (save_books(data) != RESULT_OK) {
        return ERR_FILE;
    }
    if (save_seats(data) != RESULT_OK) {
        return ERR_FILE;
    }
    if (save_slots(data) != RESULT_OK) {
        return ERR_FILE;
    }
    if (save_users(data) != RESULT_OK) {
        return ERR_FILE;
    }
    if (save_admin(data) != RESULT_OK) {
        return ERR_FILE;
    }
    return RESULT_OK;
}
