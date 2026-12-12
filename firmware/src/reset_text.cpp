#include "reset_text.h"
#include <stdio.h>
#include <time.h>

static const char* const DAYS[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

ResetTextMode reset_text_mode_clamp(int v) {
    return v == RESET_TEXT_CLOCK || v == RESET_TEXT_BOTH ? (ResetTextMode)v : RESET_TEXT_COUNTDOWN;
}

static void format_count(char* buf, size_t len, int mins) {
    if (mins < 60) snprintf(buf, len, "%dm", mins);
    else if (mins < 1440) snprintf(buf, len, "%dh %dm", mins / 60, mins % 60);
    else snprintf(buf, len, "%dd %dh", mins / 1440, (mins % 1440) / 60);
}

// "14:32", or "2:32pm" on a 12-hour clock.
static void format_clock(char* buf, size_t len, int clock_fmt, int hour, int min) {
    if (clock_fmt != 12) {
        snprintf(buf, len, "%02d:%02d", hour, min);
        return;
    }
    const int h12 = hour % 12 == 0 ? 12 : hour % 12;
    snprintf(buf, len, "%d:%02d%s", h12, min, hour < 12 ? "am" : "pm");
}

// The clock part, with the weekday a day or more out.
static void compose(char* buf, size_t len, ResetTextMode mode, const char* count, const char* day, const char* clock) {
    if (mode == RESET_TEXT_CLOCK) {
        if (day) snprintf(buf, len, "Resets %s %s", day, clock);
        else snprintf(buf, len, "Resets at %s", clock);
    } else {
        if (day) snprintf(buf, len, "Resets %s (%s %s)", count, day, clock);
        else snprintf(buf, len, "Resets %s (%s)", count, clock);
    }
}

void reset_text_format(char* buf, size_t len, ResetTextMode mode, int mins, long epoch, int clock_fmt,
                       const char* none) {
    if (mins < 0) {
        snprintf(buf, len, "%s", none);
        return;
    }
    char count[16];
    format_count(count, sizeof(count), mins);
    if (mode == RESET_TEXT_COUNTDOWN || epoch <= 0) {
        snprintf(buf, len, "Resets in %s", count);
        return;
    }
    // The app rounds `mins` to the nearest minute (half up) and the epoch
    // carries seconds, so the reset is in [sum - 30 s, sum + 30 s). Resets fall
    // on whole minutes: the one minute in that range is (sum + 29) / 60.
    const time_t at = (time_t)((epoch + (long)mins * 60 + 29) / 60 * 60);
    struct tm t;
    gmtime_r(&at, &t);   // the epoch is local wall-clock already
    char clock[12];
    format_clock(clock, sizeof(clock), clock_fmt, t.tm_hour, t.tm_min);
    compose(buf, len, mode, count, mins >= 1440 ? DAYS[t.tm_wday] : nullptr, clock);
}

// The widest digit from lo to hi.
static char widest_digit(char lo, char hi, ResetTextWidth width, void* ctx) {
    char best = lo;
    for (char c = lo + 1; c <= hi; c++) {
        const char a[2] = {best, 0}, b[2] = {c, 0};
        if (width(b, ctx) > width(a, ctx)) best = c;
    }
    return best;
}

// Placeholders for the digits a position can hold: # any, D days 1-7, T the
// countdown hours' tens 1-2, N a minute's tens 1-5. The 12-hour clock's
// widest hours are 10-12, so its tens digit is always 1.
static void fill(char* s, ResetTextWidth width, void* ctx) {
    for (; *s; s++) {
        if (*s == '#') *s = widest_digit('0', '9', width, ctx);
        else if (*s == 'D') *s = widest_digit('1', '7', width, ctx);
        else if (*s == 'T') *s = widest_digit('1', '2', width, ctx);
        else if (*s == 'N') *s = widest_digit('1', '5', width, ctx);
    }
}

bool reset_text_fits(ResetTextMode mode, int clock_fmt, ResetTextWidth width, void* ctx, int max_w) {
    if (mode == RESET_TEXT_COUNTDOWN) return true;
    const char* day = DAYS[0];
    for (const char* d : DAYS)
        if (width(d, ctx) > width(day, ctx)) day = d;
    const char* const counts[] = {"N#m", "T#h N#m", "Dd T#h"};
    const char* const clocks12[] = {"1#:##am", "1#:##pm"};
    const char* const clocks24[] = {"##:##"};
    const char* const* clocks = clock_fmt == 12 ? clocks12 : clocks24;
    const int n_clocks = clock_fmt == 12 ? 2 : 1;
    for (const char* count_tmpl : counts) {
        char count[16];
        snprintf(count, sizeof(count), "%s", count_tmpl);
        fill(count, width, ctx);
        const bool with_day = count_tmpl[0] == 'D';
        for (int i = 0; i < n_clocks; i++) {
            char clock[12];
            snprintf(clock, sizeof(clock), "%s", clocks[i]);
            fill(clock, width, ctx);
            char line[64];
            compose(line, sizeof(line), mode, count, with_day ? day : nullptr, clock);
            if (width(line, ctx) > max_w) return false;
        }
    }
    return true;
}
