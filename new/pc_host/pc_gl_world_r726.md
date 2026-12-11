# R726: Linux OpenGL CPU CLUT optimization

Reuse the existing R578 frame-local CLUT maps and canonical CRY lookup table already built with the source-world packet for OpenGL foreground extraction. QCONV is still read live. The original scalar conversion is used for small buffers (<4096 pixels) or missing lookup tables; neutral effects and invalid QCONV remain no-ops. GPU shader formulas, original Jaguar source and licensing remain untouched. No external implementation or retail ROM bundled. Linux is the active development platform, Windows/macOS remain deferred.

The first candidate using the simpler micro-optimization was rejected after Clang slowdown. The accepted span implementation matches the original scalar output across 25,050,583 differential pixels per compiler, including random RGB, all 65,536 CRY colors, QCONV mutation, small buffers, missing LUT, invalid QCONV and endpoint/interpolated effects. Both Linux Release builds were incrementally rebuilt; 13 focused regression tests per compiler passed, including synthetic GL readbacks. See clut benchmark logs for eight-call average times at 1080p. Benchmarks are isolated CPU spans, not gameplay FPS or physical GPU testing. Full CPU world/reference and sprite pass remain active. Full regression suite not rerun. Existing Clang linker warning and unavailable audio hardware.

Retail verification (Mesa llvmpipe):
gcc: harness status 0; [OpenGL] Summary: 274 source frames, 274 readbacks verified, 0 rejected captures
clang: harness status 0; [OpenGL] Summary: 248 source frames, 248 readbacks verified, 0 rejected captures
