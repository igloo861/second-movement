/* SPDX-License-Identifier: MIT */

#include <stdlib.h>
#include "month_week_clock_face.h"
#include "watch.h"
#include "watch_utility.h"
#include "watch_common_display.h"

#ifndef MONTH_WEEK_CLOCK_FACE_LOW_BATTERY_VOLTAGE_THRESHOLD
#define MONTH_WEEK_CLOCK_FACE_LOW_BATTERY_VOLTAGE_THRESHOLD 2400
#endif

static void month_week_clock_display(watch_date_time_t date_time, bool low_energy, bool show_month_week) {
    static const char *months[12] = {
        "JAN", "FEB", "MAR", "APR", "MAY", "JUN",
        "JUL", "AUG", "SEP", "OCT", "NOV", "DEC",
    };
    static const char *classic_months[12] = {
        "JA", "FE", "MA", "AP", "MY", "JU",
        "JL", "AU", "SE", "OC", "NO", "DE",
    };
    char buf[9];

    if (movement_clock_mode_24h() == MOVEMENT_CLOCK_MODE_12H) {
        if (date_time.unit.hour >= 12) watch_set_indicator(WATCH_INDICATOR_PM);
        else watch_clear_indicator(WATCH_INDICATOR_PM);
        date_time.unit.hour %= 12;
        if (date_time.unit.hour == 0) date_time.unit.hour = 12;
    } else {
        watch_clear_indicator(WATCH_INDICATOR_PM);
    }

    snprintf(
        buf,
        sizeof(buf),
        low_energy
            ? (movement_clock_mode_24h() == MOVEMENT_CLOCK_MODE_024H ? "%02d%02d%02d  " : "%2d%2d%02d  ")
            : (movement_clock_mode_24h() == MOVEMENT_CLOCK_MODE_024H ? "%02d%02d%02d%02d" : "%2d%2d%02d%02d"),
        date_time.unit.day,
        date_time.unit.hour,
        date_time.unit.minute,
        date_time.unit.second
    );

    if (show_month_week) {
        char week_text[3];
        uint8_t week = watch_utility_get_weeknumber(
            date_time.unit.year + WATCH_RTC_REFERENCE_YEAR,
            date_time.unit.month,
            date_time.unit.day
        );
        snprintf(week_text, sizeof(week_text), "%02d", week);
        watch_display_text_with_fallback(
            WATCH_POSITION_TOP_LEFT,
            months[date_time.unit.month - 1],
            classic_months[date_time.unit.month - 1]
        );
        watch_display_text(WATCH_POSITION_TOP_RIGHT, week_text);
    } else {
        watch_display_text_with_fallback(
            WATCH_POSITION_TOP_LEFT,
            watch_utility_get_long_weekday(date_time),
            watch_utility_get_weekday(date_time)
        );
        watch_display_text(WATCH_POSITION_TOP_RIGHT, buf);
    }

    watch_display_text(WATCH_POSITION_BOTTOM, buf + 2);
}

static void month_week_clock_indicate_battery(month_week_clock_state_t *state) {
    if (watch_get_lcd_type() == WATCH_LCD_TYPE_CUSTOM) {
        if (state->battery_low) watch_set_indicator(WATCH_INDICATOR_ARROWS);
        else watch_clear_indicator(WATCH_INDICATOR_ARROWS);
    } else {
        if (state->battery_low) watch_set_indicator(WATCH_INDICATOR_LAP);
        else watch_clear_indicator(WATCH_INDICATOR_LAP);
    }
}

static void month_week_clock_check_battery(month_week_clock_state_t *state, watch_date_time_t date_time) {
    if (date_time.unit.day == state->last_battery_check) return;

    state->last_battery_check = date_time.unit.day;
    state->battery_low = watch_get_vcc_voltage() < MONTH_WEEK_CLOCK_FACE_LOW_BATTERY_VOLTAGE_THRESHOLD;
    month_week_clock_indicate_battery(state);
}

void month_week_clock_face_setup(uint8_t watch_face_index, void **context_ptr) {
    (void) watch_face_index;

    if (*context_ptr == NULL) {
        month_week_clock_state_t *state = malloc(sizeof(month_week_clock_state_t));
        if (state == NULL) return;
        state->last_battery_check = UINT8_MAX;
        state->battery_low = false;
        state->showing_month_week = false;
        *context_ptr = state;
    }
}

void month_week_clock_face_activate(void *context) {
    month_week_clock_state_t *state = (month_week_clock_state_t *) context;

    if (watch_sleep_animation_is_running()) {
        watch_stop_sleep_animation();
        watch_stop_blink();
    }

    if (movement_alarm_enabled()) watch_set_indicator(WATCH_INDICATOR_SIGNAL);
    else watch_clear_indicator(WATCH_INDICATOR_SIGNAL);

    if (movement_clock_mode_24h()) watch_set_indicator(WATCH_INDICATOR_24H);
    else watch_clear_indicator(WATCH_INDICATOR_24H);

    watch_set_colon();
    state->showing_month_week = false;
    month_week_clock_indicate_battery(state);
}

bool month_week_clock_face_loop(movement_event_t event, void *context) {
    month_week_clock_state_t *state = (month_week_clock_state_t *) context;

    switch (event.event_type) {
        case EVENT_LOW_ENERGY_UPDATE:
            if (!watch_sleep_animation_is_running()) watch_start_sleep_animation(500);
            month_week_clock_display(
                movement_get_local_date_time(),
                true,
                state->showing_month_week
            );
            break;
        case EVENT_TICK:
        case EVENT_ACTIVATE: {
            watch_date_time_t date_time = movement_get_local_date_time();
            month_week_clock_display(date_time, false, state->showing_month_week);
            month_week_clock_check_battery(state, date_time);
            break;
        }
        case EVENT_ALARM_LONG_PRESS:
            state->showing_month_week = true;
            month_week_clock_display(movement_get_local_date_time(), false, true);
            break;
        case EVENT_ALARM_LONG_UP:
            if (state->showing_month_week) {
                state->showing_month_week = false;
                month_week_clock_display(movement_get_local_date_time(), false, false);
            } else {
                return movement_default_loop_handler(event);
            }
            break;
        default:
            return movement_default_loop_handler(event);
    }

    return true;
}

void month_week_clock_face_resign(void *context) {
    (void) context;
}

movement_watch_face_advisory_t month_week_clock_face_advise(void *context) {
    (void) context;
    movement_watch_face_advisory_t retval = { 0 };
    return retval;
}
