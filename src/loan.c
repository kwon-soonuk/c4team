/*
 * 파일: loan.c
 * 담당: 유강훈
 * 내용: F3 도서 대출·반납 규칙
 */

#include "library.h"

Result borrow_book(Book books[], int book_count, int book_id, int student_id,
                   const User users[], int user_count)
{
    int index;
    Book *book;

    if (book_id <= 0 || student_id <= 0) {
        return ERR_INPUT;
    }
    if (!is_registered(users, user_count, student_id)) {
        return ERR_NOT_REGISTERED;
    }

    index = find_book_index(books, book_count, book_id);
    if (index == -1) {
        return ERR_BOOK_NOT_FOUND;
    }

    book = &books[index];
    if (book->state == BOOK_BORROWED) {
        return ERR_ALREADY_BORROWED;
    }
    if (count_student_loans(books, book_count, student_id) >= MAX_LOANS) {
        return ERR_LOAN_LIMIT;
    }

    book->state = BOOK_BORROWED;
    book->borrower_id = student_id;
    return RESULT_OK;
}

Result return_book(Book books[], int book_count, int book_id, int student_id)
{
    int index;
    Book *book;

    if (book_id <= 0 || student_id <= 0) {
        return ERR_INPUT;
    }

    index = find_book_index(books, book_count, book_id);
    if (index == -1) {
        return ERR_BOOK_NOT_FOUND;
    }

    book = &books[index];
    if (book->state != BOOK_BORROWED) {
        return ERR_NOT_BORROWED;
    }
    if (book->borrower_id != student_id) {
        return ERR_NOT_BORROWER;
    }

    book->state = BOOK_AVAILABLE;
    book->borrower_id = 0;
    return RESULT_OK;
}

int count_student_loans(const Book books[], int book_count, int student_id)
{
    int i;
    int count = 0;

    for (i = 0; i < book_count; i++) {
        if (books[i].state == BOOK_BORROWED && books[i].borrower_id == student_id) {
            count++;
        }
    }
    return count;
}

int count_borrowed_books(const Book books[], int book_count)
{
    int i;
    int count = 0;

    for (i = 0; i < book_count; i++) {
        if (books[i].state == BOOK_BORROWED) {
            count++;
        }
    }
    return count;
}
