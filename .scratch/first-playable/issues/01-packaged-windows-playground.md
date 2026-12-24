# 01: Packaged Windows playground

**What to build:** A developer can obtain a clean checkout, build the project on Windows, and share a standalone first-person playground that both testers can launch without the Unreal Editor.

**Blocked by:** None (can start immediately).

**Status:** in progress

- [x] A stable Unreal Engine version and compatible Windows toolchain are pinned and documented, including the designated build workflow.
- [x] A small arena has a floor, obstacles, collision, and a safe player spawn using placeholder assets.
- [x] The player can look, walk, run, and jump in the packaged Windows build.
- [x] Git ignores exclude generated output, engine installations, and local credentials; Git LFS tracks Unreal binary assets before they are committed.
- [x] A clean authenticated checkout retrieves the required assets and can be built and packaged using the documented instructions.
- [ ] Both testers launch the shared packaged build without installing the Unreal Editor; record the tested build and machines.

Implementation notes: UE 5.9.0 selected; the C++ playground compiled successfully and Ned confirmed all five editor gameplay checks. The Windows package built successfully, and Ned confirmed standalone movement and collision checks. The local Git LFS attribute and ignore checks passed. Clean authenticated checkout and package passed; awaiting explicit confirmation of the second standalone launch.
