/* SPDX-License-Identifier: MIT */

#pragma once

#include "movement.h"

typedef struct {
    uint8_t last_battery_check;
    bool battery_low;
    bool showing_month_week;
} month_week_clock_state_t;

void month_week_clock_face_setup(uint8_t watch_face_index, void **context_ptr);
void month_week_clock_face_activate(void *context);
bool month_week_clock_face_loop(movement_event_t event, void *context);
void month_week_clock_face_resign(void *context);
movement_watch_face_advisory_t month_week_clock_face_advise(void *context);

#define month_week_clock_face ((const watch_face_t) { \
    month_week_clock_face_setup, \
    month_week_clock_face_activate, \
    month_week_clock_face_loop, \
    month_week_clock_face_resign, \
    month_week_clock_face_advise, \
})
