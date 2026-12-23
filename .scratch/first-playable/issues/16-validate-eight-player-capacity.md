# 16: Validate eight-player capacity

**What to build:** Validate the intended eight-player maximum, including the host, and document the actual limits of the tested build before claiming that capacity for release.

**Blocked by:** 13: Resume a saved chase with an online friend.

**Status:** ready-for-agent

- [ ] An eight-player session can spawn distinct survivors, synchronize movement and enemy targeting, and support joining, leaving, and reconnecting.
- [ ] A ninth participant is rejected clearly without displacing an existing player or corrupting session state.
- [ ] Exercise death, respawn, world save/load, and reconnect mapping at the target capacity.
- [ ] Record hardware, build, map, frame-time, and network conditions/results so the capacity claim is limited to the configuration actually tested.
- [ ] Simulated/editor clients provide an initial integration check, but do not substitute for real playtests with eight distinct Steam accounts before release support is claimed.
- [ ] Exercise separated players within the available map; explicitly schedule renewed streaming and performance validation as the open world grows.
- [ ] If real-account testing or representative hardware is unavailable, leave the corresponding acceptance items open and document that release validation is incomplete.

