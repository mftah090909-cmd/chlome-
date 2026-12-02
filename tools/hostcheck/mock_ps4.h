#pragma once
// ===========================================================================
// MOCK PS4 SDK SURFACE — HOST-CHECK BUILD ONLY.
//
// This header is NOT the OpenOrbis toolchain. It is a small, hand-written
// stand-in for the handful of PS4 system-library calls CHLOME's native shell
// uses (libScePad, libSceVideoOut, libSceUserService, libSceNet-ish sockets),
// written purely so this project's C++ can be compiled and logically
// exercised with a normal host g++ when the real OpenOrbis toolchain isn't
// installed (as in this sandboxed session: no network, no SDK).
//
// Everything in here is fabricated for testing convenience:
//   - button bit values are NOT Sony's real SCE_PAD_BUTTON_* layout
//   - the "video out" is a plain heap buffer, not GPU memory
//   - "pad state" is driven by a scripted queue or stdin, not a real DS4
// None of this proves the real PS4 build will compile or behave the same —
// see TEST-REPORT.md. When CHLOME_PS4_BUILD is defined, none of this file
// is used; the real <ps4.h> is included instead.
// ===========================================================================
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <deque>
#include <unistd.h>

// ---- basic result/type aliases matching common OpenOrbis naming ----------
using SceUserServiceUserId = int32_t;
using SceVideoOutHandle = int32_t;
using ScePadHandle = int32_t;
constexpr int32_t SCE_OK = 0;
constexpr SceUserServiceUserId kMockUserId = 1;

// ---- pad ------------------------------------------------------------------
// Mock button bitmask. NOT Sony's real bit layout.
enum MockPadButton : uint32_t {
  PAD_UP = 1u << 0,
  PAD_DOWN = 1u << 1,
  PAD_LEFT = 1u << 2,
  PAD_RIGHT = 1u << 3,
  PAD_CROSS = 1u << 4,   // confirm
  PAD_CIRCLE = 1u << 5,  // back
  PAD_TRIANGLE = 1u << 6,
  PAD_SQUARE = 1u << 7,
  PAD_L1 = 1u << 8,  // prev tab
  PAD_R1 = 1u << 9,  // next tab
  PAD_L2 = 1u << 10, // page up
  PAD_R2 = 1u << 11, // page down
  PAD_OPTIONS = 1u << 12,
  PAD_TOUCHPAD = 1u << 13,
};

struct MockPadData {
  uint32_t buttons = 0;
  uint8_t leftStickX = 128, leftStickY = 128;
  uint8_t rightStickX = 128, rightStickY = 128;
};

// A tiny scripted-input queue so automated host checks can drive the UI
// deterministically (see tools/hostcheck/scripted_input.h) instead of
// requiring a live keyboard. If empty, scePadReadStateMock() reports "no
// buttons held" every call.
inline std::deque<MockPadData>& MockPadQueue() {
  static std::deque<MockPadData> q;
  return q;
}

inline int scePadInit() { return SCE_OK; }
inline ScePadHandle scePadOpen(SceUserServiceUserId, int32_t, int32_t, const void*) { return 1; }
inline int scePadReadState(ScePadHandle, MockPadData* data) {
  auto& q = MockPadQueue();
  if (!q.empty()) {
    *data = q.front();
    q.pop_front();
  } else {
    *data = MockPadData{};
  }
  return SCE_OK;
}

inline int sceUserServiceInitialize(const void*) { return SCE_OK; }
inline int sceUserServiceGetInitialUser(SceUserServiceUserId* out) { *out = kMockUserId; return SCE_OK; }

// ---- video (software framebuffer standing in for GPU scan-out) -----------
struct MockFramebuffer {
  int width = 1280;
  int height = 720;
  std::vector<uint32_t> pixels; // 0xAARRGGBB
  MockFramebuffer() { pixels.assign((size_t)width * height, 0xFF000000u); }
};

inline MockFramebuffer& MockFB() {
  static MockFramebuffer fb;
  return fb;
}

inline SceVideoOutHandle sceVideoOutOpen(SceUserServiceUserId, int32_t, int32_t, const void*) { return 1; }
inline int sceVideoOutRegisterBuffers(SceVideoOutHandle, int32_t, void**, int32_t, const void*) { return SCE_OK; }
inline int sceVideoOutSubmitFlip(SceVideoOutHandle, int32_t, int32_t, int64_t) { return SCE_OK; }
inline int sceVideoOutWaitVblank(SceVideoOutHandle) { return SCE_OK; }

// Dumps the current framebuffer to a PPM file (trivial, dependency-free
// image format) so a host-check run leaves a visual artifact behind.
inline void MockDumpFramebufferPPM(const char* path) {
  auto& fb = MockFB();
  FILE* f = std::fopen(path, "wb");
  if (!f) return;
  std::fprintf(f, "P6\n%d %d\n255\n", fb.width, fb.height);
  std::vector<uint8_t> row(fb.width * 3);
  for (int y = 0; y < fb.height; y++) {
    for (int x = 0; x < fb.width; x++) {
      uint32_t px = fb.pixels[(size_t)y * fb.width + x];
      row[x * 3 + 0] = (px >> 16) & 0xFF;
      row[x * 3 + 1] = (px >> 8) & 0xFF;
      row[x * 3 + 2] = px & 0xFF;
    }
    std::fwrite(row.data(), 1, row.size(), f);
  }
  std::fclose(f);
}

// ---- misc kernel-ish helpers ----------------------------------------------
inline void sceKernelUsleep(unsigned usec) { usleep(usec); }
inline void sceKernelExit(int code) { std::exit(code); }
