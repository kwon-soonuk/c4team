/*
 * 파일: library.h
 * 담당: 권순욱
 * 내용: 상수·결과 코드·구조체·로직 함수 선언 (모든 .c 파일이 가장 먼저 include)
 */

#ifndef LIBRARY_H
#define LIBRARY_H

/* Visual Studio의 fopen·sscanf 경고(C4996) 끄기 */
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif

#define TITLE_LEN       80
#define AUTHOR_LEN      40
#define MAX_USERS       200
#define SEAT_COUNT      12
#define MAX_TIME_SLOTS  10
#define OPEN_HOUR       9
#define CLOSE_HOUR      18
#define FIRST_CAPACITY  10

#define STUDENT_ID_MIN  10000000
#define STUDENT_ID_MAX  99999999

#define MAX_LOANS       10

#define PASSWORD_LEN      21
#define PASSWORD_MIN      4
#define DEFAULT_PASSWORD  "admin1234"
#define SALT_HEX_LEN      33
#define HASH_HEX_LEN      65
#define HASH_ITERATIONS   20000
#define HASH_NAME         "pbkdf2-sha256"
#define LOGIN_MAX_FAILS   5
#define LOGIN_LOCK_SECONDS 10
#define TEMP_PASSWORD_LEN  9
#define AUTO_LOGOUT_SECONDS 60

typedef enum {
    RESULT_OK = 0,
    ERR_INPUT,
    ERR_NOT_REGISTERED,
    ERR_BOOK_NOT_FOUND,
    ERR_ALREADY_BORROWED,
    ERR_NOT_BORROWED,
    ERR_NOT_BORROWER,
    ERR_SEAT_NOT_FOUND,
    ERR_ALREADY_RESERVED,
    ERR_HAS_SEAT,
    ERR_NOT_RESERVED,
    ERR_NOT_RESERVER,
    ERR_TIME_OVERLAP,
    ERR_TIME_FULL,
    ERR_FILE,
    ERR_MEMORY,
    ERR_DUPLICATE,
    ERR_IN_USE,
    ERR_FULL,
    ERR_PASSWORD,
    ERR_LOGIN_FAILED,
    ERR_LOGIN_LOCKED,
    ERR_LOAN_LIMIT,
    ERR_SAME_PASSWORD
} Result;

typedef enum { BOOK_AVAILABLE = 0, BOOK_BORROWED = 1 } BookState;
typedef enum { SEAT_EMPTY = 0, SEAT_RESERVED = 1 } SeatState;

typedef struct {
    int id;
    char title[TITLE_LEN];
    char author[AUTHOR_LEN];
    BookState state;
    int borrower_id;
} Book;

typedef struct {
    int start_hour;
    int end_hour;
    int student_id;
} TimeSlot;

typedef struct {
    int number;
    SeatState state;
    int reserver_id;
    TimeSlot slots[MAX_TIME_SLOTS];
    int slot_count;
} Seat;

typedef struct {
    int id;
    char salt[SALT_HEX_LEN];
    char hash[HASH_HEX_LEN];
    int must_change;
} User;

typedef struct {
    Book *books;
    int book_count;
    int book_capacity;
    Seat seats[SEAT_COUNT];
    User users[MAX_USERS];
    int user_count;
    char admin_salt[SALT_HEX_LEN];
    char admin_hash[HASH_HEX_LEN];
} LibraryData;

typedef struct {
    int fail_count;
    long long locked_until;
} LoginGuard;

/* user.c - 최민호 */
int find_user_index(const User users[], int user_count, int student_id);
int is_registered(const User users[], int user_count, int student_id);
void set_user_password(User *user, const char *password, int must_change);
int check_user_password(const User *user, const char *input);
Result login_student(const LibraryData *data, LoginGuard *guard, int student_id,
                     const char *input, long long now, int *wait_seconds);
int must_change_password(const LibraryData *data, int student_id);
Result change_student_password(LibraryData *data, int student_id, const char *new_password);

/* search.c - 송영준 */
int search_books(const Book books[], int book_count, const char *keyword,
                 int found[], int max_found);
int find_book_index(const Book books[], int book_count, int book_id);

/* loan.c - 유강훈 */
Result borrow_book(Book books[], int book_count, int book_id, int student_id,
                   const User users[], int user_count);
Result return_book(Book books[], int book_count, int book_id, int student_id);
int count_borrowed_books(const Book books[], int book_count);
int count_student_loans(const Book books[], int book_count, int student_id);

/* seat.c - 류지언 */
Result reserve_seat(Seat seats[], int seat_number, int student_id,
                    const User users[], int user_count);
Result cancel_seat(Seat seats[], int seat_number, int student_id);
Result reserve_time_slot(Seat *seat, int start_hour, int end_hour, int student_id,
                         const User users[], int user_count);
Result cancel_time_slot(Seat *seat, int start_hour, int student_id);
int count_empty_seats(const Seat seats[]);

/* file.c - 최민호 */
Result load_all(LibraryData *data);
Result save_all(const LibraryData *data);
Result add_book(LibraryData *data, const Book *book);
void free_all(LibraryData *data);
Result append_admin_log(const char *event);

/* admin.c - 송영준 */
int is_valid_password(const char *password);
int check_admin_password(const LibraryData *data, const char *input);
Result change_admin_password(LibraryData *data, const char *new_password);
Result login_admin(const LibraryData *data, LoginGuard *guard, const char *input,
                   long long now, int *wait_seconds);
int login_wait_seconds(const LoginGuard *guard, long long now);
Result login_result(LoginGuard *guard, int password_ok, long long now, int *wait_seconds);
Result admin_add_book(LibraryData *data, int book_id, const char *title, const char *author);
Result admin_remove_book(LibraryData *data, int book_id);
Result admin_return_book(LibraryData *data, int book_id);
Result admin_add_user(LibraryData *data, int student_id, char temp_password[TEMP_PASSWORD_LEN]);
Result admin_reset_password(LibraryData *data, int student_id,
                            char temp_password[TEMP_PASSWORD_LEN]);
Result admin_remove_user(LibraryData *data, int student_id);
Result admin_clear_seat(LibraryData *data, int seat_number);
void admin_close_day(LibraryData *data);
int find_user_seat(const LibraryData *data, int student_id);

/* crypto.c - 유강훈 */
void make_salt(char salt_hex[SALT_HEX_LEN]);
void make_temp_password(char password[TEMP_PASSWORD_LEN]);
void hash_password(const char *password, const char *salt_hex, char hash_hex[HASH_HEX_LEN]);
int same_hash(const char *hash_a, const char *hash_b);

#endif
