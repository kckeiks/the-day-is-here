# 08: Respawn and restart the chase

**What to build:** A dead player can manually respawn at a safe designated location and re-enter the chase. The host can reset the encounter for repeatable testing.

**Blocked by:** 07: Enemy contact causes shared death.

**Status:** Implemented in 08-v1. [Packaged loopback checks passed](../TEST-RECORD-07-08.md). Two-PC visual playtest pending.

- [x] The death screen offers a manual respawn action that is validated by the server.
- [x] Respawning restores alive state, movement, and the first-person view at a valid designated spawn.
- [x] Both clients see the same respawned character, with no duplicate survivor or stale dead body used as a live target.
- [x] Enemies can target a respawned player again.
- [x] If all players die, each retains a working respawn action and the session remains recoverable.
- [x] A host-only encounter reset returns participants and the three enemies to their initial encounter state, consistently on both clients.
- [x] Verify host and guest respawn, repeated death/respawn cycles, and obstruction fallback in packaged two-player play.

