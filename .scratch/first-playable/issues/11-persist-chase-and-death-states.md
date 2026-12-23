# 11: Persist the chase and death states

**What to build:** A loaded world restores the enemies and each survivor's alive/dead state, then resumes a consistent chase that both players can observe.

**Blocked by:** 08: Respawn and restart the chase; 10: Restore guests across application restarts.

**Status:** ready-for-agent

- [ ] The host's save contains persistent enemy identities, positions, and alive states, plus each known survivor's alive/dead state.
- [ ] Loading restores the intended enemy population and positions without duplicate enemies.
- [ ] Enemy navigation and target selection are recomputed after loading instead of serializing active navigation tasks or transient actor references.
- [ ] An owner or guest saved dead returns to a death screen with a working manual respawn action.
- [ ] Living survivors recover their state and can be chased after loading; both clients agree on restored state.
- [ ] Save and reload with the guest connected, then repeat with the guest disconnected and with either player dead.
- [ ] Automated serialization checks cover enemy records and alive/dead state alongside packaged two-player verification.

