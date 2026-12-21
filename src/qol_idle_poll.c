/*
 * Final Fantasy VI - declared idle polls (host configuration, not guest state).
 */
#include "qol_idle_poll.h"

#include "snes/interp_bridge.h"

void QolIdlePollAfterConfig(void)
{
    /* $C3:1370  LDA $24 / BNE $C31370 -- the WaitFrame loop the menu and the
     * field loop spend the tail of every frame in. Reading it as a declared
     * poll lets the bridge replay the wait to the deadline instead of
     * interpreting each iteration. */
    interp_bridge_set_idle_poll(0xC31370u);
}
