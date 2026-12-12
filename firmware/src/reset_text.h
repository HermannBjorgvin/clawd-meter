#pragma once
#include <stddef.h>

// How the meters say when a window resets (`rt`). Pure, no Arduino or LVGL,
// so it runs in the native tests (test/test_reset_text); ui.cpp draws it.
//
//   countdown   "Resets in 2h 46m" (default)
//   clock       "Resets at 10:50am"; a day or more out, "Resets Sat 8:00pm"
//   both        "Resets 2h 46m (10:50am)", "Resets 4d 20h (Wed 10:00pm)"
//
// The clock is the app's `t` (local wall-clock seconds) and `tf` (12 or 24
// hours); without it every mode reads as the countdown. Its UTC offset is
// today's, so a reset past a DST change reads an hour off.

enum ResetTextMode {
    RESET_TEXT_COUNTDOWN = 0,
    RESET_TEXT_CLOCK     = 1,
    RESET_TEXT_BOTH      = 2,
};

// A mode from the payload or NVS; anything unknown is the countdown.
ResetTextMode reset_text_mode_clamp(int v);

// The line for a reset `mins` minutes after `epoch` (0 = no clock), on a
// `clock_fmt`-hour clock. A negative `mins` (not started, unknown) writes
// `none`.
void reset_text_format(char* buf, size_t len, ResetTextMode mode, int mins, long epoch, int clock_fmt,
                       const char* none);

// The drawn width of a string, in pixels.
typedef int (*ResetTextWidth)(const char* s, void* ctx);

// Whether every line `mode` can draw on a `clock_fmt`-hour clock fits
// `max_w`: the widest digits in each position, the widest weekday, morning
// and evening. One answer for every reset, so a line never changes form as
// its digits or units change. The countdown is the fallback and always fits.
bool reset_text_fits(ResetTextMode mode, int clock_fmt, ResetTextWidth width, void* ctx, int max_w);
