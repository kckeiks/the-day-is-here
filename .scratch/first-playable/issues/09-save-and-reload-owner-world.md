# 09: Save and reload the owner's world

**What to build:** The owner can name a world, manually save it, close the application, and load their survivor's saved position and orientation before starting solo play or accepting online guests.

**Blocked by:** 04: Switch between solo and hosted play.

**Status:** Implemented. [Packaged loopback checks](../TEST-RECORD-09-11.md) cover local restart. Two-account Steam validation remains open.

- [x] The owner can create a named world, request a manual save, and choose it from a load menu.
- [x] The saved record includes persistent world and owner identities, a map identifier, and a schema version.
- [x] A successful save survives application restart and restores the owner's position and orientation.
- [ ] The same world restores the same owner survivor in offline solo and authenticated Steam hosting, without creating an extra owner record.
- [x] Loading occurs before opening the world to guests; loading into a running multiplayer session is not exposed.
- [x] Closed worlds do not advance based on elapsed real-world time.
- [x] Save/load serialization and persistent identity round trips have focused automated verification, and a packaged restart demonstrates the user-visible flow.
- [x] Baseline write/load errors are surfaced; comprehensive recovery and exit-saving behavior are delivered by ticket 12.

