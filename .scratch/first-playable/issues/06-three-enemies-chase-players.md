# 06: Three enemies chase players

**What to build:** Three placeholder enemies chase the nearest available player around arena obstacles, with the same enemy movement visible to host and guest.

**Blocked by:** 02: Two players moving in one world.

**Status:** ready-for-agent

- [ ] Exactly three placeholder enemies are present in a newly started test encounter.
- [ ] The server chooses targets and controls enemy navigation and gameplay movement.
- [ ] Enemies always know player positions and choose the nearest available living target; until death exists, connected players are treated as living.
- [ ] Enemies navigate around simple obstacles and move slightly slower than a running player.
- [ ] Enemies retarget when their target disconnects and remain stable when there are no available targets.
- [ ] Host and guest see consistent enemy positions and chases in packaged local-network play.
- [ ] Sight, hearing, stealth, stamina, weapons, and horde-scale behavior are outside this ticket.

