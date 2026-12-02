# Host-check build (NOT a PS4 build)

This directory exists only so CHLOME's C++ can be compiled and smoke-tested
with a normal host compiler (`g++`) when the real OpenOrbis toolchain isn't
installed — exactly the situation in the sandbox this project was last
worked on in (no network access, no SDK).

Run it with:

```sh
./tools/hostcheck/run.sh
```

What it does:
1. Compiles `src/*.cpp` with `g++` against `tools/hostcheck/mock_ps4.h`
   instead of the real `<ps4.h>`, producing a throw-away host binary at
   `build/hostcheck/chlome_hostcheck`.
2. Feeds it a short scripted sequence of fake pad presses (navigate views,
   open the on-screen keyboard, type a URL, submit) via
   `tools/hostcheck/scripted_input.h`, for a fixed number of frames.
3. Dumps the final framebuffer to `build/hostcheck/frame.ppm` (and, if
   Pillow is available, converts it to `frame.png`) so there is a visual
   artifact showing the UI actually laid out and rendered text, not just
   "it compiled."
4. Runs `tools/hostcheck/test_html_extract.cpp`, a standalone unit test for
   the tag-stripping HTML/link extractor, against a few fixed HTML
   fixtures (no network needed).

What this does **not** prove:
- That the real OpenOrbis toolchain compiles this code. Different compiler
  target (`x86_64-pc-freebsd12-elf`), different headers, different symbol
  names in spots explicitly flagged in the source as "unverified."
- That DualShock 4 input, video-out, or file I/O work on a real PS4.
- That the HTTP fetcher reaches a real server — there is no network in
  this sandbox, so `chlome::FetchUrl` is only unit-testable here via the
  pure parsing logic (`ExtractReadable`), not the actual socket path.
- Timing/performance on real hardware.

See `../../TEST-REPORT.md` for the authoritative, up-to-date list of what
has and hasn't been checked.
