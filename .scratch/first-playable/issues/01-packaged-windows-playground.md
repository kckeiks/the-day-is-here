# 01: Packaged Windows playground

**What to build:** A developer can obtain a clean checkout, build the project on Windows, and share a standalone first-person playground that both testers can launch without the Unreal Editor.

**Blocked by:** None (can start immediately).

**Status:** ready-for-agent

- [ ] A stable Unreal Engine version and compatible Windows toolchain are pinned and documented, including the designated build workflow.
- [ ] A small arena has a floor, obstacles, collision, and a safe player spawn using placeholder assets.
- [ ] The player can look, walk, run, and jump in the packaged Windows build.
- [ ] Git ignores exclude generated output, engine installations, and local credentials; Git LFS tracks Unreal binary assets before they are committed.
- [ ] A clean authenticated checkout retrieves the required assets and can be built and packaged using the documented instructions.
- [ ] Both testers launch the shared packaged build without installing the Unreal Editor; record the tested build and machines.

