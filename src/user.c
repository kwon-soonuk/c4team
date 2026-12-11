/*
 * 파일: user.c
 * 담당: 최민호
 * 내용: F8 학생 계정: 등록 확인, 학생 로그인, 비밀번호 변경
 */

#include "library.h"
#include <string.h>

int find_user_index(const User users[], int user_count, int student_id)
{
    int i;

    for (i = 0; i < user_count; i++) {
        if (users[i].id == student_id) {
            return i;
        }
    }
    return -1;
}

int is_registered(const User users[], int user_count, int student_id)
{
    return find_user_index(users, user_count, student_id) != -1;
}

void set_user_password(User *user, const char *password, int must_change)
{
    make_salt(user->salt);
    hash_password(password, user->salt, user->hash);
    user->must_change = must_change;
}

int check_user_password(const User *user, const char *input)
{
    char input_hash[HASH_HEX_LEN];

    if (strlen(input) >= PASSWORD_LEN) {
        return 0;
    }
    hash_password(input, user->salt, input_hash);
    return same_hash(input_hash, user->hash);
}

Result login_student(const LibraryData *data, LoginGuard *guard, int student_id,
                     const char *input, long long now, int *wait_seconds)
{
    int index;
    int password_ok = 0;

    *wait_seconds = login_wait_seconds(guard, now);
    if (*wait_seconds > 0) {
        return ERR_LOGIN_LOCKED;
    }

    index = find_user_index(data->users, data->user_count, student_id);
    if (index != -1) {
        password_ok = check_user_password(&data->users[index], input);
    }
    return login_result(guard, password_ok, now, wait_seconds);
}

int must_change_password(const LibraryData *data, int student_id)
{
    int index = find_user_index(data->users, data->user_count, student_id);

    if (index == -1) {
        return 0;
    }
    return data->users[index].must_change;
}

Result change_student_password(LibraryData *data, int student_id, const char *new_password)
{
    int index = find_user_index(data->users, data->user_count, student_id);

    if (index == -1) {
        return ERR_NOT_REGISTERED;
    }
    if (!is_valid_password(new_password)) {
        return ERR_PASSWORD;
    }
    if (check_user_password(&data->users[index], new_password)) {
        return ERR_SAME_PASSWORD;
    }
    set_user_password(&data->users[index], new_password, 0);
    return RESULT_OK;
}
