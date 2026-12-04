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
#define LONG_PRESS_MS 650u
#define RESET_HOLD_MS 4000u
/* Input is a debounced active-high mask (bits 0..3); call also on a timer.
 * All individual actions fire on release, never on down.
 * Any unsupported or interrupted multi-button gesture is suppressed.
 */
struct result controls_step(struct controls *s, uint8_t mask, uint32_t now);
#endif
