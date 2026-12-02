#pragma once
#include "platform.h"
#include <cstdint>

namespace chlome {

enum class Button {
  kUp, kDown, kLeft, kRight,
  kConfirm,  // Cross
  kBack,     // Circle
  kTabPrev,  // L1
  kTabNext,  // R1
  kPagePrev, // L2
  kPageNext, // R2
  kMenu,     // Options
  kBookmark,           // Square — save/remove the current bookmark
  kOpenSystemBrowser,  // Triangle — hand the current URL to Sony's own
                       // WebKit-based system browser; see chlome_sysbrowser.h
  kCount
};

// Snapshot of "is this button newly pressed this frame" for every logical
// button, independent of whether we're linked against the mock or the real
// ORBIS_PAD_BUTTON_* bitmask (the two are deliberately not required to have
// matching numeric values — see mock_ps4.h's own comment on that).
struct ButtonEdges {
  bool pressed[(int)Button::kCount] = {false};
  bool held[(int)Button::kCount] = {false};
};

class PadInput {
 public:
  bool Init() {
#if defined(CHLOME_PS4_BUILD)
    if (sceUserServiceInitialize(nullptr) != ORBIS_OK) return false;
    int32_t user = -1;
    if (sceUserServiceGetInitialUser(&user) != ORBIS_OK) return false;
    if (scePadInit() != ORBIS_OK) return false;
    // Open the primary controller for the active user (standard port, index 0).
    handle_ = scePadOpen(user, 0, 0, nullptr);
    // A missing/disconnected controller must not make the title exit before
    // VideoOut has shown the UI. Poll() returns an empty edge set until a
    // valid handle exists.
    return true;
#else
    handle_ = scePadOpen(kMockUserId, 0, 0, nullptr);
    return true;
#endif
  }

  // Polls the pad once and returns which logical buttons are newly pressed
  // this call (edge-triggered) vs. currently held.
  ButtonEdges Poll() {
    ButtonEdges edges;
#if defined(CHLOME_PS4_BUILD)
    if (handle_ < 0) return edges;
    OrbisPadData data{};
    if (scePadReadState(handle_, &data) < 0) return edges;
    uint32_t b = data.buttons;
    auto check = [&](Button bt, uint32_t mask) {
      bool now = (b & mask) != 0;
      edges.held[(int)bt] = now;
      edges.pressed[(int)bt] = now && !prev_held_[(int)bt];
      prev_held_[(int)bt] = now;
    };
    // ORBIS_PAD_BUTTON_* names come from the real <pad.h>; mapped here once
    // so the rest of the app only ever deals in logical chlome::Button.
    check(Button::kUp, ORBIS_PAD_BUTTON_UP);
    check(Button::kDown, ORBIS_PAD_BUTTON_DOWN);
    check(Button::kLeft, ORBIS_PAD_BUTTON_LEFT);
    check(Button::kRight, ORBIS_PAD_BUTTON_RIGHT);
    check(Button::kConfirm, ORBIS_PAD_BUTTON_CROSS);
    check(Button::kBack, ORBIS_PAD_BUTTON_CIRCLE);
    check(Button::kTabPrev, ORBIS_PAD_BUTTON_L1);
    check(Button::kTabNext, ORBIS_PAD_BUTTON_R1);
    check(Button::kPagePrev, ORBIS_PAD_BUTTON_L2);
    check(Button::kPageNext, ORBIS_PAD_BUTTON_R2);
    check(Button::kMenu, ORBIS_PAD_BUTTON_OPTIONS);
    check(Button::kBookmark, ORBIS_PAD_BUTTON_SQUARE);
    check(Button::kOpenSystemBrowser, ORBIS_PAD_BUTTON_TRIANGLE);
#else
    MockPadData data{};
    scePadReadState(handle_, &data);
    uint32_t b = data.buttons;
    auto check = [&](Button bt, uint32_t mask) {
      bool now = (b & mask) != 0;
      edges.held[(int)bt] = now;
      edges.pressed[(int)bt] = now && !prev_held_[(int)bt];
      prev_held_[(int)bt] = now;
    };
    check(Button::kUp, PAD_UP);
    check(Button::kDown, PAD_DOWN);
    check(Button::kLeft, PAD_LEFT);
    check(Button::kRight, PAD_RIGHT);
    check(Button::kConfirm, PAD_CROSS);
    check(Button::kBack, PAD_CIRCLE);
    check(Button::kTabPrev, PAD_L1);
    check(Button::kTabNext, PAD_R1);
    check(Button::kPagePrev, PAD_L2);
    check(Button::kPageNext, PAD_R2);
    check(Button::kMenu, PAD_OPTIONS);
    check(Button::kBookmark, PAD_SQUARE);
    check(Button::kOpenSystemBrowser, PAD_TRIANGLE);
#endif
    return edges;
  }

 private:
  int32_t handle_ = -1;
  bool prev_held_[(int)Button::kCount] = {false};
};

}  // namespace chlome
