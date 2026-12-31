# Development ledger — 2026-12-31

## Verified baseline / snapshot 145
- Four builds; 368 exports per build. Hardware suite: 2,112 scoped passes, 138 unit checks, 16 primary app-local loads and 20 secondary checks.
- No public 3.2 Core or Compatibility context: WGL 0/16, GLFW 0/16; Dead Cells GL 0/2 (0x2095).
- Internal DXGI event synchronization benchmark: x86 2607.833 to 1825.315 ms; x64 2588.150 to 1814.607 ms, ~30% improvement in a 60-frame diagnostic. glFinish wait about 829 to 26 ms; GPU timestamp ~11.85 ms unchanged.
- Evidence CSVs are scoped scenario records, not proof of API conformance.

## Latest internal work (not included in the snapshot)
- 146: 34 failures organized into two root groups, trace minimization 428 to 320 lines, 320 deletion checks; 35 qualification conditions and 108 affected cases identified. 104/104 incremental x86/x64 cases including 48 new cases, 30 typed buffer texture formats, partial tails, resizing, empty/shared buffer metadata, 576 draw/readback checks and 2,064 assertions.
- 147: two simultaneous R8UI/R32UI views across 14 lengths, 56 verified result pixels and independent signed-modulo reference. Four architecture/build paths checked. 182 offline evidence mutations rejected. Not fully qualified.
- No game or general OpenGL 3.2 compatibility verified. No percentage completion asserted.

## Next priorities, in order
1. Audit the 146/147 source and evidence against the 145 baseline.
2. Diagnose excess shared-buffer uploads (15 vs expected 12) and allocation/rebind counts using measured counters.
3. Close real WGL/GLFW creation prerequisites, especially capability/profile checks. Request an actual 3.2 Core or Compatibility context; no spoofing.
4. Integrate 146/147 into the next four-build regression suite (554 cases per build before adding more), run only impacted tests during iteration and full verification for release.
5. Expand shader translation, texture/buffer formats, MSAA and geometry/state transition coverage as identified by the conformance ledger. Keep the quarantined packed depth-layer path disabled until safely resolved.
6. Test independent applications on permitted app-local copies, record exact library fingerprints, context and first presented frame. No title-specific patches, no claims without proof.
7. Portability: reproduce builds on clean Windows and other supported GPUs, provide dependency versions and a safe test guide. Publish a binary only after successful qualification.

## Areas for contributors
WGL/GLFW context creation; GLSL 1.50 semantic translation; D3D11 FL10_0 feature behavior; independent software or pixel oracles; x86 and x64 portability; documentation and reproduction of scoped failures.
