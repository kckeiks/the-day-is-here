# 18: Show and use player stamina

**What to build:** Players can see their exact stamina, exhaust it by sprinting, recover it by resting from sprinting, and keep the same stamina when they resume a session.

**Blocked by:** 17: Show player health and identity.

**Status:** ready-for-agent

- [ ] The local HUD shows a labeled stamina bar with its exact value out of 100. New and respawned survivors start at 100.
- [ ] A full bar allows five seconds of continuous sprinting. At zero, the player falls back to walking. After exhaustion, sprinting requires releasing and pressing the sprint control again with stamina available.
- [ ] After a one-second delay without sprinting, stamina begins to refill and takes five seconds to refill from empty. Dead and disconnected survivors' stamina stays frozen.
- [ ] The host preserves each survivor's exact stamina on save/load and reconnect, and restored stamina drives sprint behavior.
- [ ] In a packaged two-player test, verify depletion, forced walking, recovery, and exact restoration of a guest's partially depleted stamina, with the host's value tracked separately.
- [ ] Complete this ticket before the Ticket 13 playtest.