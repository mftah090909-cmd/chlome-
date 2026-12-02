#pragma once
// Pure CPU framebuffer drawing: rectangles, lines, and bitmap-font text.
// Deliberately has ZERO dependency on any PS4 API — it only ever touches a
// plain uint32_t* pixel buffer — so it is fully testable on any host and
// its correctness does not depend on the OpenOrbis toolchain being present.
#include <cstdint>
#include <cstring>
#include <string>
#include <algorithm>
#include "chlome_font8x14.h"

namespace chlome {

struct Color {
  uint8_t r, g, b, a = 255;
};

inline uint32_t Pack(Color c) {
  return (uint32_t(c.a) << 24) | (uint32_t(c.r) << 16) | (uint32_t(c.g) << 8) | uint32_t(c.b);
}

class Canvas {
 public:
  Canvas(uint32_t* pixels, int width, int height) : pixels_(pixels), w_(width), h_(height) {}

  int width() const { return w_; }
  int height() const { return h_; }

  void Clear(Color c) {
    uint32_t v = Pack(c);
    for (int i = 0; i < w_ * h_; i++) pixels_[i] = v;
  }

  void SetPixel(int x, int y, Color c) {
    if (x < 0 || y < 0 || x >= w_ || y >= h_) return;
    pixels_[(size_t)y * w_ + x] = Pack(c);
  }

  void FillRect(int x, int y, int rw, int rh, Color c) {
    int x0 = std::max(0, x), y0 = std::max(0, y);
    int x1 = std::min(w_, x + rw), y1 = std::min(h_, y + rh);
    uint32_t v = Pack(c);
    for (int yy = y0; yy < y1; yy++) {
      uint32_t* row = pixels_ + (size_t)yy * w_;
      for (int xx = x0; xx < x1; xx++) row[xx] = v;
    }
  }

  // Rectangle outline, `thickness` px.
  void StrokeRect(int x, int y, int rw, int rh, Color c, int thickness = 1) {
    FillRect(x, y, rw, thickness, c);
    FillRect(x, y + rh - thickness, rw, thickness, c);
    FillRect(x, y, thickness, rh, c);
    FillRect(x + rw - thickness, y, thickness, rh, c);
  }

  // Draws one glyph cell at (x,y). Unsupported chars (incl. non-ASCII, e.g.
  // Arabic) render as a hollow box placeholder rather than silently
  // vanishing — see BLOCKERS.md re: Arabic text shaping not being wired up.
  void DrawChar(int x, int y, char ch, Color c, int scale = 1) {
    int idx = (unsigned char)ch - kFontFirstChar;
    bool known = (unsigned char)ch >= kFontFirstChar && (unsigned char)ch <= kFontLastChar;
    if (!known) {
      StrokeRect(x, y, kFontCellW * scale, kFontCellH * scale, c);
      return;
    }
    const uint8_t* rows = kFontData[idx];
    for (int ry = 0; ry < kFontCellH; ry++) {
      uint8_t bits = rows[ry];
      for (int rx = 0; rx < kFontCellW; rx++) {
        bool on = (bits >> (kFontCellW - 1 - rx)) & 1;
        if (!on) continue;
        if (scale == 1) {
          SetPixel(x + rx, y + ry, c);
        } else {
          FillRect(x + rx * scale, y + ry * scale, scale, scale, c);
        }
      }
    }
  }

  // Returns the pixel width the string would occupy.
  int TextWidth(const std::string& s, int scale = 1) const {
    return (int)s.size() * kFontCellW * scale;
  }

  void DrawText(int x, int y, const std::string& s, Color c, int scale = 1) {
    int cx = x;
    for (char ch : s) {
      DrawChar(cx, y, ch, c, scale);
      cx += kFontCellW * scale;
    }
  }

  // Draws text clipped/ellipsised to maxWidth pixels.
  void DrawTextClipped(int x, int y, const std::string& s, Color c, int maxWidth, int scale = 1) {
    std::string out;
    int cw = kFontCellW * scale;
    int budget = maxWidth;
    bool truncated = false;
    for (size_t i = 0; i < s.size(); i++) {
      int remaining = (int)(s.size() - i) * cw;
      if (remaining > budget && budget >= 3 * cw) {
        truncated = true;
        break;
      }
      out.push_back(s[i]);
      budget -= cw;
      if (budget < cw) { truncated = (i + 1 < s.size()); break; }
    }
    if (truncated && out.size() >= 1) {
      if (out.size() > 0) out.back() = '.';
      out += "..";
    }
    DrawText(x, y, out, c, scale);
  }

 private:
  uint32_t* pixels_;
  int w_, h_;
};

}  // namespace chlome
