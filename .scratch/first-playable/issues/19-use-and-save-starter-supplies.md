# 19: Use and save starter supplies

**What to build:** Players can see hunger, thirst, and a three-slot inventory. They can equip the starter knife and consume food and drink, with their supplies and exact meter values carried through rejoining and reloading.

**Blocked by:** 17: Show player health and identity.

**Status:** ready-for-agent

- [ ] A newly created survivor gets one knife, one food, and one drink in slots 1, 2, and 3 respectively. The local HUD shows item names, the selected slot, and any empty slots.
- [ ] Keys 1–3 select slots. Selecting the knife equips a visible placeholder in the player's hand. Selecting food or drink stows it and displays an E prompt when the selected item can be consumed.
- [ ] The local HUD shows labeled hunger and thirst bars with exact values out of 100. Full means fed or hydrated. While the survivor is alive and active, hunger drains from full in ten minutes and thirst in five minutes. Empty bars are informational.
- [ ] Pressing E consumes the selected food or drink when its meter is below full, adds 50 points to the corresponding meter up to 100, and visibly empties the slot. The host validates consumption and tracks each player's items independently.
- [ ] Respawn refills hunger and thirst and preserves inventory, including empty slots. Disconnected survivors' meters freeze. Save/load and reconnect restore exact hunger and thirst values and remaining inventory without regranting consumed items.
- [ ] In a packaged two-player test, have the guest equip and stow the knife and use their supplies while the host keeps theirs. Save, close, reload, and reconnect. Compare the restored meter values and verify that only the guest's consumed slots are empty.
- [ ] Complete this ticket before the Ticket 13 playtest.