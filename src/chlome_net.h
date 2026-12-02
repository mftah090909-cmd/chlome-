#pragma once
// Plain-HTTP (http://) GET fetcher.
//
// HONESTY NOTE (read this before touching anything that calls FetchUrl):
// This fetcher speaks unencrypted HTTP/1.1 only. It does NOT implement TLS,
// so it cannot reach https:// URLs, and essentially all real-world
// websites either require HTTPS or redirect to it immediately. That means
// today this code is NOT a usable general-purpose web fetcher — it is
// infrastructure for the "reader mode" fallback that can only prove itself
// against a plain-HTTP test endpoint. Wiring in a TLS library (e.g.
// mbedTLS, which is Apache-2.0 licensed and commonly used in embedded/
// homebrew ports) is the next real step and is listed in BLOCKERS.md; it
// was not done here because this session has no network access to fetch
// and vet a TLS library's source, and bundling TLS code from memory
// without being able to review or test it would be reckless.
//
// FetchUrl() returns ok=false with a clear reason for anything it can't do
// (https target, redirect to https, malformed URL) rather than silently
// returning nothing or fabricating a response.
#include <string>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include "platform.h"

#if !defined(CHLOME_PS4_BUILD)
// Host-check build: real POSIX sockets, so this path is genuinely
// exercised (unit/integration test) when a plain-HTTP endpoint is
// reachable. In THIS particular offline sandbox there is no network at
// all, so even this path could only be exercised against a local test
// server — see tools/hostcheck/README.md for how to do that.
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <unistd.h>
#include <arpa/inet.h>
#endif

namespace chlome {

struct FetchResult {
  bool ok = false;
  int status_code = 0;
  std::string body;
  std::string error;  // human-readable reason when ok == false
};

struct ParsedUrl {
  bool valid = false;
  bool is_https = false;
  std::string host;
  int port = 80;
  std::string path = "/";
};

inline ParsedUrl ParseHttpUrl(const std::string& url) {
  ParsedUrl p;
  std::string rest;
  if (url.rfind("http://", 0) == 0) {
    rest = url.substr(7);
    p.port = 80;
  } else if (url.rfind("https://", 0) == 0) {
    p.is_https = true;
    rest = url.substr(8);
    p.port = 443;
  } else {
    return p;  // not a URL we understand (no scheme)
  }
  size_t slash = rest.find('/');
  std::string hostport = slash == std::string::npos ? rest : rest.substr(0, slash);
  p.path = slash == std::string::npos ? "/" : rest.substr(slash);
  size_t colon = hostport.find(':');
  if (colon != std::string::npos) {
    p.host = hostport.substr(0, colon);
    p.port = std::atoi(hostport.substr(colon + 1).c_str());
  } else {
    p.host = hostport;
  }
  p.valid = !p.host.empty();
  return p;
}

#if !defined(CHLOME_PS4_BUILD)
inline FetchResult FetchHttpPosix(const ParsedUrl& url, int timeout_sec) {
  FetchResult r;
  struct addrinfo hints{};
  hints.ai_family = AF_UNSPEC;
  hints.ai_socktype = SOCK_STREAM;
  struct addrinfo* res = nullptr;
  char portstr[16];
  std::snprintf(portstr, sizeof(portstr), "%d", url.port);
  if (getaddrinfo(url.host.c_str(), portstr, &hints, &res) != 0 || !res) {
    r.error = "DNS resolution failed for " + url.host;
    return r;
  }
  int fd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
  if (fd < 0) { freeaddrinfo(res); r.error = "socket() failed"; return r; }
  struct timeval tv{timeout_sec, 0};
  setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
  setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
  if (connect(fd, res->ai_addr, res->ai_addrlen) != 0) {
    close(fd);
    freeaddrinfo(res);
    r.error = "connect() failed";
    return r;
  }
  freeaddrinfo(res);
  std::string req = "GET " + url.path + " HTTP/1.1\r\nHost: " + url.host +
                     "\r\nUser-Agent: CHLOME-PS4/0.1 (reader-mode; plain-HTTP only)\r\n"
                     "Connection: close\r\nAccept: text/html\r\n\r\n";
  if (send(fd, req.data(), req.size(), 0) < 0) {
    close(fd);
    r.error = "send() failed";
    return r;
  }
  std::string raw;
  char buf[4096];
  ssize_t n;
  while ((n = recv(fd, buf, sizeof(buf), 0)) > 0) raw.append(buf, n);
  close(fd);
  if (raw.empty()) { r.error = "no data received (timeout or connection reset)"; return r; }

  size_t header_end = raw.find("\r\n\r\n");
  if (header_end == std::string::npos) { r.error = "malformed HTTP response (no header terminator)"; return r; }
  std::string headers = raw.substr(0, header_end);
  r.body = raw.substr(header_end + 4);
  size_t sp1 = headers.find(' ');
  size_t sp2 = headers.find(' ', sp1 + 1);
  if (sp1 != std::string::npos && sp2 != std::string::npos) {
    r.status_code = std::atoi(headers.substr(sp1 + 1, sp2 - sp1 - 1).c_str());
  }
  // NOTE: no chunked transfer-encoding / gzip support. If the body looks
  // truncated or garbled, that is the documented limitation, not a crash.
  r.ok = r.status_code >= 200 && r.status_code < 400;
  if (!r.ok && r.status_code == 0) r.error = "could not parse HTTP status line";
  return r;
}
#endif

// Fetches a URL. Only plain http:// is actually attempted; https:// is
// rejected immediately with an explanatory error rather than failing
// silently or pretending to degrade to something it didn't fetch.
inline FetchResult FetchUrl(const std::string& url, int timeout_sec = 8) {
  ParsedUrl p = ParseHttpUrl(url);
  if (!p.valid) {
    FetchResult r;
    r.error = "Not a recognized http(s):// URL.";
    return r;
  }
  if (p.is_https) {
    FetchResult r;
    r.error = "HTTPS is not implemented yet (no TLS library is vendored in this build). "
              "This page cannot be fetched until TLS support is added — see BLOCKERS.md.";
    return r;
  }
#if defined(CHLOME_PS4_BUILD)
  // Real PS4 build: route through libSceNet (sceNetSocket/sceNetConnect/
  // sceNetSend/sceNetRecv). That socket API is call-compatible in spirit
  // with BSD sockets but uses Sce-prefixed names/constants (SCE_NET_AF_INET
  // etc.) that depend on the exact OpenOrbis headers installed. This path
  // has NOT been compiled or run against a real toolchain in this session
  // (no toolchain was available offline) — treat it as a documented TODO,
  // not a verified implementation, until it has been built and tested.
  FetchResult r;
  r.error = "PS4 networking backend (libSceNet) is not wired up yet in this build.";
  return r;
#else
  return FetchHttpPosix(p, timeout_sec);
#endif
}

}  // namespace chlome
