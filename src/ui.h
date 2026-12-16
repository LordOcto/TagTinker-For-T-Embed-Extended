/*
 * Reusable UI widgets: scrolling list, message, bar setting.
 * Every text passed as a parameter is already translated (tr()).
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

/* Writes the label of row idx into out. */
typedef void (*LabelFn)(int idx, char* out, size_t n);

/* Callback called whenever the selected row changes, including the starting row. */
typedef void (*SelectFn)(int idx);

/*
 * Scrolling list. Returns the chosen index, or -1 on a long press. footer NULL = default footer.
 * onSelect (optional) allows a live preview while moving through the list.
 */
int runList(const char* title, LabelFn label, int count, int start, const char* footer = nullptr,
            SelectFn onSelect = nullptr);

/* Message of 1 to 4 lines (the first one colored). Waits for a click. */
void showMessage(const char* title, uint16_t color, const char* l1, const char* l2 = nullptr,
                 const char* l3 = nullptr, const char* l4 = nullptr);

/* Screen to adjust a value with a progress bar. */
struct AdjustSpec {
    const char* title;
    const char* label;
    const char* footer;
    uint8_t* value;
    uint8_t min, max, step;
    const char* suffix; /* unit displayed after the value, e.g. "%"; NULL = none */
    uint16_t barColor;
    void (*onChange)(); /* called at every change (live preview), may be NULL */
};

/* Returns on a long press; settings are saved (settingsSave) on exit. */
void runAdjust(const AdjustSpec& spec);
