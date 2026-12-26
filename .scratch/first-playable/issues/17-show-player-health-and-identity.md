# 17: Show player health and identity

**What to build:** Players can see their own name and exact health and identify living and dead teammates. Enemy hits remove visible health, and each survivor's health is restored when they reload or reconnect.

**Blocked by:** 11: Persist the chase and death states.

**Status:** ready-for-agent

- [ ] The local HUD shows the player's name and a labeled health bar with its exact value out of 100. It shows the name and alive/dead status of each connected teammate and removes the teammate when they disconnect.
- [ ] New and respawned survivors have 100 health. On the server, each enemy deals 25 damage on entering contact with a living survivor. Continuous contact with the same enemy counts as one hit until contact breaks. Hits by different enemies apply independently, including simultaneous hits.
- [ ] At zero health, the established death and manual respawn flow applies. Host and guest agree on the outcome and repeated contact cannot kill a dead survivor again.
- [ ] After 10 seconds without a hit, living survivors recover 1 health every 5 seconds up to 100. A hit restarts the delay.
- [ ] Saving, reloading, and reconnecting restore each survivor's exact health and alive/dead state. A disconnected or dead survivor does not regenerate health.
- [ ] Clear the existing prototype world saves for this change during development rollout. Verify the new save format on fresh worlds and confirm that new saves can be loaded repeatedly.
- [ ] In a packaged two-player test, verify one enemy's repeated entry and sustained contact, multiple enemies hitting the same player, regeneration, death at zero, respawn, and restoration of a damaged guest's health after a saved restart.
- [ ] Complete this ticket before the Ticket 13 playtest.