# Ticket 02 test record

UE 5.9.0, Windows Development, archive Windows-20261223-231422. Tested on one PC on 2026-12-23 local time.

| Check | Result |
| --- | --- |
| Editor module and Win64 package | Passed. UBT succeeded and BuildCookRun exited 0. |
| Separate packaged processes | Passed. Listen server accepted a guest on 127.0.0.1 UDP 7777. A second run used port 17777. |
| First-person views and distinct spawns | Passed. Each run rendered one side offscreen. Host 256 saw guest 257 and guest 257 saw host 256. Both showed two connected players. Bodies appear dark against the walls. |
| Editor multiplayer Play In Editor | Pending |
| Walking, sprint transitions, jumps, mantle and collision on both peers | Pending |
| Two physical machines, both host directions | Ned hosted successfully in the Ticket 03 Steam build. Reverse direction pending. |

Local evidence is under Saved (Ticket02Package.log, LANHost.log, LANGuest.log, SecondHost.log and SecondGuest.log) and the archive's TheDayIsHere/Saved/Agent folder (HostLAN.png and GuestLAN.png). Tests launched the packaged binary directly with the LAN URLs.

Distribution ZIP TheDayIsHere-Ticket02-Windows-20261223-231422.zip contains 51 files excluding local Saved data and debug symbols. SHA-256 is D2A3213F5F556496F1753410F6E568A5F24CA2326EC38DB0E1E6A81A5C826874.

## Two-PC checks

Follow the [LAN instructions](../../README.md#ticket-02-lan-play). With both players watching, take turns walking, pressing and releasing Shift while moving, jumping in open space, and running into a wall and the tall block. Check that both views agree on where each player stops and lands without snapping or falling through the floor. Try the 175 cm ledge and the low roof from Ticket 17. Close both processes, swap hosts and repeat. Record machine names, archive, date, and any differences below.

| Host | Guest | Movement and collision | Notes |
| --- | --- | --- | --- |
| Ned | Friend | Both saw each other move. Sprint, jump, mantle and collision pending. | [Steam playtest](TEST-RECORD-03.md) |
| Friend | Ned | Pending | |

## Color update, Windows-20261223-232111

UE 5.9.0 Win64 Development packaging passed. Two packaged processes connected on 127.0.0.1 UDP 17777. Both views rendered during the same session. The host saw the orange guest and the guest saw the cyan host. Body colors matched the respective HUDs and labels. Visors and limbs were distinct against the dark walls. Captures are in this archive's TheDayIsHere/Saved/Agent folder. The two-PC checks above remain pending.

Use TheDayIsHere-Ticket02-Colors-20261223-232111.zip for the next test. SHA-256 is 3813636ABE463452E76B135ABE71A8F9A9B472D05D8AAB85A1C7B8567B09FF71.
