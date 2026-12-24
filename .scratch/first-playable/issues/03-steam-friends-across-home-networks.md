# 03: Steam friends playing across home networks

**What to build:** Two friends on separate home networks can host and join the same directly shared Windows build through Steam development integration, before registering a paid Steam app.

**Blocked by:** 02: Two players moving in one world.

**Status:** Remote join and movement confirmed with Ned hosting. [Role swap and remaining checks](../TEST-RECORD-03.md).

- [x] The pinned engine's Steam session/lobby integration and compatible Steam Sockets configuration initialize successfully in packaged Windows builds.
- [ ] The testers use separate Steam accounts and shared development App ID 480; instructions explain that this is a development identity, not the game's own distribution channel.
- [ ] A host creates a friends-only session and a friend joins through an invitation or supported join-friend flow.
- [x] Development sessions are distinguished from unrelated projects sharing the development App ID.
- [ ] Both testers connect from separate home networks without routine router port forwarding; verify actual transport connectivity as well as session discovery.
- [ ] The same build supports swapping host roles, and local/editor networking remains available.
- [ ] Unavailable sessions and connection failures show a useful error rather than leaving the player stuck.

