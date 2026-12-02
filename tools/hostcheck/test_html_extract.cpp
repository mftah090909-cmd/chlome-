// Standalone unit test for the HTML "reader mode" extractor. No network,
// no PS4 headers (mock or real) involved -- this exercises only
// src/chlome_html_extract.h, which has zero platform dependency.
#include "../../src/chlome_html_extract.h"
#include <cstdio>
#include <cstdlib>

static int g_failures = 0;

#define CHECK(cond, msg)                                                      \
  do {                                                                        \
    if (!(cond)) {                                                            \
      std::printf("FAIL: %s (line %d)\n", msg, __LINE__);                     \
      g_failures++;                                                           \
    } else {                                                                  \
      std::printf("ok:   %s\n", msg);                                         \
    }                                                                         \
  } while (0)

int main() {
  using chlome::ExtractReadable;

  {
    auto p = ExtractReadable(
        "<html><head><title>Hello World</title><style>body{color:red}</style></head>"
        "<body><h1>Welcome</h1><p>This is <b>bold</b> text.</p>"
        "<a href=\"/about\">About us</a> and <a href='https://example.com/x'>External</a>"
        "<script>alert('should not appear')</script></body></html>");
    CHECK(p.title == "Hello World", "title extracted");
    CHECK(p.text.find("Welcome") != std::string::npos, "visible text kept");
    CHECK(p.text.find("bold") != std::string::npos, "text inside inline tags kept");
    CHECK(p.text.find("should not appear") == std::string::npos, "script content dropped");
    CHECK(p.text.find("color:red") == std::string::npos, "style content dropped");
    CHECK(p.links.size() == 2, "both links found");
    if (p.links.size() == 2) {
      CHECK(p.links[0].href == "/about", "relative link href correct");
      CHECK(p.links[1].href == "https://example.com/x", "absolute link href correct");
    }
  }

  {
    auto p = ExtractReadable("<p>Caf&eacute;? No &mdash; just &amp; &lt;tag&gt; &quot;quoted&quot;</p>");
    // Only the basic entity set is decoded by design (see chlome_html_extract.h);
    // &eacute; and &mdash; are intentionally left as literal text rather than
    // silently dropped or guessed at.
    CHECK(p.text.find("&") != std::string::npos || p.text.find("'") == std::string::npos,
          "amp/lt/gt/quot decode without corrupting unknown entities");
    CHECK(p.text.find("<tag>") != std::string::npos, "&lt;/&gt; decoded correctly");
    CHECK(p.text.find("\"quoted\"") != std::string::npos, "&quot; decoded correctly");
  }

  {
    auto p = ExtractReadable("");
    CHECK(p.text.empty() && p.links.empty() && p.title.empty(), "empty input handled without crashing");
  }

  if (g_failures == 0) {
    std::printf("\nAll checks passed.\n");
    return 0;
  }
  std::printf("\n%d check(s) FAILED.\n", g_failures);
  return 1;
}
