# Ticket 04 menu and shared world

Use two copies of the same Windows Development ZIP. See [STEAM-PLAYTEST.txt](../../Scripts/STEAM-PLAYTEST.txt) for the player controls.

## Local results, December 24 2026

Use TheDayIsHere-Ticket04-Menu-20261224-002747.zip, 399,907,129 bytes, 54 files. SHA-256 is FF8FB9C3EBD5D10019B753C1F56C437A7C45CFEAEC93E751FAB302491BF1BE80.

- UE 5.9.0 Win64 Development and Editor built successfully. The final package uses the corrected font and the previously cooked map. Discard the earlier 001823 test build with missing menu text.
- Verified offline and online menu screenshots, automatic Steam App ID 480 startup, the offline standalone world and the two-process LAN connection. The ZIP excludes local settings, logs, screenshots and PDBs.
- All six automated checks passed on the final build. The test calls the menu action handlers. It does not simulate physical mouse clicks. The host kept the same pawn, location and orientation. The Steam ID links to a local profile GUID. World saving is deferred.
- Steam friend discovery completed with no compatible active hosts. Joining, rejoining, live guest behavior and interactive input on both PCs remain manual checks.
- Evidence in Saved/MenuSession-20261224-002747.log, Saved/MenuOffline-20261224-002747.log and Saved/Ticket04Lan*.log. See MainMenu.png and MenuOffline.png in the archive's TheDayIsHere/Saved/Agent directory.

## Local verification

The development-only console command `Playground.TestMenu` runs in an unattended standalone game. It requires a signed-in Steam account, reads the in-game friends list, and creates a real friends-only lobby. No invites are sent. Start it only when you intend to host briefly.

From the extracted package, use PowerShell with the Steam desktop client running.

```powershell
.\TheDayIsHere.exe -unattended -windowed -seconds=45 '-ExecCmds=Playground.TestMenu'
```

Check TheDayIsHere/Saved/Logs for all six Menu check PASS entries. A missing step means the test did not finish. Check 0 opens the solo pause menu after repositioning and turning the pawn. Check 1 verifies frozen time and opens Join Friend. Check 2 starts hosting after friend discovery completes. Checks 3 and 4 verify a listen server, an unpaused host menu and advancing game time. Check 5 verifies returning to solo and pausing again. All steps compare pawn, location and view rotation.

## Two PCs on separate networks

- Verify host discovery, player name and slot count. Join directly without using an invitation or overlay. Check gameplay in both directions.
- With the guest moving, open the host menu. Both players should still see movement. Repeat with the guest menu. Check mouse capture after Resume.
- Leave as guest. Wait for the host to see one player. Rejoin Last Session should find that same host, including after restarting the guest game.
- Stop hosting while connected. Confirm the guest returns to solo and the host retains position and view. Restart hosting, then swap roles and repeat.
- Verify the previous version and other App ID 480 games do not appear as compatible hosts. If Steam hides game activity, try the invitation fallback.
