// CHLOME's file page for a PC (v1.01, ui/upload_server.cpp): with Settings > Downloads > "Files from a PC" on,
// http://<this PS4>:8090 in a computer's browser lists the Downloads folder (each file to download) and sends files
// into it (several at once, any size). One connection at a time, on a thread of its own; nothing outside the
// Downloads folder is reachable through it.
#pragma once

#include <functional>
#include <string>

namespace wisp::upload_server {

constexpr int PORT = 8090;

// Starts or stops it as the setting says (upload_server); news ("a file came") goes to notify on the main loop
void apply(std::function<void(const std::string &)> notify);
bool running();
// "http://192.168.0.20:8090" (empty while it is off or the address is unknown)
std::string address();

} // namespace wisp::upload_server
