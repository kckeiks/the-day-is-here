# Tickets 07 and 08 · Contact death, respawn and reset

## Packaged checks

From the project root, run these commands against the Win64 Development package.

```powershell
$package = (Resolve-Path .\Saved\StagedBuilds\Windows).Path
.\Scripts\Test-Encounter.ps1 -Package $package
.\Scripts\Test-Encounter.ps1 -Package $package -EmulateNetwork
.\Scripts\Test-Chase.ps1 -Package $package
.\Scripts\Test-Reconnect.ps1 -Package $package
```

The encounter check launches a listen server and a late guest on loopback with Steam and rendering disabled. The guest starts only after the host dies. Both processes must see both deaths and both recoveries. The first recovery uses the HUD click handler and checks cursor state. The second uses the R binding. The test holds the enemies still for the first respawn so the host occupies the safest start. The guest must use the next clear start. It then puts two enemies on clear approaches to the two survivors and resumes pursuit. After the second wipe, both players send stale requests from the first death. They must remain dead until R is pressed again. A live host reset follows recovery. Both peers check all three enemy starts and both player starts while enemies are stationary.

The chase fixture disables lethal contact during its multiplayer pursuit measurements. The encounter fixture keeps lethal contact enabled. Network emulation requests 80 ms packet lag and 2% packet loss.

## Visual playtest on two PCs

1. Start the same build on both PCs. Let the host die before the guest joins. Check that the host sees the death screen and the guest sees the host marked dead. Hold movement and jump while dead.
2. Let the guest die too. Press R separately on each PC. Check the camera, movement, jump, sprint, mantle and the other player's body after each return. Repeat with the guest dying first.
3. On the guest press F8 and check that nothing resets. On the host press F8 during a chase and again after both players die. Check player colors, facing, the three enemy starts and renewed pursuit.

## Results on December 24, 2026

Unreal 5.9 Editor and Win64 Development compiled. On one Windows PC, both processes passed all six encounter checkpoints in normal and emulated play. Both logs reported 80 ms lag and 2% loss in the emulated run. All six reconnect steps passed, including dead guest restoration and occupied fallback. Chase, search, solo pause and roaming checks passed. Two-PC visual and Steam checks remain open.

The final log folders under Saved are Encounter-20261224-030401, Encounter-20261224-030429, Reconnect-20261224-030202 and Chase-20261224-030309. Earlier runs exposed stale incremental objects and slow cold starts. The final package uses rebuilt gameplay code. The scripts use buffered logs and the reconnect script waits for the listening port.

## Clickable death screen on December 25, 2026

The packaged Development build rendered the supplied artwork at 1280 × 720. The unattended solo check used -DirectLAN -NoSteam -TestDeathScreen -RenderOffscreen -unattended. It rejected a corner click, dispatched a center click through the HUD, then confirmed the player was alive and the cursor and hit box were gone. See Saved/DeathRender.log and Saved/DeathScreen-1280x720.png.

The packaged host and guest passed both the normal and emulated runs in Saved/Encounter-20261225-221126 and Saved/Encounter-20261225-221155.
