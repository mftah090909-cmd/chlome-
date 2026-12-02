#pragma once

// ---------------------------------------------------------------------------
// Platform switch.
//
// CHLOME_PS4_BUILD is defined by the Makefile when compiling with the real
// OpenOrbis toolchain (clang targeting x86_64-pc-freebsd12-elf). OpenOrbis
// v0.5.4 exposes per-library headers, not a <ps4.h> aggregate header.
//
// When CHLOME_PS4_BUILD is NOT defined, we are compiling with a normal host
// compiler (g++ on Linux, used by tools/hostcheck/) against small mock
// headers in tools/hostcheck/mock_ps4.h. That build exists ONLY to catch
// C++ syntax/logic errors in this source tree on a machine that has no PS4
// SDK installed. It produces a throw-away host binary, talks to no real
// controller or GPU, and is NOT evidence that the code builds or runs on an
// actual PS4 — see TEST-REPORT.md for exactly what was and wasn't verified.
// ---------------------------------------------------------------------------
#if defined(CHLOME_PS4_BUILD)
#include <time.h>
// OpenOrbis v0.5.4 does not provide a single <ps4.h> umbrella header.
// Include the public per-library headers used by this application.
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <orbis/VideoOut.h>
#include <orbis/libkernel.h>
#include <orbis/_types/errors.h>

// OpenOrbis exposes this entry point in SystemService.h without a prototype.
// The public homebrew ABI uses (const char*, void*); declare that ABI here.
extern "C" int32_t sceSystemServiceLaunchWebBrowser(const char* uri, void* param);
#else
#include "../tools/hostcheck/mock_ps4.h"
#endif
