# Ticket 06.1 zombie memory and roaming

## Results on December 24, 2026

Unreal 5.9.0 built the Editor and Win64 Development targets. The packaged chase test and all six reconnect checks passed. Host and guest agreed on the three approach positions (764, 163), (764, 37) and (873, 100) cm. No sampled enemy entered a padded obstacle. All three resumed roaming without possessed players.

Logs are in `Saved/Ticket061v3Package.log`, `Saved/Chase-20261224-021542` and `Saved/Reconnect-20261224-021501`. Two fixed-step solo runs used the same visible sprint at 700 cm/s, followed by teleports behind the barrier and opposite hidden turns. All 27 position samples matched through the projected movement and into search. After the maximum search period, all three moved at roaming speed. To keep the host hidden from every search point, the test disables pawn collision and parks the pawn inside a pillar after the first 520 cm of prediction. The world clock and positions remained frozen over 13 seconds of core ticker time, then movement resumed. The fixed-step simulation runs faster than wall time.

The second multiplayer run in `Saved/Chase-20261224-021642` passed with both logs confirming 80 ms outgoing packet lag and 2% packet loss. An earlier delayed run joined after two zombies had rounded the barrier and lost sight of the guest. The emulated run now starts the connection earlier. The test still requires an active search just before the guest arrives and all three targeting the guest at the next check. Slow startup can miss that visibility window.

## Repeat the packaged checks

Run these commands from the project root with the 06.1-v3 Windows folder.

```powershell
$package = Join-Path $PWD 'Artifacts\TheDayIsHere-06.1-v3-Win64'
if (!(Test-Path -LiteralPath $package)) {
    Expand-Archive -LiteralPath '.\Artifacts\TheDayIsHere-06.1-v3-Win64.zip' -DestinationPath $package
}
powershell -ExecutionPolicy Bypass -File .\Scripts\Test-Chase.ps1 -Package $package
powershell -ExecutionPolicy Bypass -File .\Scripts\Test-Chase.ps1 -Package $package -EmulateNetwork
```

The six reconnect checks used the local ticket 05 changes, including Scripts/Test-Reconnect.ps1 and PlaygroundReconnectTest.cpp. Those files are separate from this commit. Run that script with the same -Package argument only on a build that includes ticket 05.

The chase test runs a listen server and a late guest on one PC with Steam disabled. The host hides behind the long barrier during pursuit, then moves sideways while hidden. Each zombie must retain the original sighting and timestamp, investigate and enter search. The test launches the guest after search begins. The guest interrupts the search while the host is concealed, then the roles reverse. After guest disconnect and host retargeting, the host moves to an unreachable step, then leaves the pawn. Each zombie must pause and move at least 50 cm into a new roaming leg.

## Remaining playtest

- Repeat on two PCs through Steam. The automated runs used two local processes and no Steam.

- Launch the host with `-ZombieSeed=61` for both runs. Sprint around the barrier, keep going the first time and double back the second. Compare the projected paths before sight returns.
- Stay concealed for a full search, join during it, then emerge on opposite sides. Compare both screens and repeat with host and guest roles reversed.
