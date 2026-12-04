#include "controls.h"
#define B1 1u
#define B2 2u
#define B3 4u
#define B4 8u
#define MODE_CHORD (B1|B4)
#define HOST_CHORD (B2|B3)
#define RESET_CHORD 15u
static struct result key(uint8_t mod, uint8_t code) {
    return (struct result){KEY, mod, code};
}
static struct result single(struct controls *s, uint8_t b, bool held) {
    if (s->mode == STUDY) {
        switch (b) {
        case B1: return key(0, 0x2c); /* Space */
        case B2: return key(0, 0x1e); /* 1 */
        case B3: return key(0, held ? 0x21 : 0x1f); /* 4 or 2 */
        case B4: return key(s->host == APPLE ? 8 : s->host == WINDOWS ? 1 : 0, 0x1d);
        }
    } else {
        switch (b) {
        case B1: return key(0, 0x4f);
        case B2: return key(0, 0x50);
        case B3: return key(0, 0x05); /* B */
        case B4: return key(0, held ? 0x3e : 0x29); /* F5 / Escape */
        }
    }
    return (struct result){NONE, 0, 0};
}
struct result controls_step(struct controls *s, uint8_t mask, uint32_t now) {
    mask &= 15u;
    struct result out = {NONE, 0, 0};
    uint8_t old = s->mask;
    uint32_t elapsed = now - s->since; /* unsigned wrap-safe */
    if (mask != old) {
        if (!mask) {
            if (!s->blocked) out = single(s, old, elapsed >= LONG_PRESS_MS);
            s->blocked = false;
        } else if (old && (mask & old) != old) {
            /* A partial release or rolling combination cannot become a tap. */
            s->blocked = true;
        }
        s->mask = mask;
        s->since = now;
        return out;
    }
    if (s->blocked) return out;
    if (mask == MODE_CHORD && elapsed >= MODE_HOLD_MS) {
        s->mode = s->mode == STUDY ? SLIDES : STUDY;
        out.action = MODE_CHANGED;
    } else if (mask == HOST_CHORD && elapsed >= MODE_HOLD_MS) {
        s->host = (enum host)((s->host + 1) % 3);
        out.action = HOST_CHANGED;
    } else if (mask == RESET_CHORD && elapsed >= RESET_HOLD_MS) {
        out.action = FORGET_BONDS;
    }
    if (out.action != NONE) s->blocked = true;
    return out;
}
