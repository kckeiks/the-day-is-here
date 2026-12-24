# Advanced stealth and hearing

**What to build:** Let players trade speed for stealth. A zombie can notice movement in its peripheral vision or investigate a sound behind cover. Players can mislead it by moving quietly after making noise.

**Depends on:** [06.1 — Zombie memory, investigation, search and roaming](../first-playable/issues/06.1-zombie-memory-search-and-roaming.md)

**Status:** backlog

## Acceptance checks

- [ ] Give each zombie a forward field of view, weaker peripheral detection and a blind area behind it. Solid walls continue to block sight. A quiet player can pass behind a zombie without automatic detection.
- [ ] Generate noise events on the server from actual movement and actions. Walking is quieter than sprinting. Jump landings and mantles produce distinct, tunable events. Standing still produces no footfalls.
- [ ] Tune hearing by loudness, distance and intervening barriers. A nearby sprint can draw attention through a wall while quiet movement at the same distance can go unnoticed.
- [ ] Each zombie that hears an event investigates the perceived sound location using the 06.1 search behavior. A sound alone never grants visual contact, continuous tracking or knowledge of the player's later position.
- [ ] A visible, reachable player takes priority over a sound. New audible evidence can redirect an investigation. Expire stale sounds and prevent repeated footsteps from causing rapid target switching.
- [ ] Keep detection and decisions on the server. Host and guest actions produce equivalent responses. A late joiner sees the current behavior without replaying old sounds.

## Playtest scenarios

1. Pass the same zombie from the front, side and rear. Repeat at a walk and a sprint to isolate the effects of vision and hearing.
2. Sprint behind a wall, stop, then quietly double back. Verify the zombie checks the sound location and can be fooled until it sees or hears fresh evidence.
3. Have one player make noise while the other is visible and reachable. Hide the visible player, make another noise and compare the response. Swap roles.

Start with existing movement controls. Tune detection ranges and event strengths in the arena before adding new movement modes or environmental distractions.
