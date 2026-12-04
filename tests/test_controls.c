#include <assert.h>
#include <stdio.h>
#include "../src/controls.h"
static struct result step(struct controls *s, unsigned mask, uint32_t t) {
    return controls_step(s, mask, t);
}
static void tap(struct controls *s, unsigned mask, uint32_t t, uint32_t duration,
                unsigned mod, unsigned key) {
    assert(step(s, mask, t).action == NONE);
    struct result r = step(s, 0, t + duration);
    assert(r.action == KEY && r.modifier == mod && r.key == key);
}
static void chord(struct controls *s, unsigned mask, uint32_t t, unsigned duration,
                  enum action expected) {
    assert(step(s, mask, t).action == NONE);
    assert(step(s, mask, t + duration - 1).action == NONE);
    assert(step(s, mask, t + duration).action == expected);
    assert(step(s, mask, t + duration + 3000).action == NONE);
    assert(step(s, mask & (mask - 1), t + duration + 3010).action == NONE);
    assert(step(s, 0, t + duration + 3020).action == NONE);
}
int main(void) {
    struct controls s = {0};
    tap(&s, 1, 10, 90, 0, 0x2c);
    tap(&s, 2, 200, 90, 0, 0x1e);
    tap(&s, 4, 300, 649, 0, 0x1f);
    tap(&s, 4, 1000, 650, 0, 0x21);
    tap(&s, 8, 1700, 90, 1, 0x1d);
    /* A staggered, aborted mode chord must not send Space or Undo. */
    assert(step(&s, 1, 2000).action == NONE);
    assert(step(&s, 9, 2100).action == NONE);
    assert(step(&s, 8, 2200).action == NONE);
    assert(step(&s, 0, 2300).action == NONE);
    assert(s.mode == STUDY);
    chord(&s, 6, 3000, 1000, HOST_CHANGED);
    assert(s.host == APPLE);
    tap(&s, 8, 8000, 80, 8, 0x1d);
    chord(&s, 6, 9000, 1000, HOST_CHANGED);
    assert(s.host == ANDROID);
    tap(&s, 8, 14000, 80, 0, 0x1d);
    chord(&s, 6, 15000, 1000, HOST_CHANGED);
    assert(s.host == WINDOWS);
    chord(&s, 9, 20000, 1000, MODE_CHANGED);
    assert(s.mode == SLIDES);
    tap(&s, 1, 25000, 90, 0, 0x4f);
    tap(&s, 2, 25200, 90, 0, 0x50);
    tap(&s, 4, 25400, 90, 0, 0x05);
    tap(&s, 8, 25600, 90, 0, 0x29);
    tap(&s, 8, 25800, 650, 0, 0x3e);
    chord(&s, 15, 27000, 4000, FORGET_BONDS);
    chord(&s, 9, 35000, 1000, MODE_CHANGED);
    assert(s.mode == STUDY);
    /* Unsupported multi-button gestures and boot-held buttons. */
    assert(step(&s, 3, 40000).action == NONE);
    assert(step(&s, 0, 40100).action == NONE);
    s.mask = 1; s.blocked = true;
    assert(step(&s, 0, 40200).action == NONE);
    /* Uptime wraps after about 49.7 days. */
    tap(&s, 4, UINT32_MAX - 100u, 650, 0, 0x21);
    puts("All controls tests passed.");
    return 0;
}
