# 08: Respawn and restart the chase

**What to build:** A dead player can manually respawn at a safe designated location and re-enter the chase. The host can reset the encounter for repeatable testing.

**Blocked by:** 07: Enemy contact causes shared death.

**Status:** ready-for-agent

- [ ] The death screen offers a manual respawn action that is validated by the server.
- [ ] Respawning restores alive state, movement, and the first-person view at a valid designated spawn.
- [ ] Both clients see the same respawned character, with no duplicate survivor or stale dead body used as a live target.
- [ ] Enemies can target a respawned player again.
- [ ] If all players die, each retains a working respawn action and the session remains recoverable.
- [ ] A host-only encounter reset returns participants and the three enemies to their initial encounter state, consistently on both clients.
- [ ] Verify host and guest respawn, repeated death/respawn cycles, and obstruction fallback in packaged two-player play.

