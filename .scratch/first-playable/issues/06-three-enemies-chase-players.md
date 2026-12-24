# 06: Three enemies chase players

**What to build:** Three placeholder enemies chase the nearest available player around arena obstacles, with the same enemy movement visible to host and guest.

**Blocked by:** 02: Two players moving in one world.

**Status:** Implemented. [Packaged loopback chase and reconnect tests passed](../TEST-RECORD-06.md).

- [x] Exactly three placeholder enemies are present in a newly started test encounter.
- [x] The server chooses targets and controls enemy navigation and gameplay movement.
- [x] Enemies choose the nearest visible, reachable living target and stop if no player qualifies. Connected players count as living until death exists.
- [x] Enemies navigate around simple obstacles at 80% of sprint speed.
- [x] Enemies retarget when their target disconnects and remain stable when there are no available targets.
- [x] Host and guest see consistent enemy positions and chases in packaged local-network play.
- [x] Hearing, stealth systems, stamina, weapons, and horde-scale behavior are outside this ticket.

