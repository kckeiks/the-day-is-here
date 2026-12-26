# The Day Is Here

Windows-first Unreal C++ co-op survival prototype. Play the arena solo, over LAN or with a Steam friend in the development build.

## Pinned development environment

Both developers: Unreal Engine **5.9.0**, Visual Studio 2022 **17.14**, MSVC **14.44**, Windows SDK **10.0.22621.0**, Git and Git LFS. Epic recommends newer tooling for UE 5.9, but these versions satisfy its documented minimums. This combination still requires an actual build and packaged launch. Use the engine's bundled .NET SDK.

Designated initial build machine: Ned's Windows 11 PC. Engine currently detected at `F:\UE_5.9`. Keep the engine, project, caches and packages on SSD storage with the documented 200 GB working allowance. Confirm the actual drive type and available space before a full build.

See [TOOL-INSTALLATION.md](TOOL-INSTALLATION.md) and [Epic's UE 5.9 release notes](https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-5-9-release-notes).

## Checkout

In your normal Windows PowerShell, authenticate to the private repository using Git Credential Manager or your approved GitHub setup. Never put credentials in the repository.

```powershell
git lfs install
git clone https://github.com/kckeiks/the-day-is-here.git
cd the-day-is-here
git lfs pull
```

For an existing checkout use `git pull` and `git lfs pull`. Unreal binary assets are covered by `.gitattributes`.

## Project files

| Folder | Contents |
| --- | --- |
| [Content/UI/MainMenu](Content/UI/MainMenu) | `PortlandTitle.png` is the in-game background with the title included. |
| [Content/UI/DeathScreen](Content/UI/DeathScreen) | The PNG includes the Respawn button. Its clickable area follows the artwork as the window resizes. |
| [Source](Source) and [Config](Config) | Unreal C++ code, build rules and game settings. |
| [Scripts](Scripts) | Build tools, launchers and playtest instructions. |
| `Artifacts/` and `Saved/` | Local builds, ZIPs, logs and screenshots. Git ignores these folders. |

Group new artwork by feature under `Content/`. To update the title screen, replace `PortlandTitle.png` and rebuild. The HUD loads this PNG directly, and `TheDayIsHere.Build.cs` includes it in the package.

## Survivor mesh

Ned's editable MetaHuman draft is in `/Game/Characters/Ned/MHC_Ned`. Install MetaHuman Creator Core Data for Unreal 5.9 through the Epic Games Launcher, then open the asset in the Content Browser. The project enables MetaHuman Creator for editor builds. Compare the face and body with the [front and back reference](Art/Characters/Ned/OutfitReference.png) before fitting the outfit.

The draft uses a provisional height of 178 cm, a joints-only face rig, 2K source textures and the default garment. The jacket, cargo pants, boots and backpack still need fitting. Creator locks sculpting while the rig is present. Duplicate the asset before removing the rig to edit the shape.

The player loads Ned's assembled Blueprint from `PlayerVisualClass` in `Config/DefaultGame.ini`. Choose **Play Solo** to start in third person. Press **V** to switch between third and first person. Ned uses idle, forward walk and forward run loops.

### Single-mesh player setup

To use a single mesh instead, remove the `PlayerVisualClass` setting. Import the Skeletal Mesh, textures, and Animation Blueprint under `Content/Characters/Ned`. Place the mesh origin at the soles and author a `KnifeGrip` socket on the right hand.

When the assets are ready, add their object paths to `Config/DefaultGame.ini`. For example:

```ini
[/Script/TheDayIsHere.PlaygroundCharacter]
PlayerSkeletalMesh=/Game/Characters/Ned/SK_Ned.SK_Ned
PlayerAnimationClass=/Game/Characters/Ned/ABP_Ned.ABP_Ned_C
```

Add `+DirectoriesToAlwaysCook=(Path="/Game/Characters/Ned")` to the existing packaging section of the same file so packaged clients can load the assets. For a mesh authored to face +X, set `PlayerMeshRotation=(Pitch=0,Yaw=0,Roll=0)` in the character section. The default yaw is -90 degrees for the Unreal mannequin convention.

Without a configured mesh, the game uses the cube survivor. Test any imported model with two players, including strafing, knife equip, death, and respawn.

## Build locations

Build and test from this checkout. Keep all project builds, extracted packages, ZIPs and temporary verification checkouts inside the project directory. Do not create build folders or working copies elsewhere on the drive.

Use `Artifacts/` for packages and clean checkout verification. Leave Unreal's generated files in `Binaries/`, `Intermediate/`, `Saved/` and `DerivedDataCache/`. Git ignores these directories. Keep source changes and artwork in the main checkout so deleting a build cannot remove work.

## Build and open in Unreal

From the repository root, adjust the engine path for your machine:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Build-Windows.ps1 -EngineRoot F:\UE_5.9 -Action Editor
& 'F:\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe' (Resolve-Path .\TheDayIsHere.uproject).Path
```

The startup level is Unreal's built-in minimal Entry map. Press Play to see the arena, which is constructed by the project's C++ game mode at runtime. The floor, boundaries, obstacles and player spawn are deterministic. There is no manually generated map asset or external download necessary for this ticket.

## Package and run

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Build-Windows.ps1 -EngineRoot F:\UE_5.9 -Action Package
```

The script invokes Unreal Automation Tool to build, cook, stage, package and archive a Win64 Development build. It prints the archive and executable paths under `Artifacts\Windows-<timestamp>`. Share the entire packaged Windows directory, not just the EXE. The other tester may need to run the included prerequisite installer; Unreal Editor is not required.

Controls: **WASD** move, **mouse** look, **Shift** run, **Space** jump / mantle. Use Alt+F4 to close the prototype.

Three red enemies chase the nearest player they can see and reach. Tall walls block eye-level sight. Climbing onto a block can put you out of reach, especially away from its edges. Each enemy immediately switches to a visible, reachable player when one is available. All three can still choose the same player.

Break sight behind the long barrier and double back. Zombies check where they last saw you, follow your observed direction if there is room, then search nearby corners. With no trail they wander, pausing between destinations. For repeatable playtests, launch the host with `-ZombieSeed=61`.

Enemies move at 560 cm/s, faster than walking (450) and 20% slower than sprinting (700). The host applies 25 damage each time an enemy enters contact with a living survivor and shares deaths with everyone, including late joiners. Dead players cannot move and enemies ignore them.

Click **Respawn** in the center of the death screen or press **R** to respawn, even if everyone died. The server picks a clear start away from enemies. The host or solo player can press **F8** to return everyone and all three enemies to their starting positions. Disconnected guests return at a safe start with their saved meters and supplies.

See the [packaged chase test](.scratch/first-playable/TEST-RECORD-06.1.md) and [death and respawn checks](.scratch/first-playable/TEST-RECORD-07-08.md) for the two-process tests.

## Saving a world

Open **Worlds** from the main menu or press **Esc** during play. Choose **New World**, type a name (up to 24 letters, numbers or spaces), then click **Create World**. Click **Save World** to write it to disk. You can also save the default Playground. Quitting, closing the window, or stopping hosting saves the owner's current world. If saving fails, you can retry, keep playing, or continue the exit without saving. A crash can lose progress since the last successful save.

To resume, open **Worlds** and select a save before choosing **Play Solo** or **Host Game**. The newest saves appear first. The six characters beside a name distinguish worlds with the same name. New and Load discard unsaved play and are available only in solo mode. A loaded death still requires **Respawn** or **R**.

The host keeps the files in `TheDayIsHere/Saved/Worlds/v2` under the packaged game. The Worlds menu reports missing, damaged, and incompatible saves. If a prototype update marks a save incompatible, use **New World** to start fresh with a separate save. Keep the local profile in Saved/Config with them. Offline play and Steam hosting use the same owner profile. Returning Steam guests use their authenticated IDs. Save after a friend disconnects to keep their last state. The LAN shortcuts bypass the profile menu.

For a packaged restart check run `Scripts\Test-Persistence.ps1 -Package <Windows folder>`. The script uses an isolated user directory and a synthetic LAN guest in unattended Development builds. Run `Automation RunTests Playground.Save` in the Development console for serialization tests.

## Solo and Steam menu

Extract the same **Win64 Development** ZIP on both PCs. Open **TheDayIsHere.exe** for the main menu. Play-Steam.cmd is an optional shortcut to the same EXE. The build label at the bottom must match.

- **Play Solo** starts offline. **Esc** pauses the solo simulation. Click **Resume** to continue.
- **Host Game** shares the current arena with Steam friends. The host keeps their current survivor, position and view. **Esc** keeps simulation running online, even before the first guest joins. Choose **Stop Hosting and Play Solo** to return to the same world.
- **Join Friend** checks for compatible games hosted by your Steam friends. Sign in to separate Steam accounts before launch. Click **Join** beside the host. Use **Refresh** if Steam just updated its presence. **Rejoin Last Session** looks up the last host's current game. The host can also use **Invite Steam Friend** if game activity is hidden. Accept via Shift+Tab while this game is already running.
- **Settings** lets you cycle field of view and frame limit. **Quit** exits. Joining a different world discards unsaved world progress.

**Leave Game** removes the guest when the host detects the disconnect. Returning with the same Steam account restores position and view, even after a display name change. A blocked spot sends the guest to a free arena start. The host can stop and resume hosting in the same world. World saves preserve guest records across application restarts. Rejoin Last Session remembers the host across launches. The host loads the world before hosting it again.

Steam App ID **480** is shared for development and can appear as Spacewar. The game checks the project and protocol marker, lobby flags and friendship. The development package is shared privately. Steam does not update it. Direct LAN launchers bypass Steam. The editor retains the IP driver.

See [the included guide](Scripts/STEAM-PLAYTEST.txt), [reconnect checks](.scratch/first-playable/TEST-RECORD-05.md), [menu tests](.scratch/first-playable/TEST-RECORD-04.md) and [prior Steam tests](.scratch/first-playable/TEST-RECORD-03.md).

## Ticket 02 LAN play

Use the same Win64 Development package on both PCs. Extract the entire folder first.

1. On the host PC, double-click **Host-LAN.cmd** beside the EXE. Wait for the arena and the Host indicator. Run `ipconfig` and find the IPv4 address of the active Wi-Fi or Ethernet adapter.
2. On the guest PC, double-click **Join-LAN.cmd** and enter that address, for example `192.168.1.25`. For two processes on one PC use `127.0.0.1`.
3. Check both HUDs for **Connected: 2** and different player IDs. Each player should see the other dummy directly ahead. The first two players are cyan and orange. Your HUD shows your own color, and the label above the other player matches their body. The visor marks the front of the head. Alt+F4 leaves the game. Closing the host ends the session.

Use a trusted LAN. This prototype uses direct IP over UDP 7777 without authentication or session discovery. If the guest cannot connect, check the host's private-network firewall permissions, the IP address and whether Wi-Fi isolates clients. Launching the EXE directly opens the menu.

For a quick editor test, select **Play > Advanced Settings**, set **Number of Players** to 2 and **Net Mode** to **Play As Listen Server**, then play in new editor windows. For separate processes, turn off **Run Under One Process**. See the [Ticket 02 test record](.scratch/first-playable/TEST-RECORD-02.md).

## Ticket 01 acceptance

1. From a clean authenticated checkout, retrieve assets and run the package command successfully.
2. Launch the packaged EXE; confirm the character spawns above the floor.
3. Look in all directions, walk and run, jump onto the low obstacle, and confirm the walls/obstacles block movement.
4. Close and relaunch with no Editor running. Send the same entire package to both testers and record their results in [the test record](.scratch/first-playable/TEST-RECORD-01.md).
5. Keep generated output, engine files, and credentials out of Git; track new Unreal binary assets using Git LFS.

Ticket 01 is not complete until the clean checkout/package and both standalone launches have been verified.
## Survivor playtest

Use the same Windows development package for both players. Start a fresh world, then host through Steam so the guest has a persistent identity.

1. Confirm both players see their own name, health and stamina, plus each other's name and life state. Have the guest disconnect and confirm their roster entry disappears.
2. Let one enemy touch a survivor. Check for 75 health and hold contact for several seconds to check that it stays at 75. Break contact and re-enter to check for another 25-point hit. Have two enemies enter contact together and verify death on both screens. Respawn manually and check for 100 health.
3. Take another hit and escape. Check for ten seconds without recovery, then one point per five seconds. A new hit restarts the recovery delay.
4. Sprint while moving for five seconds. Keep holding Shift after the bar empties and verify walking continues as stamina returns. Check the one-second recovery delay, five-second refill and release-and-press requirement.
5. On the guest, press **1** to equip the knife and **2** or **3** to stow it. Once the corresponding meter drops below full, press **E** with food or drink selected. Check for a gain of up to 50 and an empty slot. Confirm the host still has both supplies. Respawn and check that empty slots stay empty and meters refill.
6. With the guest damaged, partially depleted, and missing supplies, have them disconnect. Save, quit, restart the host and load the world. Have the guest rejoin and compare the restored health, stamina, hunger, thirst, life state and inventory with their values at disconnect. Reload the same save again and repeat. Use the separate host HUD to check the guest's changes never affect the host's record.

## Reproduce from the remote

After committing and pushing the intended source, close Unreal Editor and run this from ordinary PowerShell:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Verify-CleanCheckout.ps1 -EngineRoot F:\UE_5.9
```

The script clones the authenticated remote into a new ignored Artifacts directory, checks out the exact current source commit, pulls and validates Git LFS objects, checks that the worktree is clean, and runs the normal Windows packaging script. If you specify `-Destination`, use a new directory under this project's `Artifacts/`. Share only the packaged archive, not the source checkout or Git credentials.

## Mantle prototype

Face a reachable ledge and press Space. The character tries a collision-checked mantle up to 210 cm; otherwise it jumps normally. The arena includes a 175 cm climbable block and a low-roof rejection case. See [Ticket 17](.scratch/first-playable/issues/17-mantle-reachable-obstacles.md) for testing. Multiplayer validation will follow Ticket 02.
