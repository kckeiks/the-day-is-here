# 17: Mantle over reachable obstacles

**What to build:** Space performs a short first-person climb over a reachable, solid ledge when there is room to stand on it. Else, retain normal jumping.

**Status:** in progress; code implemented; editor compile succeeded; gameplay and multiplayer validation pending.

- [ ] A grounded character facing a solid ledge 55–210 cm above the feet can mantle when within reach.
- [ ] The movement lifts the capsule and crosses onto the obstacle using swept collision, rather than teleporting through it.
- [ ] Over-height walls, narrow/unsupported ledges, occupied landing areas and low ceilings are rejected.
- [ ] Normal jumping, movement and sprinting still work when there is no valid ledge; interrupted mantles safely return to gravity.
- [ ] Test on both host and guest after Ticket 02: server validates the geometry, clients never supply a destination, and movement/corrections are consistent. Client-side prediction and remote character animations remain future polish.

## Arena tests

- Existing 90 cm and 135 cm stairs on the right-hand side of the starting view when looking toward negative Y.
- Dedicated 175 cm block at (-300, -550), reachable with a mantle.
- The original 200 cm barrier should now mantle; the 250 cm and 300 cm obstacles and perimeter walls should not.
- 120 cm obstacle with a roof above it at (-500, -1050) should reject the climb because standing clearance is blocked.
- Press Space while facing an obstacle within roughly 65 cm of the player's capsule; do not hold Space to continuously climb.
- Run/jump in open floor space and check wall collision. Try approaching the same ledge at an oblique angle and from both sides.

No animation assets required for this first placeholder implementation. Mantle height/reach are configurable defaults on the C++ character. Network verification is deferred until two-player sessions exist.

2026-12-23: Win64 Development Editor compilation succeeded (7 actions, Result: Succeeded). Local UBA cache writes were redirected to the ignored workspace Saved directory; the executor recovered from a transient memory-pressure retry. No runtime mantle test has been performed yet.
