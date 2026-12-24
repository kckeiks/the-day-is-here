# Ticket 03 Steam playtest

Windows Development, UE 5.9.0, December 23 2026 local time. Use the corrected launcher in **TheDayIsHere-Ticket03-Steam-20261223-234350.zip** (399,877,785 bytes, 54 files). SHA-256 is `9BE57300FEB2C06DA05E2454EDC5CD02BAF5D11FAF8412EB5DCB0FAA7D5DD739`.

| Check | Result |
| --- | --- |
| Editor build and Win64 packaging | Passed. The Steam API runtime DLL, three launchers and player guide are in the ZIP. |
| App ID 480 and lobby | Passed locally with a signed-in Steam client. Two slots, one open, friends-only lobby, TDIH project/version marker. |
| Steam Sockets listener | Passed locally. The first launcher lost part of its driver argument and used the IP driver. The corrected single-class override selected SteamSocketsNetDriver and the listener started on virtual port 7777. Steam reported relay availability OK. |
| No Steam | Passed with -NoSteam. The HUD instructed the player to sign in and restart. |
| LAN regression | Passed on loopback. Two packaged processes joined with Steam disabled and displayed both players. |
| Remote Steam playtest | Ned confirmed his friend joined from another network and both players saw each other move. The reverse hosting test remains open. |

Local evidence lives in Saved/Ticket03Package.log, Saved/SteamHost-20261223-234350.log, Saved/SteamOffline-20261223-234350.log and Saved/Ticket03Lan*.log. Captures are in Artifacts/Windows-20261223-234350/TheDayIsHere/Saved/Agent. Logs contain user and network identifiers. Keep them private.

## Combined Ticket 02 and 03 acceptance

Follow [STEAM-PLAYTEST.txt](../../Scripts/STEAM-PLAYTEST.txt). Use two Steam friends, separate home networks, the same ZIP, no VPN and no router changes. Both players should already be running Play-Steam.cmd when accepting the invitation.

1. Verify F5 hosting and the F6 invite dialog. Check Shift+Tab on both PCs. Confirm the guest can accept the invitation while in the arena.
2. Check both screens for Connected: 2 and the guest for the Steam Sockets connection message. Observe movement in both directions. Verify cyan and orange bodies, labels, sprint transitions, jump, the 175 cm mantle, low-roof rejection and wall collision.
3. Inspect both game logs under TheDayIsHere/Saved/Logs for SteamSocketsNetDriver and the actual peer connection. Record direct or relayed routing when available. Relay availability or lobby membership alone does not verify peer traffic.
4. Have the guest leave with F7. Check that the host can reinvite. End hosting, try a stale invite and check that the guest can recover. Test host shutdown during play.
5. Swap host and guest and repeat. Record results here and in [the movement record](TEST-RECORD-02.md).

| Host | Guest | Overlay and invite | Transport and movement | Leave and recovery |
| --- | --- | --- | --- | --- |
| Ned | Friend | Joined after extracting the ZIP and launching Play-Steam.cmd | Both saw movement. Direct or relay route unconfirmed. | Pending |
| Friend | Ned | Pending | Pending | Pending |
