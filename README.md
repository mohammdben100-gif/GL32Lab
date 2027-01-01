# GL32Lab: experimental OpenGL 3.2 translation for legacy Windows GPUs

**Experimental development source, R3u clean178b — 2027-01-01. Not a conformant OpenGL 3.2 implementation, not a playable release.**

GL32Lab aims to translate or emulate missing OpenGL 3.2 Core / Compatibility and GLSL 1.50 features on older Windows graphics hardware, particularly Intel GMA 4500MHD / Mobile Intel 4 Series. The work investigates a Direct3D 11 feature-level 10_0 translation backend and isolated diagnostic paths without Mesa or WARP as proof of hardware compatibility.

**Active implementation began on 24 December 2026.** The first experimental archive, OpenGL32-Intel-v0.1, was produced that day and contains x86/x64 test programs and app-local OpenGL DLLs. The public research repository was published on 31 December 2026.

# MAIN DEVELOPMENT BOTTLENECK: WEEKLY CODEX QUOTA

**The weekly Codex usage limit is the main constraint on our development pace.** We remain committed to completing GL32Lab, but the available weekly allowance forces us to pause and resume implementation and hardware testing. Independent contributors and reproducible test reports are welcome. The remaining technical compatibility gaps are documented below and in ROADMAP.md.

## Current evidence (1 January 2027, 18:50 UTC)
- Last completed internal qualification, clean154a: 2,456/2,456 Intel hardware cases across four builds and 138/138 unit checks.
- Latest experimental clean178b: four builds; 3,764 passing records of 4,160 planned (396 outstanding), 138/138 unit checks. The 1,704 cubemap and extended cases passed across all four builds. A shader test timed out at 28 seconds; the regression remains under investigation.
- Cumulative command ledger: 316/316 Core commands and 342/666 total Core/Compatibility commands have **partial, scoped evidence**; 324 have no linked scope and zero are fully certified. These are not implementation-completion percentages.
- Public WGL/GLFW 3.2 context creation: last verified 0/16 each. Dead Cells OpenGL: 0/2, rejected before the first frame. No playable release or conformance claim.
- Verified copy-count experiment: 25/55/75 copies reduced to 5 each, with 156 equal pixel checks and zero reads. This is a measured operation count, not game FPS.

## Development since clean145a
The source now includes checkpoints 146–178b: typed buffer and texture views, compressed textures, readback, mipmaps, cubemap sampling, vertex input and uniforms, raster and coverage operations, query modes, and reduced redundant uploads. The latest integrated qualification is incomplete. See [ROADMAP.md](ROADMAP.md), [PERFORMANCE.md](PERFORMANCE.md) and [partial evidence](work/r3u/evidence178/README.md).

## Progress at a glance

- Partial command coverage: **51.35%** (342/666), including 100% of Core commands with partial evidence.
- Latest planned hardware test run: **90.48%** passed (3,764/4,160). 396 cases remain.
- This is not a project completion percentage. Full certification is still 0/666.
- See [progress, remaining tasks and all 64 changed source files](PROGRESS.md) and [all 666 function names and statuses](FUNCTION_STATUS.md).

## Source layout
- work/r3u/lab: implementation and source-level tests.
- work/r3u/make.py: build helper; requires Windows, Python, C++17 MinGW-w64/w64devkit, appropriate OpenGL/Direct3D SDK headers, and GLFW for relevant tests. The original toolchains are not redistributed. Set DEV_X86 / DEV_X64 to the respective compiler bin directories. This curated public source snapshot has not yet been independently rebuilt; some internal probes require the original harness.
- work/r3u/evidence145 and evidence154: selected historical hardware/benchmark evidence. evidence177: cumulative command matrix. evidence178: partial clean178b case records and limitations.
- work/r3u/offline: separate quarantined reference material. Do NOT run Intel packed depth-layer transfer probes.

## Safety & scope
Never replace Windows system OpenGL DLLs. App-local isolated testing only, serial graphics tests with timeouts. No game-specific compatibility hacks, no fake version claims, and no public compatibility or binary release until evidence supports it. A previously tested packed D24S8 layer-transfer path remains quarantined due to a display recovery event.

## Project leadership and contributions
mohammd — founder and maintainer. Development assistance: Suleiman (AI assistant) and Codex. Human maintainers decide what gets merged; independent reproducible test reports and pull requests are welcome. See CONTRIBUTING.md.

## License
Project-owned source contributions: GNU GPL v3 only (GPL-3.0-only). Copyright (c) 2026-2027 mohammd, to the extent of rights held. Third-party material retains its own copyright and license; see THIRD_PARTY_NOTICES.md. No warranty. The project is independent and not affiliated with Intel, Khronos, Microsoft or game publishers.

## Historical performance
See [PERFORMANCE.md](PERFORMANCE.md) for the separate function lookup, shader and synchronization measurements, including the estimated reductions and limitations.

## Support this project

I am Mohamed, an independent developer from Morocco. I want to give older graphics hardware a second life, and I welcome help from the global open-source community. If you can review code, contribute fixes, test on older GPUs, or share the project, your help is valuable. Even the equivalent of a cup of coffee can help cover development and testing costs once our sponsorship option is ready. Financial support is entirely optional; GL32Lab remains open source. A verified sponsorship link will be added here after setup.

## Contact
For collaboration, open a GitHub issue or pull request. Maintainer email: mohammdben358@gmail.com.

