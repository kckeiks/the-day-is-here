# Ticket 01 — Windows packaged playground test record

Status: implementation in progress; no packaged build accepted yet.

| Test | Result |
|---|---|
| Ned: local engine version | 5.9.0, F:\UE_5.9 |
| Ned: Visual Studio / MSVC / SDK | 17.14 / 14.44 / 10.0.22621.0 detected |
| Authenticated fresh checkout / Git LFS pull | PASS: fresh remote clone at d38285a289643b9a9a6967a53f2b2ab070d4f741 and successful package. |
| Editor compilation | PASS: Ned ran the documented PowerShell editor build. UBT compiled all 11 actions and linked the editor module; Result: Succeeded. MSVC 14.44.35230, SDK 10.0.22621.0. |
| Reproducible Windows package | PASS: original Windows-20261223-222434 and fresh checkout Windows-20261223-223834. |
| Packaged launch and movement test on Ned's PC | PASS: Ned confirmed standalone movement, running, jumping, mouse look and collision. Archive Windows-20261223-222434. |
| Same packaged build launch and movement test on second PC | Pending |

For each test, record date, Git commit, engine build, archive name, Windows version, machine label, controls/collision results and errors. Do not mark acceptance complete until both packaged runs pass.

Local attempt log: Saved/EditorBuild.log (ignored generated file). Unreal's Build.bat waited for its lock in the restricted session; direct invocation with the engine's bundled .NET 10.0.203 reached makefile creation and detected the installed toolchain. Retry the documented script in ordinary PowerShell. The first attempt selected SDK 10.0.26100.0; the project now explicitly requests 10.0.22621.0 for future builds.

2026-12-23: Ned supplied the successful editor compile log, including the non-blocking Fab/ToolsetRegistry plugin warning. Runtime and packaged-build tests remain pending.

2026-12-23: Ned supplied a Play-in-Editor screenshot showing the runtime arena, HUD, floor, stairs and obstacles. Rendering/spawn confirmed visually; the movement and collision checks still need Ned's confirmation. The screenshot showed a directional-light priority warning; source updated to give the main light explicit priority, pending recompilation.

2026-12-23: Ned confirmed walking, running, jumping, mouse look, and wall/obstacle collision all work in Play-in-Editor. Packaged standalone acceptance remains pending.

2026-12-23: After resolving Live Coding lock, Ned completed BuildCookRun successfully (230.72 seconds). Archive: Artifacts/Windows-20261223-222434. Standalone launch remains to be verified.

2026-12-23: Ned confirmed all gameplay checks in the same standalone Windows archive. Second tester and clean authenticated checkout are pending.

2026-12-23: Distribution ZIP prepared locally: Artifacts/TheDayIsHere-Ticket01-Windows-20261223-222434.zip. Verified archive contains all packaged runtime files; local playtest Saved logs/settings and PDB symbols excluded. SHA-256: 3D7A89BAB6538C6FA5C07009A9F4F01CE99EADC7A9BEEF2DDEF90408DF4F82C4. GitHub DNS access failed in the agent session; actual push, remote clean checkout, and second-machine playtest still require confirmation.

2026-12-23: verified local main/origin tracking at d38285a, a clean remote checkout at Artifacts/CleanCheckout-20261223-223832, and a successful UAT package (ExitCode=0) in its Windows-20261223-223834 archive. Second-PC playtest awaits explicit confirmation.
