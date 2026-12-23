# 09: Save and reload the owner's world

**What to build:** The owner can name a world, manually save it, close the application, and load their survivor's saved position and orientation before starting solo play or accepting online guests.

**Blocked by:** 04: Switch between solo and hosted play.

**Status:** ready-for-agent

- [ ] The owner can create a named world, request a manual save, and choose it from a load menu.
- [ ] The saved record includes persistent world and owner identities, a map identifier, and a schema version.
- [ ] A successful save survives application restart and restores the owner's position and orientation.
- [ ] The same world restores the same owner survivor in offline solo and authenticated Steam hosting, without creating an extra owner record.
- [ ] Loading occurs before opening the world to guests; loading into a running multiplayer session is not exposed.
- [ ] Closed worlds do not advance based on elapsed real-world time.
- [ ] Save/load serialization and persistent identity round trips have focused automated verification, and a packaged restart demonstrates the user-visible flow.
- [ ] Baseline write/load errors are surfaced; comprehensive recovery and exit-saving behavior are delivered by ticket 12.

