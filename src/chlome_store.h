#pragma once
// Bookmarks / history / downloads persistence.
//
// Deliberately NOT JSON: pulling in a JSON library would mean vendoring a
// third-party dependency, and this project was built in an offline sandbox
// with no network access to fetch and vet one. Instead each list is stored
// as plain lines with a single field separator (ASCII 0x1F, "unit
// separator" — practically never appears in a URL or title). This is a
// real, working, forward-compatible-enough format, just a deliberately
// simple one; swapping in a JSON lib later is a small, isolated change
// confined to Load()/Save() below.
#include <string>
#include <vector>
#include <cstdio>
#include <cstdint>
#include <cstddef>
#include <cstdlib>
#include <utility>

namespace chlome {

constexpr char kFieldSep = '\x1F';

enum class DownloadStatus { kPending, kInProgress, kDone, kFailed, kCancelled };

struct Bookmark {
  std::string title;
  std::string url;
};

struct HistoryEntry {
  std::string url;
  uint64_t at_tick = 0;  // monotonic app-local counter, not wall-clock time
};

struct Download {
  std::string url;
  std::string filename;
  uint64_t bytes_total = 0;
  uint64_t bytes_done = 0;
  DownloadStatus status = DownloadStatus::kPending;
};

inline std::string EscapeField(const std::string& s) {
  std::string out;
  out.reserve(s.size());
  for (char c : s) {
    if (c == kFieldSep || c == '\n' || c == '\r') out += ' ';
    else out += c;
  }
  return out;
}

inline std::vector<std::string> SplitFields(const std::string& line) {
  std::vector<std::string> out;
  std::string cur;
  for (char c : line) {
    if (c == kFieldSep) { out.push_back(cur); cur.clear(); }
    else cur += c;
  }
  out.push_back(cur);
  return out;
}

class Store {
 public:
  explicit Store(std::string data_dir) : dir_(std::move(data_dir)) {}

  // Returns false (and leaves the list empty) if the file doesn't exist yet
  // or can't be read — that's a normal first-run state, not an error to
  // surface to the user.
  bool LoadBookmarks(std::vector<Bookmark>* out) const {
    out->clear();
    FILE* f = std::fopen((dir_ + "/bookmarks.dat").c_str(), "r");
    if (!f) return false;
    char buf[2048];
    while (std::fgets(buf, sizeof(buf), f)) {
      std::string line(buf);
      while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) line.pop_back();
      if (line.empty()) continue;
      auto fields = SplitFields(line);
      if (fields.size() >= 2) out->push_back({fields[0], fields[1]});
    }
    std::fclose(f);
    return true;
  }

  bool SaveBookmarks(const std::vector<Bookmark>& list) const {
    FILE* f = std::fopen((dir_ + "/bookmarks.dat").c_str(), "w");
    if (!f) return false;
    for (auto& b : list) {
      std::fprintf(f, "%s%c%s\n", EscapeField(b.title).c_str(), kFieldSep, EscapeField(b.url).c_str());
    }
    std::fclose(f);
    return true;
  }

  bool LoadHistory(std::vector<HistoryEntry>* out) const {
    out->clear();
    FILE* f = std::fopen((dir_ + "/history.dat").c_str(), "r");
    if (!f) return false;
    char buf[2048];
    while (std::fgets(buf, sizeof(buf), f)) {
      std::string line(buf);
      while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) line.pop_back();
      if (line.empty()) continue;
      auto fields = SplitFields(line);
      if (fields.size() >= 2) out->push_back({fields[0], (uint64_t)std::strtoull(fields[1].c_str(), nullptr, 10)});
    }
    std::fclose(f);
    return true;
  }

  bool SaveHistory(const std::vector<HistoryEntry>& list, size_t cap = 200) const {
    FILE* f = std::fopen((dir_ + "/history.dat").c_str(), "w");
    if (!f) return false;
    size_t start = list.size() > cap ? list.size() - cap : 0;
    for (size_t i = start; i < list.size(); i++) {
      std::fprintf(f, "%s%c%llu\n", EscapeField(list[i].url).c_str(), kFieldSep,
                   (unsigned long long)list[i].at_tick);
    }
    std::fclose(f);
    return true;
  }

  bool LoadDownloads(std::vector<Download>* out) const {
    out->clear();
    FILE* f = std::fopen((dir_ + "/downloads.dat").c_str(), "r");
    if (!f) return false;
    char buf[2048];
    while (std::fgets(buf, sizeof(buf), f)) {
      std::string line(buf);
      while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) line.pop_back();
      if (line.empty()) continue;
      auto fields = SplitFields(line);
      if (fields.size() >= 5) {
        Download d;
        d.url = fields[0];
        d.filename = fields[1];
        d.bytes_total = std::strtoull(fields[2].c_str(), nullptr, 10);
        d.bytes_done = std::strtoull(fields[3].c_str(), nullptr, 10);
        d.status = (DownloadStatus)std::atoi(fields[4].c_str());
        out->push_back(d);
      }
    }
    std::fclose(f);
    return true;
  }

  bool SaveDownloads(const std::vector<Download>& list) const {
    FILE* f = std::fopen((dir_ + "/downloads.dat").c_str(), "w");
    if (!f) return false;
    for (auto& d : list) {
      std::fprintf(f, "%s%c%s%c%llu%c%llu%c%d\n", EscapeField(d.url).c_str(), kFieldSep,
                   EscapeField(d.filename).c_str(), kFieldSep, (unsigned long long)d.bytes_total,
                   kFieldSep, (unsigned long long)d.bytes_done, kFieldSep, (int)d.status);
    }
    std::fclose(f);
    return true;
  }

 private:
  std::string dir_;
};

}  // namespace chlome
