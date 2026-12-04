#pragma once
#include <string>
#include <vector>
#include <algorithm>
#include "chlome_pad.h"
#include "chlome_renderer.h"
#include "chlome_store.h"
#include "chlome_net.h"
#include "chlome_html_extract.h"
#include "chlome_sysbrowser.h"

namespace chlome {

enum class View { kHome, kBookmarks, kHistory, kDownloads, kSettings, kCount };
constexpr const char* kViewLabel[] = {"HOME", "BOOKMARKS", "HISTORY", "DOWNLOADS", "SETTINGS"};

struct Tab {
  std::string title = "New Tab";
  std::string url;
  std::string status;        // last fetch error/info shown to the user
  ExtractedPage page;        // last successfully extracted content
  bool has_content = false;
};

// A tiny on-screen QWERTY-ish keyboard driven entirely by D-pad + Cross, so
// text entry doesn't depend on Sony's IME dialog (which this offline
// session couldn't verify against real headers — see BLOCKERS.md).
class OnScreenKeyboard {
 public:
  static constexpr int kCols = 11;
  // Rows of single-char keys; last row has multi-char action keys handled
  // specially (space / back / clear / go / cancel).
  inline static const char* kRows[4] = {
      "1234567890-",
      "qwertyuiop.",
      "asdfghjkl:/",
      "zxcvbnm_~?=",
  };

  void Reset(const std::string& initial) {
    buffer_ = initial;
    row_ = 0;
    col_ = 0;
    on_action_row_ = false;
    action_col_ = 0;
  }

  const std::string& buffer() const { return buffer_; }

  // Returns true + sets `submitted` when the user confirms entry (Enter)
  // or cancels (Circle, submitted=false path signaled via return false).
  // Returns false while still editing.
  bool Update(const ButtonEdges& e, bool* submitted, bool* cancelled) {
    *submitted = false;
    *cancelled = false;
    constexpr int kActionCount = 5;  // Space, Back, Clear, Go, Cancel
    if (e.pressed[(int)Button::kDown]) {
      if (!on_action_row_ && row_ == 3) { on_action_row_ = true; }
      else if (!on_action_row_) row_ = std::min(row_ + 1, 3);
    }
    if (e.pressed[(int)Button::kUp]) {
      if (on_action_row_) { on_action_row_ = false; row_ = 3; }
      else row_ = std::max(row_ - 1, 0);
    }
    if (on_action_row_) {
      if (e.pressed[(int)Button::kRight]) action_col_ = std::min(action_col_ + 1, kActionCount - 1);
      if (e.pressed[(int)Button::kLeft]) action_col_ = std::max(action_col_ - 1, 0);
    } else {
      if (e.pressed[(int)Button::kRight]) col_ = std::min(col_ + 1, kCols - 1);
      if (e.pressed[(int)Button::kLeft]) col_ = std::max(col_ - 1, 0);
    }
    if (e.pressed[(int)Button::kConfirm]) {
      if (on_action_row_) {
        switch (action_col_) {
          case 0: buffer_ += ' '; break;
          case 1: if (!buffer_.empty()) buffer_.pop_back(); break;
          case 2: buffer_.clear(); break;
          case 3: *submitted = true; break;
          case 4: *cancelled = true; break;
        }
      } else {
        buffer_ += kRows[row_][col_];
      }
    }
    if (e.pressed[(int)Button::kBack]) *cancelled = true;
    return *submitted || *cancelled;
  }

  void Render(Canvas& cv, int x, int y) {
    Color fg{220, 226, 236}, hi{90, 220, 230}, dim{110, 120, 140};
    for (int r = 0; r < 4; r++) {
      for (int c = 0; c < kCols; c++) {
        bool sel = !on_action_row_ && r == row_ && c == col_;
        char glyph = kRows[r][c];
        Color col = sel ? hi : fg;
        if (sel) cv.FillRect(x + c * 22 - 2, y + r * 18 - 2, 20, 18, Color{30, 40, 55});
        cv.DrawChar(x + c * 22, y + r * 18, glyph, col);
      }
    }
    const char* actions[5] = {"SPACE", "BKSP", "CLEAR", "GO", "CANCEL"};
    int ax = x;
    int ay = y + 4 * 18 + 6;
    for (int i = 0; i < 5; i++) {
      bool sel = on_action_row_ && action_col_ == i;
      Color col = sel ? hi : dim;
      if (sel) cv.FillRect(ax - 2, ay - 2, (int)strlen_(actions[i]) * 8 + 4, 18, Color{30, 40, 55});
      cv.DrawText(ax, ay, actions[i], col);
      ax += (int)strlen_(actions[i]) * 8 + 20;
    }
  }

 private:
  static size_t strlen_(const char* s) { return std::char_traits<char>::length(s); }
  std::string buffer_;
  int row_ = 0, col_ = 0;
  bool on_action_row_ = false;
  int action_col_ = 0;
};

class App {
 public:
  explicit App(std::string data_dir) : store_(data_dir) {
    store_.LoadBookmarks(&bookmarks_);
    store_.LoadHistory(&history_);
    store_.LoadDownloads(&downloads_);
    tabs_.push_back(Tab{});
  }

  // Returns false once the user has asked to exit the app.
  bool Update(const ButtonEdges& e) {
    tick_++;
    if (editing_address_) {
      bool submitted = false, cancelled = false;
      if (kbd_.Update(e, &submitted, &cancelled)) {
        if (submitted) GoTo(kbd_.buffer());
        editing_address_ = false;
      }
      return true;
    }

    if (e.pressed[(int)Button::kMenu]) {
      want_exit_ = true;
      return false;
    }
    if (e.pressed[(int)Button::kTabNext]) {
      view_ = (View)(((int)view_ + 1) % (int)View::kCount);
      selected_link_ = 0;
    }
    if (e.pressed[(int)Button::kTabPrev]) {
      view_ = (View)(((int)view_ + (int)View::kCount - 1) % (int)View::kCount);
      selected_link_ = 0;
    }

    switch (view_) {
      case View::kHome: UpdateHome(e); break;
      case View::kBookmarks: UpdateSimpleList(e, (int)bookmarks_.size()); break;
      case View::kHistory: UpdateSimpleList(e, (int)history_.size()); break;
      case View::kDownloads: UpdateSimpleList(e, (int)downloads_.size()); break;
      default: break;
    }
    return true;
  }

  void Render(Canvas& cv) {
    cv.Clear(Color{9, 13, 24});
    DrawTopBar(cv);
    int content_y = 70;
    switch (view_) {
      case View::kHome: RenderHome(cv, content_y); break;
      case View::kBookmarks: RenderList(cv, content_y, "BOOKMARKS", BookmarkLines()); break;
      case View::kHistory: RenderList(cv, content_y, "HISTORY", HistoryLines()); break;
      case View::kDownloads: RenderList(cv, content_y, "DOWNLOADS", DownloadLines()); break;
      case View::kSettings: RenderSettings(cv, content_y); break;
      default: break;
    }
    if (editing_address_) {
      cv.FillRect(40, cv.height() - 180, cv.width() - 80, 150, Color{18, 22, 36});
      cv.StrokeRect(40, cv.height() - 180, cv.width() - 80, 150, Color{70, 200, 210});
      cv.DrawText(56, cv.height() - 168, "Go to: " + kbd_.buffer(), Color{230, 236, 245});
      kbd_.Render(cv, 56, cv.height() - 140);
    }
    if (!tabs_[active_tab_].status.empty()) {
      cv.DrawText(20, cv.height() - 24, tabs_[active_tab_].status, Color{255, 170, 90});
    }
  }

  bool want_exit() const { return want_exit_; }

 private:
  void GoTo(const std::string& input) {
    Tab& t = tabs_[active_tab_];
    std::string url = Normalize(input);
    t.url = url;
    t.status = "Loading...";

    // On real PS4 builds the platform browser is the only browser engine
    // available without redistributing Sony's proprietary WebKit.  Hand the
    // URL to it first so HTTPS, JavaScript, CSS, media and modern sites are
    // handled by the actual system browser instead of the deliberately
    // limited native reader below.  If the firmware/HEN rejects the handoff,
    // retain the reader as a transparent HTTP fallback.
#if defined(CHLOME_PS4_BUILD)
    auto system_result = LaunchSystemBrowser(url);
    if (system_result == SysBrowserResult::kLaunched) {
      history_.insert(history_.begin(), HistoryEntry{url, tick_});
      if (history_.size() > 200) history_.resize(200);
      store_.SaveHistory(history_);
      t.status = "Opened in PS4 system browser.";
      return;
    }
#endif

    FetchResult r = FetchUrl(url);
    if (!r.ok) {
      t.status = r.error.empty() ? "Failed to load." : r.error;
      t.has_content = false;
      return;
    }
    t.page = ExtractReadable(r.body);
    t.title = t.page.title.empty() ? url : t.page.title;
    t.has_content = true;
    t.status.clear();
    history_.insert(history_.begin(), HistoryEntry{url, tick_});
    if (history_.size() > 200) history_.resize(200);
    store_.SaveHistory(history_);
    selected_link_ = 0;
  }

  static std::string Normalize(const std::string& in) {
    if (in.rfind("http://", 0) == 0 || in.rfind("https://", 0) == 0) return in;
    bool looks_like_domain = in.find('.') != std::string::npos && in.find(' ') == std::string::npos;
    if (looks_like_domain) return "https://" + in;
    std::string q = in;
    for (auto& c : q) if (c == ' ') c = '+';
    return "https://duckduckgo.com/html/?q=" + q;
  }

  void UpdateHome(const ButtonEdges& e) {
    Tab& t = tabs_[active_tab_];
    if (e.pressed[(int)Button::kConfirm] && focus_ == 0) {
      editing_address_ = true;
      kbd_.Reset(t.url);
      return;
    }
    if (t.has_content && !t.page.links.empty()) {
      if (e.pressed[(int)Button::kDown]) selected_link_ = std::min(selected_link_ + 1, (int)t.page.links.size() - 1);
      if (e.pressed[(int)Button::kUp]) selected_link_ = std::max(selected_link_ - 1, 0);
      if (e.pressed[(int)Button::kConfirm] && focus_ == 1) GoTo(t.page.links[selected_link_].href);
    }
    if (e.pressed[(int)Button::kPageNext]) focus_ = std::min(focus_ + 1, 1);
    if (e.pressed[(int)Button::kPagePrev]) focus_ = std::max(focus_ - 1, 0);
    if (e.pressed[(int)Button::kBookmark] && !t.url.empty()) {
      auto it = std::find_if(bookmarks_.begin(), bookmarks_.end(), [&](const Bookmark& b) { return b.url == t.url; });
      if (it != bookmarks_.end()) {
        t.status = "Already bookmarked.";
      } else {
        bookmarks_.push_back({t.title.empty() ? t.url : t.title, t.url});
        if (store_.SaveBookmarks(bookmarks_)) t.status = "Bookmark saved.";
        else t.status = "Could not save bookmark.";
      }
    }
    if (e.pressed[(int)Button::kBack]) {
      t.url.clear();
      t.has_content = false;
      t.status.clear();
    }
    if (e.pressed[(int)Button::kOpenSystemBrowser] && !t.url.empty()) {
      // Hands the current URL to Sony's own WebKit-based system browser
      // instead of our in-app reader — see chlome_sysbrowser.h for exactly
      // what is and isn't verified about this path.
      auto r = LaunchSystemBrowser(t.url);
      if (r == SysBrowserResult::kLaunched) t.status = "Opened in system browser.";
      else if (r == SysBrowserResult::kNotSupportedHere) t.status = "System browser hand-off is PS4-only (not available in this host check).";
      else t.status = "Could not launch the system browser (unavailable on this firmware/HEN setup, or Sony has disabled it).";
    }
  }

  void UpdateSimpleList(const ButtonEdges& e, int count) {
    if (count == 0) { selected_link_ = 0; return; }
    selected_link_ = std::max(0, std::min(selected_link_, count - 1));
    if (e.pressed[(int)Button::kDown]) selected_link_ = std::min(selected_link_ + 1, count - 1);
    if (e.pressed[(int)Button::kUp]) selected_link_ = std::max(selected_link_ - 1, 0);
    if (view_ == View::kBookmarks && e.pressed[(int)Button::kBookmark] && selected_link_ < (int)bookmarks_.size()) {
      bookmarks_.erase(bookmarks_.begin() + selected_link_);
      store_.SaveBookmarks(bookmarks_);
      selected_link_ = bookmarks_.empty() ? 0 : std::min(selected_link_, (int)bookmarks_.size() - 1);
      return;
    }
    if (e.pressed[(int)Button::kConfirm]) {
      std::string url;
      if (view_ == View::kBookmarks && selected_link_ < (int)bookmarks_.size()) url = bookmarks_[selected_link_].url;
      if (view_ == View::kHistory && selected_link_ < (int)history_.size()) url = history_[selected_link_].url;
      if (!url.empty()) { view_ = View::kHome; GoTo(url); }
    }
  }

  std::vector<std::string> BookmarkLines() const {
    std::vector<std::string> out;
    for (auto& b : bookmarks_) out.push_back(b.title.empty() ? b.url : b.title + "  -  " + b.url);
    if (out.empty()) out.push_back("No bookmarks yet.");
    return out;
  }
  std::vector<std::string> HistoryLines() const {
    std::vector<std::string> out;
    for (auto& h : history_) out.push_back(h.url);
    if (out.empty()) out.push_back("History is empty.");
    return out;
  }
  std::vector<std::string> DownloadLines() const {
    std::vector<std::string> out;
    for (auto& d : downloads_) {
      const char* st = d.status == DownloadStatus::kDone ? "DONE" : d.status == DownloadStatus::kFailed ? "FAILED"
                        : d.status == DownloadStatus::kCancelled ? "CANCELLED" : "PENDING";
      out.push_back(std::string(st) + "  " + d.filename);
    }
    out.push_back("Downloads require a fetched-file target; see BLOCKERS.md.");
    return out;
  }

  void DrawTopBar(Canvas& cv) {
    cv.FillRect(0, 0, cv.width(), 52, Color{14, 18, 30});
    cv.DrawText(24, 18, "CHLOME", Color{120, 230, 235}, 2);
    int x = 180;
    for (int i = 0; i < (int)View::kCount; i++) {
      bool sel = (int)view_ == i;
      Color c = sel ? Color{255, 255, 255} : Color{120, 130, 150};
      if (sel) cv.FillRect(x - 6, 12, cv.TextWidth(kViewLabel[i]) + 12, 28, Color{40, 70, 90});
      cv.DrawText(x, 18, kViewLabel[i], c);
      x += cv.TextWidth(kViewLabel[i]) + 36;
    }
    cv.DrawText(cv.width() - 420, 18, "L1/R1 sections  SQUARE:bookmark  TRI:reopen browser", Color{90, 100, 120});
  }

  void RenderHome(Canvas& cv, int y) {
    Tab& t = tabs_[active_tab_];
    bool addr_focus = focus_ == 0;
    cv.StrokeRect(20, y, cv.width() - 40, 30, addr_focus ? Color{90, 220, 230} : Color{60, 66, 84});
    cv.DrawText(30, y + 8, t.url.empty() ? "[Cross] enter address or search..." : t.url, Color{210, 216, 226});
    y += 50;
    if (!t.has_content) {
      cv.DrawText(20, y, "Enter a URL or search term, then press Cross", Color{150, 160, 180});
      cv.DrawText(20, y + 18, "CHLOME opens real sites in the PS4 system browser", Color{150, 160, 180});
      return;
    }
    cv.DrawText(20, y, t.title, Color{230, 236, 245}, 1);
    y += 24;
    // Wrapped reader text, clipped to a fixed number of lines for now
    // (scrolling via L2/R2 page keys is wired to `focus_`, not yet to a
    // text scroll offset — see BLOCKERS.md "reader-mode scrolling").
    std::string line;
    int lines_drawn = 0;
    const int max_lines = 10;
    const int wrap_chars = (cv.width() - 40) / chlome::kFontCellW;
    for (char c : t.page.text) {
      if (c == '\n' || (int)line.size() >= wrap_chars) {
        cv.DrawText(20, y, line, Color{190, 198, 212});
        y += 16;
        line.clear();
        if (++lines_drawn >= max_lines) break;
      }
      if (c != '\n') line += c;
    }
    if (lines_drawn < max_lines && !line.empty()) cv.DrawText(20, y, line, Color{190, 198, 212});
    y += 24;
    cv.DrawText(20, y, "LINKS (Up/Down, Cross to follow):", Color{140, 150, 170});
    y += 18;
    for (int i = 0; i < (int)t.page.links.size() && i < 6; i++) {
      bool sel = focus_ == 1 && selected_link_ == i;
      Color c = sel ? Color{90, 230, 235} : Color{130, 190, 220};
      cv.DrawTextClipped(30, y, t.page.links[i].label, c, cv.width() - 60);
      y += 16;
    }
  }

  void RenderList(Canvas& cv, int y, const char* title, const std::vector<std::string>& lines) {
    cv.DrawText(20, y, title, Color{230, 236, 245}, 1);
    y += 28;
    for (size_t i = 0; i < lines.size(); i++) {
      bool sel = (int)i == selected_link_;
      if (sel) cv.FillRect(16, y - 2, cv.width() - 32, 18, Color{24, 32, 48});
      cv.DrawTextClipped(24, y, lines[i], sel ? Color{140, 230, 235} : Color{190, 198, 212}, cv.width() - 60);
      y += 20;
    }
  }

  void RenderSettings(Canvas& cv, int y) {
    cv.DrawText(20, y, "SETTINGS", Color{230, 236, 245}, 1);
    y += 28;
    cv.DrawText(20, y, "Rendering: text-mode reader fallback (no CSS/JS/images).", Color{190, 198, 212});
    y += 18;
    cv.DrawText(20, y, "Network (in-app): plain HTTP only. HTTPS not implemented.", Color{190, 198, 212});
    y += 18;
    cv.DrawText(20, y, "Real sites + JS: Cross opens the URL in Sony's", Color{190, 198, 212});
    y += 18;
    cv.DrawText(20, y, "own system browser (WebKit) -- unverified on real hardware.", Color{190, 198, 212});
    y += 18;
    cv.DrawText(20, y, "See BLOCKERS.md for the full, current limitation list.", Color{190, 198, 212});
  }

  Store store_;
  std::vector<Tab> tabs_;
  int active_tab_ = 0;
  std::vector<Bookmark> bookmarks_;
  std::vector<HistoryEntry> history_;
  std::vector<Download> downloads_;
  View view_ = View::kHome;
  int focus_ = 0;         // 0 = address bar, 1 = link list (Home view)
  int selected_link_ = 0;
  bool editing_address_ = false;
  OnScreenKeyboard kbd_;
  bool want_exit_ = false;
  uint64_t tick_ = 0;
};

}  // namespace chlome
