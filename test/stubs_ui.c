/* Recorded stand-ins for the routines src/ui*.c calls that are not ported yet (the pattern of
 * test/stubs.h). */
#include "game.h"
#include "stubs.h"

STUB void sub_103FA(void) { TAKE(sub_103FA); replay_apply(c); }
STUB void sub_1C97A(void) { TAKE(sub_1C97A); replay_apply(c); }
STUB void sub_1C8F2(void) { TAKE(sub_1C8F2); replay_apply(c); }
STUB void sub_1A29C(void) { TAKE(sub_1A29C); replay_apply(c); }
STUB void sub_1C902(void) { TAKE(sub_1C902); replay_apply(c); }
STUB void sub_10C18(void) { TAKE(sub_10C18); replay_apply(c); }
STUB void sub_10E14(void) { TAKE(sub_10E14); replay_apply(c); }
STUB void sub_1B746(void) { TAKE(sub_1B746); replay_apply(c); }
STUB void sub_1127E(void) { TAKE(sub_1127E); replay_apply(c); }
STUB void sub_1CCF4(void) { TAKE(sub_1CCF4); replay_apply(c); }
STUB void sub_1119E(uint16_t d0, uint16_t d7, uint32_t a0)
{
    TAKE(sub_1119E); ARG16(R_D0, d0, sub_1119E); ARG16(R_D7, d7, sub_1119E); ARGADDR(R_A0, a0, sub_1119E);
    replay_apply(c);
}
STUB void sub_111B4(uint16_t d0, uint16_t d1, uint16_t d7, uint32_t a0)
{
    TAKE(sub_111B4); ARG16(R_D0, d0, sub_111B4); ARG16(R_D1, d1, sub_111B4); ARG16(R_D7, d7, sub_111B4);
    ARGADDR(R_A0, a0, sub_111B4);
    replay_apply(c);
}
STUB void sub_10AFA(uint16_t d0, uint16_t d1, uint32_t a0)
{
    TAKE(sub_10AFA); ARG16(R_D0, d0, sub_10AFA); ARG16(R_D1, d1, sub_10AFA); ARGADDR(R_A0, a0, sub_10AFA);
    replay_apply(c);
}
STUB void sub_10AF4(uint16_t d0, uint16_t d1)
{
    TAKE(sub_10AF4); ARG16(R_D0, d0, sub_10AF4); ARG16(R_D1, d1, sub_10AF4);
    replay_apply(c);
}
STUB void sub_1CE26(void) { TAKE(sub_1CE26); replay_apply(c); }
STUB void sub_1CDF4(void) { TAKE(sub_1CDF4); replay_apply(c); }
STUB void sub_1CE3A(void) { TAKE(sub_1CE3A); replay_apply(c); }
STUB void sub_1CE04(void) { TAKE(sub_1CE04); replay_apply(c); }
