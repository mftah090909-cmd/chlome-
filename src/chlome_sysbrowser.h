#pragma once
// Delegates a URL to Sony's own built-in PS4 system web browser instead of
// rendering it ourselves.
//
// WHY THIS EXISTS: a user comparison surfaced the real, documented fact
// that the PS4's built-in browser is WebKit-based (same engine family as
// Safari) — see https://en.wikipedia.org/wiki/PlayStation_4_system_software
// — and that PS4 homebrew payloads commonly call a real, confirmed symbol,
// `sceSystemServiceLaunchWebBrowser(uri, param)` from `libSceSystemService`,
// to open it with a URL (see e.g. the public ps4-payload-sdk project). That
// is a genuinely different, and far more realistic, path to "open a real
// website with real JavaScript" than CHLOME embedding its own engine
// (which remains blocked — see BLOCKERS.md #1): Sony already shipped a
// working browser; we just ask it to open a page.
//
// HONESTY LIMITS — read before trusting this:
//   - This call has NOT been tested on real hardware in any session that
//     wrote this code. The signature above is corroborated by a public
//     homebrew SDK, not by a real build+run here.
//   - Whether it actually works depends on firmware version, which
//     homebrew environment (GoldHEN/Mira/etc.) is loaded, and whether Sony
//     has restricted or removed the system browser on the user's exact
//     firmware. Sony has been winding down PS4-adjacent browser services;
//     this function either works or it doesn't on a given console, and the
//     only way to know is to try it on that console and look at the
//     return code.
//   - Even when it works, this hands control to Sony's app entirely: once
//     the system browser opens, CHLOME has no further say over what's
//     rendered, no access to the page, and no way to bring data back (no
//     scraping, no "return to this exact tab" guarantee). It is a
//     hand-off, not an embedding.
//   - This is a DIFFERENT, unrelated thing from the retired "WebKitGTK"
//     exploit chain some jailbreaks historically used on old firmware —
//     this call just opens the browser app normally, on current firmware,
//     the same way pressing its icon would.
#include "platform.h"

namespace chlome {

enum class SysBrowserResult { kLaunched, kFailedOrUnavailable, kNotSupportedHere };

inline SysBrowserResult LaunchSystemBrowser(const std::string& url) {
#if defined(CHLOME_PS4_BUILD)
  int ret = sceSystemServiceLaunchWebBrowser(url.c_str(), nullptr);
  return ret == 0 ? SysBrowserResult::kLaunched : SysBrowserResult::kFailedOrUnavailable;
#else
  (void)url;
  // Host-check build: there is no PS4 system browser to launch. Report
  // this plainly rather than faking success.
  return SysBrowserResult::kNotSupportedHere;
#endif
}

}  // namespace chlome
