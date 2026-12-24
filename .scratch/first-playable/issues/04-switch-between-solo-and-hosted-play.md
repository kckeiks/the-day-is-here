# 04: Switch between solo and hosted play

**What to build:** The world owner can play alone offline or host that world online while retaining the same in-memory survivor and progress. Menus pause only offline solo gameplay.

**Blocked by:** 03: Steam friends playing across home networks.

**Status:** Implemented. [Packaged solo and hosting checks passed](../TEST-RECORD-04.md). Direct friend discovery and rejoin need a two-PC test.

- [x] Offline solo play can start without Steam connectivity.
- [x] The owner can change between offline solo and Steam hosting without creating a different owner survivor or resetting their current position and orientation.
- [x] Owner identity remains stable when changing between a local profile and authenticated Steam identity; display names and temporary connection IDs are not identity keys.
- [x] Opening the offline solo pause menu freezes gameplay simulation and closing it resumes gameplay.
- [x] Opening a menu in an online hosted session does not pause the world, including when the host opens it or is its only current player.
- [x] Verify the mode switch and pause behavior in packaged builds; persistence across application restarts is delivered by later save tickets.

