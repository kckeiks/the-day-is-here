# First playable: co-op survival playground

Status: Confirmed plan; Ticket 01 implementation in progress

Confirmed by the user after the grilling interview on 2026-12-23.

## Goal

Two people can launch the same Windows build, host and join a shared first-person
world over the internet, run from placeholder enemies, die on contact, and resume
a saved session later.

This is the technical foundation for a future open-world survival game set in
Maine. Its initial map is a small test arena with a floor, obstacles, and spawn
points. Characters and enemies use simple placeholder geometry.

## Product context

The eventual game begins on an ordinary day in Maine. News of a fictional
US-China war and a biological outbreak gives players a limited opportunity to
prepare before infection and societal collapse reach their community. Players
choose supplies, shelter, and a survival plan, then experience the consequences
as their surroundings deteriorate.

Construction and repair center on manufactured materials found in the world:
dimensional lumber, plywood, fasteners, and tools. Repairing and reinforcing
existing houses is a central goal alongside eventual construction from scratch.
The first playable establishes the shared world these systems will use.

## Confirmed decisions

- Unreal Engine 5, using a stable version pinned before project creation.
- A C++ project with a first-person character; Blueprints for visual assembly,
  content references, and tuning. Keep gameplay rules in readable C++.
- Windows is the initial release, primary Unreal development, and packaged-test
  platform. Both testers have Windows PCs available; designate the Windows build
  machine during setup. Linux can remain available for source editing and other
  supporting work.
- Steam is the intended commercial storefront. Use Unreal's Steam integration
  for online sessions and player identity, with Steam Sockets as the proposed
  transport to validate against the pinned engine.
- Eight players is the maximum co-op target, including the host. Two players are
  the initial acceptance target. Validate eight-player operation and performance
  before claiming support for that capacity in a release.
- A listen server: one player hosts and also plays. The host owns simulation and
  saves. Leaving the host ends the session; host migration is outside this slice.
- Online sessions are friends-only and support joining an ongoing game.
- Players can explore independently without a mandatory host-distance tether in
  the eventual open world. The initial test arena stays small.
- Worlds support offline solo play and online hosting. The owner keeps the same
  survivor and progress when switching between these modes. Characters belong to
  individual worlds; survivors and equipment do not transfer between hosts' worlds.
- Unloaded worlds remain frozen. Offline solo menus pause simulation; online
  hosted worlds continue running while any player, including the host, uses a menu.
- A disconnecting guest's character disappears immediately. The host records the
  guest's latest state in memory and restores it on reconnect, with a safe-position
  fallback if needed. Persist that record on the next world save.
- Movement uses Unreal's character movement system. The server controls enemy
  decisions, death, respawn, and persistent state.
- Local host-owned save files. Loading happens before guests join. Loading into
  an active session and transferring worlds between hosts are outside this slice.
- Manual saves and save-on-normal-host-exit are sufficient initially. A crash can
  lose progress since the last successful save. Periodic autosaving comes later.
- Private prototype updates may explicitly invalidate saves. Revisit compatibility
  expectations before paid Early Access; prototype resets do not establish a paid
  release policy.
- Defer paying for the game's own Steam app until movement, internet co-op,
  chasing, and basic saves work. Share early Windows builds directly and use the
  shared Steam development App ID for integration experiments.
- The destination repository is the existing private GitHub repository
  [kckeiks/the-day-is-here](https://github.com/kckeiks/the-day-is-here). Use Git LFS
  for binary assets.
- Local Markdown issues under `.scratch/`, as selected by the user. This document
  is the confirmed spec; implementation tickets can be split out from it.

The initial Windows baseline is Unreal Engine 5.9.0, Visual Studio 2022 17.14, MSVC 14.44, and Windows SDK 10.0.22621.0. Packaging validation and the exact Steam plugin configuration remain implementation-time technical checks.

## Iteration 0: reproducible project and Windows build

Deliver a minimal Unreal C++ project and a repeatable build/run workflow.

- Designate the Windows build machine and install the required toolchains for the
  confirmed Windows-first Unreal workflow.
- Pin the engine version and create a small test map.
- Configure Git ignores and Git LFS for Unreal binary assets before committing
  assets. Keep engine installations, generated output, and local credentials out
  of the repository.
- Document how to open, build, package, and launch the project.
- Inspect the existing private GitHub repository, preserve any remote contents,
  and connect and push the project and plan once repository access is available.
- Configure separate local/editor and Steam development networking paths.
  Initial Steam integration experiments use shared development App ID 480; it is
  not the game's release identity or private distribution channel. Defer paid
  Steam app registration to iteration 5.
- Establish a stable player identity approach before implementing persistence.
  Use the authenticated Steam player ID for Steam sessions behind a small internal
  identity type. If local development profiles are needed, persist a generated
  profile ID and map it explicitly. Display names and connection IDs must not be
  save keys.
- Explicitly map the world's owner record across offline play and authenticated
  Steam hosting so switching modes cannot create a second owner character.

Acceptance: a fresh checkout can produce a Windows build, and both testers can
launch that packaged build without installing the Unreal Editor.

## Iteration 1: two players in one shared playground

- Host or join a session on a local network/direct connection for the first
  networking checkpoint.
- Spawn a first-person character for each player. Show a simple dummy body to
  other players.
- Support looking, walking, running, jumping, and collision with the map.
- Give players distinct names or colors so each tester is identifiable.
- Handle guest disconnect and reconnect without leaving a duplicate character.
- Add the offline solo and hosted menu pause rules. Switching the same world from
  solo to hosting must not reset its owner character.
- Start with two editor instances for fast feedback, then test separate packaged
  processes and two machines.

Acceptance: both testers see each other's movement and collision correctly. A
guest can leave and rejoin. Test host and guest roles in both directions.

## Iteration 2: real internet co-op through Steam

- Add a minimal Host / Join / Leave flow with visible connection errors.
- Configure Unreal's Online Subsystem Steam for sessions/lobbies, authenticated
  player identity, friends-only access, and friend invitations. Validate Steam
  Sockets as the network transport with the pinned engine version.
- Verify NAT traversal/relay behavior as part of connectivity, rather than
  assuming session discovery makes the game reachable.
- Implement a Steam friend-invite or join-friend flow. Test with distinct Steam
  accounts on the two Windows PCs, including overlay behavior and joining while
  already in the game.
- Keep local/editor networking available for fast development without requiring
  multiple Steam accounts on one development machine.
- Handle an unavailable session and host shutdown with a clear return to the menu.
- Allow late joins and send the current shared state to the joining player.

Acceptance: the two testers, on separate home networks, join the same packaged
Windows build using Steam friend invitations and play together without relying
on an editor connection or routine router port forwarding. Swap host roles and
repeat. Both testers must use the same supported network transport and build.
Late joining and reconnecting must work without restarting the host's world.

## Iteration 3: chase, contact death, and respawn

- Add three placeholder enemies that chase the nearest visible, reachable living player
  around simple obstacles at 80% of sprint speed. Walls block eye-level sight.
  Investigate the last sighting and search nearby after losing sight. Roam without a trail. Hearing, stealth systems and stamina are deferred.
- Run enemy targeting, movement decisions, and contact-death checks on the server.
- Replicate enemy movement and player alive/dead state to both players.
- On contact, mark the player dead, disable their movement, and display a simple
  death screen. A manual respawn action returns them to a safe spawn point.
- Enemies ignore dead players and choose another living target when available.
- Show a shared reset control available to the host for repeatable playtests.

Acceptance: both players see the same chases and deaths. Contact with either the
host or guest kills that player once. Respawn works, enemies retarget, and both
players dying does not leave the session stuck.

## Iteration 4: save, close, load, and rejoin

- Let the host create a named world save and load it from the menu.
- Save on normal host exit as well as on explicit manual requests. Surface save
  failures and preserve the previous valid save. Guest disconnect updates the
  host's in-memory record, without adding a separate disk-autosave requirement.
- Save a schema version, map identifier, world ID, player records, and enemy
  records. Use persistent IDs distinct from transient runtime object references.
- Save each known player's position, orientation, and alive/dead state, including
  records for players who have disconnected. Record departing players' state on
  the host so a later manual save includes it.
- Save enemy identity, position, and alive state. Recompute navigation and chase
  targets after loading; do not serialize active pathfinding tasks.
- Preserve a previous valid save during writes and report missing, incompatible,
  or corrupt saves without silently replacing them.
- Restore the host's world before opening it for guests. When a guest rejoins,
  restore their own saved record; unknown players start at the default spawn.
- Validate saved spawn positions and fall back to a safe location if obstructed.
- Loaded dead players retain the normal manual respawn option.
- Associate guest records with authenticated Steam IDs in Steam sessions. The
  host still owns the world save; each guest does not receive a separate copy of
  the shared world. Steam Cloud synchronization is a later optional addition.
- Keep offline and online owner progress unified and scope guest records to the
  world they joined. A first visit to another world creates a separate survivor.
- Do not advance world time for the period between closing and reloading it.

Acceptance: save with both players in distinct locations, close both applications,
restart the host, load, and reconnect the guest. Each player regains their own
state and both see the restored enemies. Repeat with a dead player and with a
guest who disconnected before the save. Test a failed/corrupt load separately.
Verify save-on-normal-exit and switching the owner's world between offline solo
and online hosting. Incompatible prototype schemas must be rejected with a clear
message rather than loaded incorrectly.

## Iteration 5: private Steam delivery and updates

- After the foundation works, complete Steamworks onboarding and register the
  game's own app, then configure Windows depots, the launch executable, and
  required redistributables. The app fee is not a prerequisite for the preceding
  directly shared build and development integration tests.
- Upload a build to a private test branch and grant both testers legitimate game
  access through developer access or appropriate testing keys. A branch password
  alone does not grant ownership/access to the app.
- Install and launch through the Steam client on both Windows PCs.
- Upload a second build and check installation of the update, version mismatch
  handling during joining, and preservation of existing local saves when schemas
  are compatible. Explicitly reject incompatible saves if an update resets them.
- Retest friend invitations with the game's own App ID. Use Steam Playtest later
  if a broader external testing cohort is needed.

Acceptance: both testers install, launch, update, host, join, and resume a saved
world through Steam before any public sale. This checkpoint can move earlier if
the game's App ID becomes available, but does not block earlier co-op tests.

Store artwork, pricing, public Coming Soon visibility, Valve review, and release
timing form a separate commercial-release track. Recheck current Steamworks
requirements when scheduling it. Steam Cloud and achievements can follow the
first playable; Cloud sync moves save files between one user's machines and does
not implement shared-world hosting or host migration.

## Testing throughout

- Do not treat two editor windows as proof that packaged internet co-op works.
- Exercise server behavior through both host and guest actions.
- Test late joins, reconnects, host departure, and saved-player identity.
- Check that late joiners see existing enemy and player death states once those
  systems exist, including after the host has loaded a saved world.
- Exercise offline pause versus online menu behavior, and owner identity across
  offline and online play.
- Once basic movement works, use network emulation with meaningful latency and
  packet loss to find synchronization issues before adding more systems.
- Keep focused automated coverage for save serialization, schema handling, and
  persistent-ID mapping. Use packaged two-player playtests for the end-to-end
  networking, movement, and chase loop.
- Initial two-player success is not eight-player validation. Add an eight-client
  integration and performance checkpoint before release, including players in
  separate areas as the map grows. Simulated clients supplement real playtests.

## Scope after this foundation

The next proposed gameplay slice is picking up and carrying one real construction
material, then using it with a tool to barricade one window. Its placement,
resource consumption, and saved state must work for both players.

The first playable does not yet include a Maine town, civilian society, outbreak
progression, shopping, full inventory, combat weapons, vehicles, large hordes,
structural physics, or an extensive crafting system. Those follow a working,
repeatably testable shared world.

## Setup checks remaining

- Ned's Windows PC is the initial build machine. Verify its packaging workflow and confirm adequate SSD workspace.
- GitHub connector access is verified, including write permission. The destination
  is private, was empty before publishing this plan, and uses `main` as its default
  branch. The initial local Git checkout exists; verify authenticated Git and Git LFS access from normal Windows PowerShell before the clean-checkout test.
- Local Git and Git LFS filters are installed; clean-checkout asset retrieval remains an acceptance test.
- Verify Steam development integration against the pinned engine version. Schedule
  paid app onboarding and private Steam distribution after the functional slice.

## Technical references

- [Unreal First Person template](https://dev.epicgames.com/documentation/en-us/unreal-engine/first-person-template-in-unreal-engine)
- [C++ and Blueprints](https://dev.epicgames.com/documentation/en-us/unreal-engine/coding-in-unreal-engine-blueprint-vs-cplusplus)
- [Networking overview](https://dev.epicgames.com/documentation/en-us/unreal-engine/networking-overview-for-unreal-engine)
- [Online Subsystem Steam](https://dev.epicgames.com/documentation/en-us/unreal-engine/online-subsystem-steam-interface-in-unreal-engine)
- [Steam Sockets transport](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-steam-sockets-in-unreal-engine)
- [Testing on Steam](https://partner.steamgames.com/doc/store/testing)
- [Steam Direct onboarding](https://partner.steamgames.com/steamdirect/)
- [Steam Cloud](https://partner.steamgames.com/doc/features/cloud)
- [Multiplayer testing and session-interface limitations](https://dev.epicgames.com/documentation/en-us/unreal-engine/testing-and-debugging-networked-games-in-unreal-engine)
- [Network emulation](https://dev.epicgames.com/documentation/unreal-engine/using-network-emulation-in-unreal-engine)
- [Saving and loading](https://dev.epicgames.com/documentation/unreal-engine/saving-and-loading-your-game-in-unreal-engine)
- [Linux development and supported cross-compilation direction](https://dev.epicgames.com/documentation/unreal-engine/linux-development-requirements-for-unreal-engine)
