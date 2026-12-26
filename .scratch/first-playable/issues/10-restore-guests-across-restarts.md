# 10: Restore guests across application restarts

**What to build:** After the host saves and restarts a world, returning friends recover their own saved survivor positions. Each world has its own guest records.

**Blocked by:** 05: Leave, reconnect, and join late; 09: Save and reload the owner's world.

**Status:** Implemented. [Packaged loopback checks](../TEST-RECORD-09-11.md) cover local restart. Two-account Steam validation remains open.

- [x] A manual host save includes records for currently connected guests and guests who disconnected before the save.
- [ ] After both applications close and the host loads the world, a guest rejoins with the same authenticated Steam identity and recovers their own position and orientation.
- [x] Different guest identities do not receive each other's records, and a display-name change does not affect identity matching.
- [x] A first-time visitor starts at the default spawn; visiting another world creates a separate world-specific survivor.
- [x] Invalid or obstructed saved positions use a safe fallback without losing the player's identity.
- [x] Guests do not receive a separate authoritative copy of the shared world, and disconnected records are written on the next world save rather than requiring an autosave on disconnect.
- [x] Focused automated checks cover world-scoped identity mapping, and packaged playtests cover active and previously disconnected guests.

