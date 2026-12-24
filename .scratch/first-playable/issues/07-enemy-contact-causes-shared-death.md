# 07: Enemy contact causes shared death

**What to build:** An enemy touching either player causes a server-confirmed death that both clients observe. The dead player stops controlling movement and sees a death screen.

**Blocked by:** 06: Three enemies chase players.

**Status:** Implemented in 08-v1. [Packaged loopback checks passed](../TEST-RECORD-07-08.md). Two-PC visual playtest pending.

- [x] The server validates enemy contact and transitions the touched player from alive to dead once.
- [x] Both host and guest receive consistent alive/dead state for the affected player.
- [x] The dead player's movement input is disabled and a simple death screen is displayed to that player.
- [x] Enemies ignore dead players and retarget a living player when one is available.
- [x] Repeated overlap/contact events do not repeatedly kill the same dead player.
- [x] Contact works identically against the host and against the guest, and having no living targets does not crash or destabilize the session.
- [x] A late local-network join receives existing death states correctly; manual respawn is delivered by the next ticket.

