/*
 * 파일: seat.c
 * 담당: 류지언
 * 내용: F4 좌석 예약·취소, F6 시간대 예약 규칙
 */

#include "library.h"
#include <stddef.h>

static Seat *get_seat(Seat seats[], int seat_number)
{
    if (seat_number < 1 || seat_number > SEAT_COUNT) {
        return NULL;
    }
    return &seats[seat_number - 1];   /* 좌석 1번 = 배열 0번 칸 */
}

static int has_seat(const Seat seats[], int student_id)
{
    int i;

    for (i = 0; i < SEAT_COUNT; i++) {
        if (seats[i].state == SEAT_RESERVED && seats[i].reserver_id == student_id) {
            return 1;
        }
    }
    return 0;
}

Result reserve_seat(Seat seats[], int seat_number, int student_id,
                    const User users[], int user_count)
{
    Seat *seat = get_seat(seats, seat_number);

    if (seat == NULL) {
        return ERR_SEAT_NOT_FOUND;
    }
    if (student_id <= 0) {
        return ERR_INPUT;
    }
    if (!is_registered(users, user_count, student_id)) {
        return ERR_NOT_REGISTERED;
    }
    if (seat->state == SEAT_RESERVED) {
        return ERR_ALREADY_RESERVED;
    }
    if (has_seat(seats, student_id)) {
        return ERR_HAS_SEAT;
    }

    seat->state = SEAT_RESERVED;
    seat->reserver_id = student_id;
    return RESULT_OK;
}

Result cancel_seat(Seat seats[], int seat_number, int student_id)
{
    Seat *seat = get_seat(seats, seat_number);

    if (seat == NULL) {
        return ERR_SEAT_NOT_FOUND;
    }
    if (student_id <= 0) {
        return ERR_INPUT;
    }
    if (seat->state != SEAT_RESERVED) {
        return ERR_NOT_RESERVED;
    }
    if (seat->reserver_id != student_id) {
        return ERR_NOT_RESERVER;
    }

    seat->state = SEAT_EMPTY;
    seat->reserver_id = 0;
    return RESULT_OK;
}

static int is_overlap(const TimeSlot *slot, int start_hour, int end_hour)
{
    return start_hour < slot->end_hour && end_hour > slot->start_hour;
}

Result reserve_time_slot(Seat *seat, int start_hour, int end_hour, int student_id,
                         const User users[], int user_count)
{
    int i;
    int pos;

    if (seat == NULL) {
        return ERR_SEAT_NOT_FOUND;
    }
    if (student_id <= 0 || start_hour < OPEN_HOUR || end_hour > CLOSE_HOUR
        || start_hour >= end_hour) {
        return ERR_INPUT;
    }
    if (!is_registered(users, user_count, student_id)) {
        return ERR_NOT_REGISTERED;
    }

    for (i = 0; i < seat->slot_count; i++) {
        if (is_overlap(&seat->slots[i], start_hour, end_hour)) {
            return ERR_TIME_OVERLAP;
        }
    }
    if (seat->slot_count >= MAX_TIME_SLOTS) {
        return ERR_TIME_FULL;
    }

    pos = seat->slot_count;
    while (pos > 0 && seat->slots[pos - 1].start_hour > start_hour) {
        seat->slots[pos] = seat->slots[pos - 1];
        pos--;
    }
    seat->slots[pos].start_hour = start_hour;
    seat->slots[pos].end_hour = end_hour;
    seat->slots[pos].student_id = student_id;
    seat->slot_count++;
    return RESULT_OK;
}

Result cancel_time_slot(Seat *seat, int start_hour, int student_id)
{
    int index = -1;
    int i;

    if (seat == NULL) {
        return ERR_SEAT_NOT_FOUND;
    }
    for (i = 0; i < seat->slot_count; i++) {
        if (seat->slots[i].start_hour == start_hour) {
            index = i;
            break;
        }
    }
    if (index == -1) {
        return ERR_NOT_RESERVED;
    }
    if (seat->slots[index].student_id != student_id) {
        return ERR_NOT_RESERVER;
    }

    for (i = index; i < seat->slot_count - 1; i++) {
        seat->slots[i] = seat->slots[i + 1];
    }
    seat->slot_count--;
    return RESULT_OK;
}

int count_empty_seats(const Seat seats[])
{
    int i;
    int count = 0;

    for (i = 0; i < SEAT_COUNT; i++) {
        if (seats[i].state == SEAT_EMPTY) {
            count++;
        }
    }
    return count;
}
