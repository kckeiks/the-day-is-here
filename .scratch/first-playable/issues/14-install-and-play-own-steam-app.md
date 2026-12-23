# 14: Install and play through our own Steam app

**What to build:** After the owner registers the game's own Steam app, both testers install a private Windows build through Steam and play together using the game's identity.

**Blocked by:** 13: Resume a saved chase with an online friend; External prerequisite: Owner-completed Steamworks onboarding, game app registration, and provision of the required app/tester access.

**Status:** ready-for-agent

- [ ] The owner completes any required Steamworks agreements, identity/tax/payment steps, and app fee outside the ticket's automated repository work.
- [ ] The game's own App ID replaces the shared development identity for the private distribution configuration.
- [ ] Windows depots, launch configuration, and required redistributables produce an installable private build.
- [ ] Both testers have legitimate app access through developer access or appropriate testing keys; a branch password alone is not treated as app access.
- [ ] Both Windows PCs download, install, and launch the private build through Steam without needing the Unreal Editor.
- [ ] Friend invitations, hosting, joining, and resuming a saved world work with the game's own App ID on separate home networks.
- [ ] The build remains private; publishing a store page or making the game available for sale is not part of this ticket.

