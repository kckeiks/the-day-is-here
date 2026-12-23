# 12: Save on exit and recover from save failures

**What to build:** The host's normal exit saves progress, while failed writes or invalid saves produce clear recovery behavior and preserve the previous valid world save.

**Blocked by:** 09: Save and reload the owner's world.

**Status:** ready-for-agent

- [ ] Normal host exit attempts a save of the latest authoritative world snapshot before ending the session.
- [ ] Successful exit-saving is verified by relaunching and loading the latest owner position.
- [ ] A failed or interrupted write does not replace the previous valid save with incomplete data; the player sees a useful error and recovery choice when possible.
- [ ] Missing, corrupt, and incompatible saves are detected and reported clearly rather than loaded incorrectly or silently replaced.
- [ ] Schema incompatibility may require an explicit private-prototype reset, without promising automatic migrations.
- [ ] Tests simulate failed writes and malformed/incompatible data and demonstrate that a prior valid save remains loadable.
- [ ] Manual saves remain available; periodic autosaving is not introduced, and crash recovery guarantees only the last successfully saved snapshot.

