# GL32Lab: experimental OpenGL 3.2 translation for legacy Windows GPUs

**Research source snapshot, R3u clean145a — 2026-12-31. Not a conformant OpenGL 3.2 implementation, not a playable release.**

GL32Lab aims to translate or emulate missing OpenGL 3.2 Core / Compatibility and GLSL 1.50 features on older Windows graphics hardware, particularly Intel GMA 4500MHD / Mobile Intel 4 Series. The work investigates a Direct3D 11 feature-level 10_0 translation backend and isolated diagnostic paths without Mesa or WARP as proof of hardware compatibility.

**Active implementation began on 24 December 2026.** The first experimental archive, OpenGL32-Intel-v0.1, was produced that day and contains x86/x64 test programs and app-local OpenGL DLLs. The public research repository was published on 31 December 2026.

# MAIN DEVELOPMENT BOTTLENECK: WEEKLY CODEX QUOTA

**The weekly Codex usage limit is the main constraint on our development pace.** We remain committed to completing GL32Lab, but the available weekly allowance forces us to pause and resume implementation and hardware testing. Independent contributors and reproducible test reports are welcome. The remaining technical compatibility gaps are documented below and in ROADMAP.md.

## Current evidence
- clean145a: four x86/x64 Release/Debug builds, 368 exported symbols, 2,112/2,112 scoped hardware tests (528 per build), 138/138 unit checks; 16 primary and 20 secondary app-local load checks.
- Real observed Intel driver: 8.15.10.2057. No certification by Khronos; these are project tests, not per-command conformance.
- Public WGL/GLFW 3.2 context creation: 0/16 each. Dead Cells OpenGL: 0/2, rejected before first frame. No claim that games requiring GL 3.2 run.
- Verified synchronization experiment (60 internal frames): elapsed time improved by about 30% on x86/x64 while measured GPU time was stable. Not a gameplay FPS benchmark.

## Development since this snapshot
Internal checkpoints 146 and 147 are not yet in this published source snapshot: 104/104 incremental typed buffer texture tests (30 formats, 576 draw/readback checks; 2,064 assertions) and 56 verified pixels across two views and 14 lengths, using two architectures. These are partial, not a full qualification. See ROADMAP.md for the next steps and known failures.

## Source layout
- work/r3u/lab: implementation and source-level tests.
- work/r3u/make.py: build helper; requires Windows, Python, C++17 MinGW-w64/w64devkit, appropriate OpenGL/Direct3D SDK headers, and GLFW for relevant tests. The original toolchains are not redistributed. Set DEV_X86 / DEV_X64 to the respective compiler bin directories. This curated public source snapshot has not yet been independently rebuilt; some internal probes require the original harness.
- work/r3u/evidence145: selected historical hardware/benchmark evidence, not a new run.
- work/r3u/offline: separate quarantined reference material. Do NOT run Intel packed depth-layer transfer probes.

## Safety & scope
Never replace Windows system OpenGL DLLs. App-local isolated testing only, serial graphics tests with timeouts. No game-specific compatibility hacks, no fake version claims, and no public compatibility or binary release until evidence supports it. A previously tested packed D24S8 layer-transfer path remains quarantined due to a display recovery event.

## Project leadership and contributions
mohammd — founder and maintainer. Development assistance: Suleiman (AI assistant) and Codex. Human maintainers decide what gets merged; independent reproducible test reports and pull requests are welcome. See CONTRIBUTING.md.

## License
Project-owned source contributions: GNU GPL v3 only (GPL-3.0-only). Copyright (c) 2026 mohammd, to the extent of rights held. Third-party material retains its own copyright and license; see THIRD_PARTY_NOTICES.md. No warranty. The project is independent and not affiliated with Intel, Khronos, Microsoft or game publishers.

## Historical performance
See [PERFORMANCE.md](PERFORMANCE.md) for the separate function lookup, shader and synchronization measurements, including the estimated reductions and limitations.

## Support this project

I am Mohamed, an independent developer from Morocco. I want to give older graphics hardware a second life, and I welcome help from the global open-source community. If you can review code, contribute fixes, test on older GPUs, or share the project, your help is valuable. Even the equivalent of a cup of coffee can help cover development and testing costs once our sponsorship option is ready. Financial support is entirely optional; GL32Lab remains open source. A verified sponsorship link will be added here after setup.

## Contact
For collaboration, open a GitHub issue or pull request. Maintainer email: mohammdben358@gmail.com.

