# 07: Enemy contact causes shared death

**What to build:** An enemy touching either player causes a server-confirmed death that both clients observe. The dead player stops controlling movement and sees a death screen.

**Blocked by:** 06: Three enemies chase players.

**Status:** ready-for-agent

- [ ] The server validates enemy contact and transitions the touched player from alive to dead once.
- [ ] Both host and guest receive consistent alive/dead state for the affected player.
- [ ] The dead player's movement input is disabled and a simple death screen is displayed to that player.
- [ ] Enemies ignore dead players and retarget a living player when one is available.
- [ ] Repeated overlap/contact events do not repeatedly kill the same dead player.
- [ ] Contact works identically against the host and against the guest, and having no living targets does not crash or destabilize the session.
- [ ] A late local-network join receives existing death states correctly; manual respawn is delivered by the next ticket.

