/*
 * Declared idle polls for this title.
 *
 * The menu loop's vblank wait is `LDA $24 / BNE` (bank $C3, $C31370): a direct-
 * page read the quiescent detector deliberately treats as live (decompressors
 * poll direct page too), so an interpreted run of that loop spins to the frame
 * deadline instead of replaying the wait. Declaring the poll instruction lets
 * the bridge replay it at the same clocks. See snesrecomp docs/IDLE_POLL.md.
 */
#ifndef QOL_IDLE_POLL_H
#define QOL_IDLE_POLL_H

void QolIdlePollAfterConfig(void);

#endif
