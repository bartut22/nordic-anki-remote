#ifndef CONTROLS_H
#define CONTROLS_H
#include <stdint.h>
#include <stdbool.h>
enum mode { STUDY, SLIDES };
enum host { WINDOWS, APPLE, ANDROID };
enum action { NONE, KEY, MODE_CHANGED, HOST_CHANGED, FORGET_BONDS };
struct result { enum action action; uint8_t modifier, key; };
struct controls {
    enum mode mode;
    enum host host;
    uint8_t mask;
    uint32_t since;
    bool blocked;
};
#define MODE_HOLD_MS 1000u
#define LONG_PRESS_MS 1000u
#define RESET_HOLD_MS 4000u
/* Input is a debounced active-high mask (bits 0..3); call also on a timer.
 * Study ratings 1..3 fire once on down; button 0 taps on release or
 * fires undo at the hold threshold. Start chords with button 0.
 */
struct result controls_step(struct controls *s, uint8_t mask, uint32_t now);
#endif
