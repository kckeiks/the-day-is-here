# Ticket 06 chase checks

## Build 06-v3

UE 5.9.0 Editor and Win64 Development built on December 24, 2026. TheDayIsHere-Ticket06-Reach-20261224-013052.zip contains 54 files and 402,476,136 bytes. SHA-256 is 0DD16FDD320B61D45E4594C10DF5406D700983DD8AC314B37CE84CC19E80E2A5.

The two-process loopback chase test passed. The enemies ran at approximately 560 cm/s, stopped when the host moved behind the barrier and ignored a closer hidden guest. With the guest in the middle of a low step and still visible, all three moved toward the farther host. They reacquired the guest on the ground, returned to the host after disconnect and stopped when the host alone was out of reach. Both processes reported the same three guest approach positions. See Saved/Chase-20261224-013252 and Saved/Ticket06ReachPackage.log.

## Reproduce from the project root

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Test-Chase.ps1 -Package .\Artifacts\Windows-20261224-013052
```

## Earlier build 06-v1, before sight and reachability changes

- The packaged host had three enemies throughout. They stayed still while the host was unpossessed, approached the host, then chased the closer guest around the long barrier. No sampled position was inside a padded obstacle.
- The late-joining client received movement and agreed with the host on all three final XY positions in centimeters, rounded to (-36, 1163), (-37, 1037) and (73, 1100).
- After the guest disconnected, all three reached the host across the arena. The host then moved onto a tall block and the enemies approached its edges. All six reconnect regression checks passed separately.
- Evidence is in Saved/Ticket06Package.log, Saved/Chase-20261224-011639 and Saved/Reconnect-20261224-011641. A standalone render in the package's TheDayIsHere/Saved/Agent/Chase.png confirms the red enemy is visible.

Both network tests used two processes on one Windows PC with Steam disabled. The checks measure actor positions. For a visual two-PC check, split up, cross behind the long barrier and compare chases on both screens. Hold Shift to pull away. Stop running and let the nearest enemy catch up. Contact is harmless until ticket 07.
