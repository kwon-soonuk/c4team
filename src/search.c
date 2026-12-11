/*
 * 파일: search.c
 * 담당: 송영준
 * 내용: F2 제목 검색, 도서 번호로 찾기
 */

#include "library.h"
#include <string.h>

int search_books(const Book books[], int book_count, const char *keyword,
                 int found[], int max_found)
{
    int i;
    int found_count = 0;

    for (i = 0; i < book_count && found_count < max_found; i++) {
        if (strstr(books[i].title, keyword) != NULL) {
            found[found_count] = i;
            found_count++;
        }
    }
    return found_count;
}

int find_book_index(const Book books[], int book_count, int book_id)
{
    int i;

    for (i = 0; i < book_count; i++) {
        if (books[i].id == book_id) {
            return i;
        }
    }
    return -1;
}
