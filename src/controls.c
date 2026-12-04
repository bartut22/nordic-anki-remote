#include "controls.h"
#define B0 1u
#define B1 2u
#define B2 4u
#define B3 8u
#define MODE_CHORD (B0|B3)
#define HOST_CHORD (B0|B1)
#define RESET_CHORD 15u
static struct result key(uint8_t mod, uint8_t code) {
    return (struct result){KEY, mod, code};
}
static struct result undo(const struct controls *s) {
    return key(s->host == APPLE ? 8 : s->host == WINDOWS ? 1 : 0, 0x1d);
}
static struct result none(void) {
    return (struct result){NONE, 0, 0};
}
struct result controls_step(struct controls *s, uint8_t mask, uint32_t now) {
    mask &= 15u;
    uint8_t old = s->mask;
    uint32_t elapsed = now - s->since;
    struct result out = none();
    if (mask != old) {
        s->mask = mask;
        s->since = now;
        if (!mask) {
            if (!s->blocked) {
                if (s->mode == STUDY && old == B0)
                    out = elapsed >= LONG_PRESS_MS ? undo(s) : key(0, 0x1e);
                if (s->mode == SLIDES) {
                    switch (old) {
                    case B0: out = key(0, 0x4f); break;
                    case B1: out = key(0, 0x50); break;
                    case B2: out = key(0, 0x05); break;
                    case B3: out = key(0, elapsed >= LONG_PRESS_MS ? 0x3e : 0x29); break;
                    }
                }
            }
            s->blocked = false;
            return out;
        }
        if (s->blocked) return out;
        if (old && (mask & old) != old) {
            s->blocked = true;
            return out;
        }
        /* Rating keys are immediate, one shot per complete gesture. */
        if (s->mode == STUDY && !old) {
            switch (mask) {
            case B1: out = key(0, 0x21); break; /* Easy */
            case B2: out = key(0, 0x20); break; /* Good */
            case B3: out = key(0, 0x1f); break; /* Hard */
            }
            if (out.action == KEY) s->blocked = true;
        }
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
    } else if (s->mode == STUDY && mask == B0 && elapsed >= LONG_PRESS_MS) {
        out = undo(s);
    }
    if (out.action != NONE) s->blocked = true;
    return out;
}
