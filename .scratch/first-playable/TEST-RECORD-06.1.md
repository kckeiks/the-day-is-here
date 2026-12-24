# Ticket 06.1 zombie memory and roaming

## Results on December 24, 2026

Unreal 5.9.0 built the Editor and Win64 Development targets. The packaged chase test and all six reconnect checks passed. Host and guest agreed on the three approach positions (764, 163), (764, 37) and (873, 100) cm. No sampled enemy entered a padded obstacle. All three resumed roaming without possessed players.

Logs are in `Saved/Ticket061v2Package.log`, `Saved/Chase-20261224-020753` and `Saved/Reconnect-20261224-020820`. Two fixed-step solo runs used the same visible sprint at 700 cm/s, followed by teleports behind the barrier and opposite hidden turns. The 17 position samples matched through 520 cm of forward prediction. The world clock and positions remained frozen over 13 seconds of core ticker time, then movement resumed. The fixed-step simulation runs faster than wall time.

## Repeat the packaged checks

Run these commands from the project root with the 06.1-v2 Windows folder.

```powershell
$package = 'F:\TheDayIsHere-Builds\06.1-v2-20261224-020709\Windows'
powershell -ExecutionPolicy Bypass -File .\Scripts\Test-Chase.ps1 -Package $package
powershell -ExecutionPolicy Bypass -File .\Scripts\Test-Reconnect.ps1 -Package $package
```

The chase test runs a listen server and a late guest on one PC with Steam disabled. The host hides behind the long barrier during pursuit, then moves sideways while hidden. Each zombie must retain the original sighting and timestamp, investigate and enter search. The host returns before search expires. After guest disconnect and host retargeting, the host moves to an unreachable step, then leaves the pawn. Each zombie must pause and move at least 50 cm into a new roaming leg.

## Remaining playtest

- Launch the host with `-ZombieSeed=61` for both runs. Sprint around the barrier, keep going the first time and double back the second. Compare the projected paths before sight returns.
- Stay concealed for a full search, join during it, then emerge on opposite sides. Compare both screens and repeat with host and guest roles reversed.
