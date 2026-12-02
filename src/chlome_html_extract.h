#pragma once
// Minimal "reader mode" HTML -> (text, links) extraction.
//
// This is the staged fallback the handoff doc asked for when no real
// rendering engine is integrated: it does not lay out CSS, run JavaScript,
// load images, or render fonts/graphics — it strips tags and pulls out
// <a href> targets so the native UI can show plain readable text plus a
// numbered, navigable link list. That is a real, limited capability, not a
// simulation: given actual HTML bytes, it produces actual extracted text.
//
// Deliberately has zero network dependency so it can be unit-tested on any
// host without internet access (see tools/hostcheck/test_html_extract.cpp).
#include <string>
#include <vector>
#include <cctype>

namespace chlome {

struct ExtractedLink {
  std::string href;
  std::string label;
};

struct ExtractedPage {
  std::string title;
  std::string text;
  std::vector<ExtractedLink> links;
};

namespace detail {
inline std::string ToLower(std::string s) {
  for (auto& c : s) c = (char)std::tolower((unsigned char)c);
  return s;
}

inline std::string DecodeBasicEntities(const std::string& in) {
  std::string out;
  out.reserve(in.size());
  for (size_t i = 0; i < in.size(); i++) {
    if (in[i] == '&') {
      auto rest = in.substr(i, 8);
      if (rest.rfind("&amp;", 0) == 0) { out += '&'; i += 4; continue; }
      if (rest.rfind("&lt;", 0) == 0) { out += '<'; i += 3; continue; }
      if (rest.rfind("&gt;", 0) == 0) { out += '>'; i += 3; continue; }
      if (rest.rfind("&quot;", 0) == 0) { out += '"'; i += 5; continue; }
      if (rest.rfind("&#39;", 0) == 0 || rest.rfind("&apos;", 0) == 0) { out += '\''; i += (rest[2] == '3' ? 4 : 5); continue; }
      if (rest.rfind("&nbsp;", 0) == 0) { out += ' '; i += 5; continue; }
    }
    out += in[i];
  }
  return out;
}
}  // namespace detail

// Extracts a best-effort title, visible text (scripts/styles dropped), and
// the list of <a href="...">label</a> links from raw HTML bytes.
inline ExtractedPage ExtractReadable(const std::string& html) {
  ExtractedPage page;
  std::string lower = detail::ToLower(html);

  // Title
  size_t ts = lower.find("<title");
  if (ts != std::string::npos) {
    size_t gt = lower.find('>', ts);
    size_t te = lower.find("</title>", gt);
    if (gt != std::string::npos && te != std::string::npos) {
      page.title = detail::DecodeBasicEntities(html.substr(gt + 1, te - gt - 1));
    }
  }

  std::string text;
  bool in_tag = false;
  bool skip_content = false;  // inside <script> or <style>
  std::string tag_buf;
  size_t i = 0;
  while (i < html.size()) {
    char c = html[i];
    if (!in_tag && c == '<') {
      in_tag = true;
      tag_buf.clear();
      i++;
      continue;
    }
    if (in_tag) {
      if (c == '>') {
        in_tag = false;
        std::string tl = detail::ToLower(tag_buf);
        // Link extraction, independent of text skipping state.
        if (tl.rfind("a ", 0) == 0 || tl == "a") {
          size_t hp = tl.find("href=");
          if (hp != std::string::npos) {
            size_t vs = hp + 5;
            char quote = (vs < tag_buf.size() && (tag_buf[vs] == '"' || tag_buf[vs] == '\'')) ? tag_buf[vs] : '\0';
            std::string href;
            if (quote) {
              size_t ve = tag_buf.find(quote, vs + 1);
              if (ve != std::string::npos) href = tag_buf.substr(vs + 1, ve - vs - 1);
            } else {
              size_t ve = tag_buf.find_first_of(" \t>", vs);
              href = tag_buf.substr(vs, ve == std::string::npos ? std::string::npos : ve - vs);
            }
            if (!href.empty()) {
              // Label is filled in lazily: remember position, patch later.
              page.links.push_back({href, ""});
            }
          }
        }
        if (tl == "script" || tl.rfind("script ", 0) == 0) skip_content = true;
        else if (tl == "/script") skip_content = false;
        else if (tl == "style" || tl.rfind("style ", 0) == 0) skip_content = true;
        else if (tl == "/style") skip_content = false;
        else if (tl == "br" || tl == "br/" || tl == "br /" || tl == "p" || tl == "/p" ||
                 tl == "div" || tl == "/div" || tl == "li" || tl == "/li" || tl == "/h1" ||
                 tl == "/h2" || tl == "/h3") {
          text += '\n';
        }
        i++;
        continue;
      }
      tag_buf += c;
      i++;
      continue;
    }
    if (!skip_content) text += c;
    i++;
  }

  // Collapse whitespace/blank lines and decode entities.
  std::string decoded = detail::DecodeBasicEntities(text);
  std::string collapsed;
  bool last_space = false;
  bool last_nl = false;
  for (char c : decoded) {
    if (c == '\n') {
      if (!last_nl) collapsed += '\n';
      last_nl = true;
      last_space = true;
      continue;
    }
    if (std::isspace((unsigned char)c)) {
      if (!last_space) collapsed += ' ';
      last_space = true;
      continue;
    }
    collapsed += c;
    last_space = false;
    last_nl = false;
  }
  page.text = collapsed;

  // Best-effort link labels: reuse the href as the label since matching
  // anchor inner text correctly needs a real DOM/stack, which is out of
  // scope for this staged, tag-stripping extractor.
  for (auto& l : page.links) {
    l.label = l.href.size() > 60 ? (l.href.substr(0, 57) + "...") : l.href;
  }
  return page;
}

}  // namespace chlome
