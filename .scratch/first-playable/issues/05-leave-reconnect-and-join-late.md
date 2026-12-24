# 05: Leave, reconnect, and join late

**What to build:** Friends can enter an ongoing playground, leave, and reconnect without restarting the host's world or creating duplicate characters. A returning guest recovers their latest in-memory state.

**Blocked by:** 03: Steam friends playing across home networks.

**Status:** Implemented. [Six packaged loopback checks passed](../TEST-RECORD-05.md). Remaining items require two Steam accounts.

- [ ] A guest can join after the host has started playing and receives current player positions.
- [x] On guest disconnection, their character disappears immediately and the host retains their latest position and orientation in a world-scoped in-memory record.
- [ ] Reconnecting with the same authenticated Steam identity restores that record; a changed display name does not create a new survivor.
- [ ] Repeated disconnect/rejoin cycles do not leave duplicate characters, occupied phantom slots, or stale lobby entries.
- [x] A blocked return position uses a valid fallback spawn location.
- [ ] Host departure ends the session and returns guests to a usable menu with a clear explanation.
- [ ] A failed join can be followed by a successful join without restarting the application; exchange host and guest roles during verification.

