# Ticket 05 reconnect checks

## Local Windows Development test

UE 5.9.0 Editor and Win64 Development built on December 24, 2026. All six host checks passed. The guest returned at (-625, 255, 98) with pitch -12 and yaw 65 degrees. With the host blocking that point, the guest returned at (-1000, 0, 98.15). The host retained its pawn throughout. See Saved/Ticket05Package.log and Saved/Reconnect-20261224-010827/Host.log.

TheDayIsHere-Ticket05-Reconnect-20261224-010622.zip contains 54 files, 402,461,227 bytes. SHA-256 is E9DD5A60362B68FEC5AF624BEA56F205CCA0F03E279DEE3F9EC9CCC0C3B1BE41.

Run from the repository root against the directory containing the packaged launcher.

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Test-Reconnect.ps1 -Package .\Artifacts\Windows-20261224-010622
```

The unattended loopback host moves away from spawn before three separate clients join. The test substitutes one guest ID on that host. Normal LAN has no account recovery. Each even step checks two pawns and two player states. Each odd step checks one of each after disconnect. All six checks require the original host pawn. Step 2 checks a non-default position, pitch and yaw. Step 3 moves the host onto the guest's spot. Step 4 checks for a return at an arena start.

## Pending Steam checks

Use separate Steam accounts on different networks with the same ZIP. Repeat with the roles reversed.

1. Move the host behind a barrier before the guest joins. Check both views against the current positions and verify two connected players.
2. Move the guest, look up and turn. Leave Game. Check that the body disappears and the host count drops to one. Change the guest display name and rejoin. Verify position and view on the guest screen.
3. Repeat three times. Verify a single host listing, an open slot after leaving and no duplicate bodies. Have the host stand on the return spot for one cycle.
4. Stop hosting while connected. Verify that the guest sees a connection message and can play solo. Resume hosting the same world and rejoin. Repeat with the host quitting entirely. A new world should start with no guest history.
5. Stop hosting after discovery but before Join. Try the stale result. Start hosting again, then refresh and join successfully without restarting the guest.
