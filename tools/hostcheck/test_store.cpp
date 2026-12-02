// Standalone unit test for chlome_store.h: save a few records, reload them
// in a fresh Store instance, and check they survive the round trip
// byte-for-byte. No PS4 headers involved.
#include "../../src/chlome_store.h"
#include <cstdio>
#include <cstdlib>
#include <sys/stat.h>

static int g_failures = 0;
#define CHECK(cond, msg)                                           \
  do {                                                             \
    if (!(cond)) { std::printf("FAIL: %s\n", msg); g_failures++; } \
    else { std::printf("ok:   %s\n", msg); }                       \
  } while (0)

int main() {
  const char* dir = "/tmp/chlome_store_test";
  mkdir(dir, 0777);
  chlome::Store store(dir);

  std::vector<chlome::Bookmark> bm = {{"Example", "http://example.test/"}, {"Weird | Title", "http://x.test/a?b=1"}};
  store.SaveBookmarks(bm);
  std::vector<chlome::Bookmark> bm2;
  chlome::Store store2(dir);  // fresh instance -> must read from disk, not memory
  store2.LoadBookmarks(&bm2);
  CHECK(bm2.size() == 2, "bookmark count round-trips");
  CHECK(bm2.size() == 2 && bm2[0].title == "Example" && bm2[0].url == "http://example.test/", "bookmark 0 round-trips");
  CHECK(bm2.size() == 2 && bm2[1].title == "Weird | Title", "bookmark title with pipe char round-trips");

  std::vector<chlome::HistoryEntry> h = {{"http://a.test/", 42}, {"http://b.test/", 43}};
  store.SaveHistory(h);
  std::vector<chlome::HistoryEntry> h2;
  store2.LoadHistory(&h2);
  CHECK(h2.size() == 2 && h2[0].url == "http://a.test/" && h2[0].at_tick == 42, "history entry round-trips");

  std::vector<chlome::Download> d = {{"http://a.test/f.bin", "f.bin", 1000, 500, chlome::DownloadStatus::kInProgress}};
  store.SaveDownloads(d);
  std::vector<chlome::Download> d2;
  store2.LoadDownloads(&d2);
  CHECK(d2.size() == 1 && d2[0].filename == "f.bin" && d2[0].bytes_done == 500 &&
            d2[0].status == chlome::DownloadStatus::kInProgress,
        "download entry round-trips");

  chlome::Store empty_store("/tmp/chlome_store_test_does_not_exist");
  std::vector<chlome::Bookmark> none;
  bool existed = empty_store.LoadBookmarks(&none);
  CHECK(!existed && none.empty(), "missing file on first run is handled, not an error");

  if (g_failures == 0) { std::printf("\nAll checks passed.\n"); return 0; }
  std::printf("\n%d check(s) FAILED.\n", g_failures);
  return 1;
}
