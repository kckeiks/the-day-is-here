# Tickets 09–11 · Manual saves and returning survivors

## Windows Development

The Win64 Development build passed all three automation tests, both restart cases, all six reconnect steps, normal and emulated encounters, and the chase suite. The offscreen death-screen click passed after adding the loose PNG to the package. These runs used the new executable with existing cooked content.

Local logs under Saved include `unit811.log`, `Persistence-20261225-230745`, `Reconnect-20261225-230802`, `Encounter-20261225-230801`, `Encounter-20261225-230833`, `Chase-20261225-230802` and `death811final.log`.

Run these checks from the project root with the packaged Windows directory as `$package`. Run `Automation RunTests Playground.Save` in the game's console for the three serialization tests.

```powershell
.\Scripts\Test-Persistence.ps1 -Package $package
.\Scripts\Test-Reconnect.ps1 -Package $package
.\Scripts\Test-Encounter.ps1 -Package $package
.\Scripts\Test-Encounter.ps1 -Package $package -EmulateNetwork
.\Scripts\Test-Chase.ps1 -Package $package
```

The persistence check drives the HUD handlers and sends keyboard input to name the world PORT. The host starts listening after creating or loading the world. Both applications close between saving and loading. Each case uses a separate user directory under Saved.

| Save timing | Owner | Guest |
| --- | --- | --- |
| Guest connected | Alive | Dead |
| After guest leaves | Dead | Alive |

The test holds three zombies at distinct positions away from their starts. The host checks each ID on reload. Both processes check survivor positions, local view, death state, and the replicated zombies before and after manual respawn. The host then enables movement so both peers can observe pursuit. The reconnect test blocks the saved location with the owner and covers both regular starts with zombies.

## Still to verify on two PCs

The automated checks use unattended DirectLAN with a synthetic guest. They cannot verify Steam authentication, a real invite, or rendered menu layout. Use separate Steam accounts and the same package on both PCs.

1. Create and save a named world offline. Quit, sign in to Steam and load it. Check position and view before and after hosting.
2. Have a friend join and repeat both rows above. Quit both games after each save. Reload before hosting, then reconnect. Check the death screen, mouse respawn, view, and pursuit from both PCs.
3. Change the friend's display name and reconnect to the same world. Check that their survivor persists. Start another named world and verify a fresh spawn.

Keep the same local profile throughout. F8 resets the encounter and discards disconnected records for that encounter. Use Save World explicitly before quitting.
