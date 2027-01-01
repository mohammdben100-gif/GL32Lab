# Development progress — 1 January 2027, 18:50 UTC

| Measurement | Verified count | Approximate percent |
|---|---:|---:|
| Core commands with partial scenario evidence | 316 / 316 | 100% |
| Total commands with partial scenario evidence | 342 / 666 | 51.35% |
| Total commands without linked evidence | 324 / 666 | 48.65% |
| Fully certified commands | 0 / 666 | 0% |
| Latest planned hardware run: passing case records | 3,764 / 4,160 | 90.48% |
| Remaining planned cases in that run | 396 / 4,160 | 9.52% |
| Separate unit checks | 138 / 138 | 100% |

These percentages apply to **test coverage and this planned run, not total project completion**. No scientifically defensible overall completion percentage is available until all acceptance requirements are measured. In particular, WGL/GLFW 3.2 context creation remains 0/16 each, and Dead Cells GL 0/2.

This public source update adds 40 files and changes 24 existing source/build files (64 total). The names of all 666 commands and their statuses are in [FUNCTION_STATUS.md](FUNCTION_STATUS.md).

## Remaining work
- Diagnose the 28-second sampler2D float overload regression.
- Complete the remaining 396 planned cases after fixing the cause; repeat impacted and comprehensive tests on the new fingerprint.
- Audit 324 unlinked Compatibility-only commands, translate what is missing, and qualify the entire command set and interactions.
- Prove genuine context creation and application frames, then verify real performance and portability.

## New source files (40)

- `work/r3u/attrib165.cpp`
- `work/r3u/bind150.cpp`
- `work/r3u/blend157.cpp`
- `work/r3u/buffer146.cpp`
- `work/r3u/column156.cpp`
- `work/r3u/coverage177.cpp`
- `work/r3u/cube161.cpp`
- `work/r3u/depth162.cpp`
- `work/r3u/diag167.cpp`
- `work/r3u/edge174.cpp`
- `work/r3u/fetch167.cpp`
- `work/r3u/handoff148.cpp`
- `work/r3u/indices163.cpp`
- `work/r3u/lab/dx_columns156.hpp`
- `work/r3u/lab/dx_cube161.hpp`
- `work/r3u/lab/dx_fetch168.hpp`
- `work/r3u/lab/dx_gather168.hpp`
- `work/r3u/lab/dx_indices163.hpp`
- `work/r3u/lab/dx_order164.hpp`
- `work/r3u/lab/dx_read159.hpp`
- `work/r3u/map163.cpp`
- `work/r3u/measure172.cpp`
- `work/r3u/mip160.cpp`
- `work/r3u/mscolor152.cpp`
- `work/r3u/objects170.cpp`
- `work/r3u/packed168.cpp`
- `work/r3u/param155.cpp`
- `work/r3u/params173.cpp`
- `work/r3u/present151.cpp`
- `work/r3u/proxy153.cpp`
- `work/r3u/query175.cpp`
- `work/r3u/raster176.cpp`
- `work/r3u/read159.cpp`
- `work/r3u/rgtc158.cpp`
- `work/r3u/slots167.cpp`
- `work/r3u/targets171.cpp`
- `work/r3u/topology164.cpp`
- `work/r3u/uniforms169.cpp`
- `work/r3u/value166.cpp`
- `work/r3u/views147.cpp`

## Updated source files (24)

- `work/r3u/lab/dx_blocks.hpp`
- `work/r3u/lab/dx_buffers.hpp`
- `work/r3u/lab/dx_context.hpp`
- `work/r3u/lab/dx_depthtex72.hpp`
- `work/r3u/lab/dx_draw.hpp`
- `work/r3u/lab/dx_float76.hpp`
- `work/r3u/lab/dx_image70.hpp`
- `work/r3u/lab/dx_input98.hpp`
- `work/r3u/lab/dx_legacy.hpp`
- `work/r3u/lab/dx_more.hpp`
- `work/r3u/lab/dx_pipeline.hpp`
- `work/r3u/lab/dx_program.hpp`
- `work/r3u/lab/dx_project74.hpp`
- `work/r3u/lab/dx_samples.hpp`
- `work/r3u/lab/dx_shader62.hpp`
- `work/r3u/lab/dx_shadow72.hpp`
- `work/r3u/lab/dx_state.hpp`
- `work/r3u/lab/dx_targets.hpp`
- `work/r3u/lab/dx_texture3.hpp`
- `work/r3u/lab/dx_translate.hpp`
- `work/r3u/lab/dx_typed76.hpp`
- `work/r3u/lab/dx_values.hpp`
- `work/r3u/lab/state.hpp`
- `work/r3u/make.py`
