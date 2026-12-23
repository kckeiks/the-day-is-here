# 13: Resume a saved chase with an online friend

**What to build:** Two friends can complete the full shared survival-playground loop in packaged Windows builds: play, die, respawn, save, close, load, reconnect, and continue the same chase.

**Blocked by:** 11: Persist the chase and death states; 12: Save on exit and recover from save failures.

**Status:** ready-for-agent

- [ ] Use matching packaged Windows builds and separate Steam accounts on separate home networks; verify without routine router port forwarding.
- [ ] A late join during an active chase receives the current enemies, survivor positions, and existing death states.
- [ ] Save with players in distinct locations, close both applications, load on the host, and reconnect the guest; each recovers their own state and sees the restored enemies.
- [ ] Repeat with a guest disconnected before saving, a dead survivor, normal host exit, and a manual save.
- [ ] Verify offline-to-online owner continuity, offline menu pause, online menu non-pause, blocked spawn fallback, and no time advancement while the world is closed.
- [ ] Exercise meaningful latency and packet loss, including a documented representative latency/loss profile, and fix state-convergence or lifecycle defects found.
- [ ] Exchange host and guest roles and record build identity, test conditions, results, and remaining limitations.
- [ ] Treat this as the first-playable completion gate; it requires no paid game App ID.

