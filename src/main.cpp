// CHLOME PS4 native shell.
//
// This replaces the earlier bootstrap-only entry point with a real,
// controller-driven UI (tabs, address bar + on-screen keyboard, bookmarks,
// history, downloads list, settings) rendered to a software framebuffer.
//
// What this IS: a native PS4 application shell with real DualShock 4 input
// handling, a real software renderer, real file-backed persistence, and a
// real (but HTTP-only, TLS-less) page fetcher with a tag-stripping text/
// link extractor as the "reader mode" fallback the handoff doc asked for
// when full engine rendering isn't available.
//
// What this is NOT: a WebKit/Chromium browser. No HTML layout, CSS,
// JavaScript, images, or HTTPS are implemented. See BLOCKERS.md for the
// complete, current list of what's missing and why.
#include "platform.h"
#include "chlome_pad.h"
#include "chlome_video.h"
#include "chlome_renderer.h"
#include "chlome_ui.h"
#include <string>
#include <cstdio>
#include <cstdarg>

#if defined(CHLOME_PS4_BUILD)
#include <sys/stat.h>
static std::string DataDir() {
  // Sandboxed per-title data directory, matching the common OpenOrbis
  // homebrew convention of writing under /data/<title id>/. OpenOrbis links
  // against a musl libc port, so plain POSIX mkdir() is used here rather
  // than a Sce-prefixed call; create on first run, ignore EEXIST.
  const char* dir = "/data/CHLM00001";
  mkdir(dir, 0777);
  return dir;
}
#else
#include <cstdlib>
#include <fstream>
#include <sstream>
static std::string DataDir() {
  const char* env = std::getenv("CHLOME_DATA_DIR");
  std::string dir = env ? env : "/tmp/chlome-hostcheck-data";
  std::string cmd = "mkdir -p " + dir;
  if (std::system(cmd.c_str()) != 0) {
    std::puts("Warning: mkdir -p for data dir failed; writes below may fail too.");
  }
  return dir;
}

// Host-check only: loads a plain-text scripted button sequence (one token
// per line: UP/DOWN/LEFT/RIGHT/CROSS/CIRCLE/L1/R1/L2/R2/OPTIONS/RELEASE)
// into the mock pad queue so the UI can be driven deterministically
// without a live controller. Never compiled into the PS4 build.
static uint32_t TokenToMask(const std::string& tok) {
  if (tok == "UP") return PAD_UP;
  if (tok == "DOWN") return PAD_DOWN;
  if (tok == "LEFT") return PAD_LEFT;
  if (tok == "RIGHT") return PAD_RIGHT;
  if (tok == "CROSS") return PAD_CROSS;
  if (tok == "CIRCLE") return PAD_CIRCLE;
  if (tok == "L1") return PAD_L1;
  if (tok == "R1") return PAD_R1;
  if (tok == "L2") return PAD_L2;
  if (tok == "R2") return PAD_R2;
  if (tok == "OPTIONS") return PAD_OPTIONS;
  if (tok == "SQUARE") return PAD_SQUARE;
  return 0;  // RELEASE or unknown -> no buttons held
}

static void LoadScript(const std::string& path) {
  std::ifstream f(path);
  std::string line;
  while (std::getline(f, line)) {
    while (!line.empty() && (line.back() == '\r' || line.back() == '\n' || line.back() == ' ')) line.pop_back();
    if (line.empty() || line[0] == '#') continue;
    MockPadData d;
    d.buttons = TokenToMask(line);
    MockPadQueue().push_back(d);
  }
}
#endif

static void BootLog(const std::string& data_dir, const char* fmt, ...) {
  std::string path = data_dir + "/boot.log";
  FILE* f = std::fopen(path.c_str(), "a");
  if (!f) return;
  va_list args;
  va_start(args, fmt);
  std::vfprintf(f, fmt, args);
  va_end(args);
  std::fputc('\n', f);
  std::fclose(f);
}

int main(int argc, char** argv) {
  const std::string data_dir = DataDir();
  BootLog(data_dir, "CHLOME boot: title=CHLM00001 version=01.00");

  chlome::PadInput pad;
  if (!pad.Init()) {
    std::puts("Pad init failed.");
    BootLog(data_dir, "PadInput::Init failed");
    return 1;
  }
  BootLog(data_dir, "PadInput initialized");

  chlome::Video video;
  if (!video.Init(1280, 720)) {
    std::puts("Video init failed.");
    BootLog(data_dir, "Video::Init failed");
    return 1;
  }
  BootLog(data_dir, "Video initialized: 1280x720");

  chlome::App app(data_dir);
  BootLog(data_dir, "Application initialized");

#if !defined(CHLOME_PS4_BUILD)
  // Host-check only: optional scripted run for automated, non-interactive
  // verification (see tools/hostcheck/). Real PS4 builds never take this
  // branch.
  int max_frames = -1;
  const char* dump_path = nullptr;
  for (int i = 1; i < argc; i++) {
    if (std::string(argv[i]) == "--frames" && i + 1 < argc) max_frames = std::atoi(argv[++i]);
    if (std::string(argv[i]) == "--dump-ppm" && i + 1 < argc) dump_path = argv[++i];
    if (std::string(argv[i]) == "--script" && i + 1 < argc) LoadScript(argv[++i]);
  }
  int frame = 0;
#endif

  bool running = true;
  while (running) {
    chlome::ButtonEdges edges = pad.Poll();
    running = app.Update(edges);

    chlome::Canvas canvas(video.BackBuffer(), video.width(), video.height());
    app.Render(canvas);
    video.Present();

#if defined(CHLOME_PS4_BUILD)
    sceKernelUsleep(16000);  // ~60Hz pacing; replace with vblank-synced timing if available
#else
    sceKernelUsleep(1000);
    if (max_frames >= 0 && ++frame >= max_frames) running = false;
#endif
  }

#if !defined(CHLOME_PS4_BUILD)
  if (dump_path) MockDumpFramebufferPPM(dump_path);
#endif

  return 0;
}
