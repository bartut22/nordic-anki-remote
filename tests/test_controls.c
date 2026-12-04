#include <assert.h>
#include <stdio.h>
#include "../src/controls.h"
static void expect(struct controls *s, unsigned mask, uint32_t t,
                   enum action a, unsigned mod, unsigned key) {
    struct result r = controls_step(s, mask, t);
    assert(r.action == a && r.modifier == mod && r.key == key);
}
#define N(mask,t) expect(&s,mask,t,NONE,0,0)
#define K(mask,t,mod,key) expect(&s,mask,t,KEY,mod,key)
#define A(mask,t,a) expect(&s,mask,t,a,0,0)
int main(void) {
    struct controls s = {0};
    N(1,0); K(0,100,0,0x1e);
    N(1,200); N(1,1199); K(1,1200,1,0x1d);
    N(1,5000); N(0,5010);
    /* Release exactly at the threshold, before a timer tick. */
    N(1,5100); K(0,6100,1,0x1d);
    K(2,6200,0,0x21); N(2,8000); N(0,8100);
    K(4,8200,0,0x20); N(0,8300);
    K(8,8400,0,0x1f); N(0,8500);
    /* Aborted chord. */
    N(1,8600); N(9,8700); N(8,8800); N(0,8900);
    assert(s.mode == STUDY);
    /* Host profile changes, with button 0 first. */
    N(1,9000); N(3,9100); A(3,10100,HOST_CHANGED);
    N(1,10200); N(0,10300); assert(s.host == APPLE);
    N(1,10400); K(1,11400,8,0x1d); N(0,11500);
    N(1,11600); N(3,11700); A(3,12700,HOST_CHANGED);
    N(0,12800); assert(s.host == ANDROID);
    N(1,12900); K(1,13900,0,0x1d); N(0,14000);
    /* Rating-first chord cannot fire a second action. */
    K(8,14100,0,0x1f); N(9,14200); N(9,16000); N(0,16100);
    assert(s.mode == STUDY);
    N(1,16200); N(9,16300); A(9,17300,MODE_CHANGED);
    N(9,19000); N(0,19100); assert(s.mode == SLIDES);
    N(1,19200); K(0,19300,0,0x4f);
    N(2,19400); K(0,19500,0,0x50);
    N(4,19600); K(0,19700,0,0x05);
    N(8,19800); K(0,19900,0,0x29);
    N(8,20000); K(0,21000,0,0x3e);
    N(1,21100); N(15,21200); N(15,25199); A(15,25200,FORGET_BONDS);
    N(0,25300);
    N(1,25400); N(9,25500); A(9,26500,MODE_CHANGED);
    N(0,26600); assert(s.mode == STUDY);
    N(1,UINT32_MAX-100u); K(1,899,0,0x1d); N(0,900);
    s.mask=1; s.blocked=true; N(0,1000);
    puts("All controls tests passed.");
}
