# Development ledger — 1 January 2027

## Verified status
- Historical clean145a: 2,112/2,112 hardware tests; 138 unit checks.
- Last completed internal baseline clean154a: 2,456/2,456 across four builds; 138/138 unit checks.
- Latest development snapshot clean178b: four builds, 3,764 PASS out of 4,160 planned (396 remaining), 138/138 unit checks. 1,704 combined cubemap and extended checks passed. See the partial evidence CSV.
- Across cumulative tests, 316/316 Core and 342/666 total commands have partial scoped evidence. 324 unlinked; no complete certification.
- Public WGL/GLFW 3.2 creation last measured 0/16 each; Dead Cells GL 0/2 before first frame. No playable release.
- Internal graphics data copy reduction: 25/55/75 to 5 each, zero reads, 156 equal pixels. Not FPS.

## Where we stopped
The integrated run found a reproducible sampler2D float overload timeout (28.0179/28.0282 seconds, earlier baseline 11.6692 seconds). The cause is unproven. Progress and partial records were saved to preserve the remaining Codex quota.

## Next priorities
1. Diagnose the timed-out shader path; compare shader expansion/link and first draw, minimize the reproducer, preserve filter order and output correctness.
2. Translate and test remaining GL commands in dependency groups, using scoped regression and independent pixel/reference checks. Use authorized games and applications as diagnostic probes, not game-specific patches.
3. Rebuild and qualify the updated code across four builds, including stress, volume, negative, unit and application-local checks. Retain the prior evidence and the quarantined packed depth-layer path.
4. Prove public WGL/GLFW 3.2 Core/Compatibility contexts and correct cross-context behavior without spoofing; capture a real application frame using an identified app-local DLL.
5. Measure real application performance and independently reproduce the build on other supported hardware. Publish binaries only when evidence supports them.

## Contributions
GLSL semantics, texture and buffer behavior, diagnostics, WGL/GLFW prerequisites, independent tests, build reproducibility, and code review. No external binaries or game assets are published. GPLv3; see CONTRIBUTING.md.
