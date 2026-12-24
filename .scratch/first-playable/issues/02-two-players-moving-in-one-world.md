# 02: Two players moving in one world

**What to build:** One player hosts a local-network playground and another joins it. Both can move around the same arena and see the other player's dummy body.

**Blocked by:** 01: Packaged Windows playground.

**Status:** Two-PC movement confirmed with Ned hosting over Steam. [Role swap and remaining checks](../TEST-RECORD-02.md).

- [x] A minimal host and direct/local-network join flow starts a listen-server session with two distinct player characters.
- [x] Each player has a first-person camera and sees the other player's identifiable placeholder body.
- [ ] Walking, running, jumping, and collision with arena geometry agree between host and guest.
- [x] Character movement uses Unreal's networking support, with authoritative gameplay state owned by the server.
- [ ] The test succeeds in separate packaged Windows processes on two machines, with host and guest roles exchanged.
- [ ] Editor multi-instance testing remains available for fast development.

