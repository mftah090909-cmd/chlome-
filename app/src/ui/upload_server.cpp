// CHLOME's file page for a PC (upload_server.h). A small HTTP/1.0 server: GET / is the page (the Downloads
// folder's files and an upload box), GET /f/<name> sends a file, PUT /u/<name> writes one (the page's script
// sends each chosen file so, with its size in Content-Length). Names with a slash or ".." are refused.
#include "upload_server.h"

#include "../common/wisp.h"

#include <algorithm>
#include <arpa/inet.h>
#include <cctype>
#include <atomic>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <glib.h>
#include <netinet/in.h>
#include <poll.h>
#include <string>
#include <sys/socket.h>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>
#include <vector>

namespace wisp::upload_server {
namespace {

std::atomic<bool> g_run{false};
std::atomic<bool> g_alive{false};
std::thread g_thread;
std::function<void(const std::string &)> g_notify;
std::string g_address;

// news to the main loop (the UI's toast)
void tell(const std::string &text)
{
    wisp_log("upload server: %s", text.c_str());
    if (!g_notify)
        return;
    auto *copy = new std::string(text);
    g_idle_add([](gpointer data) -> gboolean {
        auto *text = static_cast<std::string *>(data);
        if (g_notify)
            g_notify(*text);
        delete text;
        return G_SOURCE_REMOVE;
    }, copy);
}

// This console's address on the network: the one a UDP socket "connected" outwards gets (nothing is sent)
std::string local_address()
{
    const int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0)
        return {};
    sockaddr_in to{};
    to.sin_family = AF_INET;
    to.sin_port = htons(53);
    to.sin_addr.s_addr = htonl(0x08080808);
    std::string out;
    if (connect(s, reinterpret_cast<sockaddr *>(&to), sizeof to) == 0) {
        sockaddr_in me{};
        socklen_t len = sizeof me;
        if (getsockname(s, reinterpret_cast<sockaddr *>(&me), &len) == 0) {
            char text[INET_ADDRSTRLEN] = {};
            if (inet_ntop(AF_INET, &me.sin_addr, text, sizeof text))
                out = text;
        }
    }
    close(s);
    return out;
}

bool send_all(int fd, const char *data, size_t size)
{
    while (size) {
        const ssize_t n = send(fd, data, size, 0);
        if (n <= 0) {
            if (n < 0 && errno == EINTR)
                continue;
            return false;
        }
        data += n;
        size -= static_cast<size_t>(n);
    }
    return true;
}

bool send_text(int fd, int status, const char *reason, const char *type, const std::string &body)
{
    char head[256];
    snprintf(head, sizeof head, "HTTP/1.0 %d %s\r\nContent-Type: %s\r\nContent-Length: %zu\r\nConnection: close\r\n\r\n", status,
             reason, type, body.size());
    return send_all(fd, head, strlen(head)) && send_all(fd, body.data(), body.size());
}

std::string url_decode(const std::string &text)
{
    std::string out;
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == '%' && i + 2 < text.size() && isxdigit(static_cast<unsigned char>(text[i + 1])) &&
            isxdigit(static_cast<unsigned char>(text[i + 2]))) {
            out += static_cast<char>(strtol(text.substr(i + 1, 2).c_str(), nullptr, 16));
            i += 2;
        } else {
            out += text[i] == '+' ? ' ' : text[i];
        }
    }
    return out;
}

std::string url_encode(const std::string &text)
{
    gchar *escaped = g_uri_escape_string(text.c_str(), nullptr, FALSE);
    std::string out = escaped ? escaped : "";
    g_free(escaped);
    return out;
}

std::string html(const std::string &text)
{
    std::string out;
    for (char c : text)
        out += c == '&' ? "&amp;" : c == '<' ? "&lt;" : c == '>' ? "&gt;" : c == '"' ? "&quot;" : std::string(1, c);
    return out;
}

bool name_ok(const std::string &name)
{
    return !name.empty() && name.size() < 240 && name.find('/') == std::string::npos && name.find('\\') == std::string::npos &&
           name != "." && name != ".." && name.find("..") == std::string::npos && name[0] != '.';
}

std::string size_text(long long size)
{
    char text[32];
    if (size >= (1LL << 30))
        snprintf(text, sizeof text, "%.1f GB", size / 1073741824.0);
    else if (size >= (1LL << 20))
        snprintf(text, sizeof text, "%.1f MB", size / 1048576.0);
    else
        snprintf(text, sizeof text, "%lld KB", (size + 1023) / 1024);
    return text;
}

std::string page()
{
    const std::string folder = wisp_download_folder();
    std::string rows;
    if (DIR *dir = opendir(folder.c_str())) {
        while (dirent *entry = readdir(dir)) {
            const std::string name = entry->d_name;
            if (name[0] == '.')
                continue;
            struct stat st{};
            if (stat((folder + "/" + name).c_str(), &st) != 0 || !S_ISREG(st.st_mode))
                continue;
            rows += "<tr><td><a href=\"/f/" + html(url_encode(name)) + "\">" + html(name) + "</a></td><td>" + size_text(st.st_size) + "</td></tr>";
        }
        closedir(dir);
    }
    if (rows.empty())
        rows = "<tr><td colspan=2 class=dim>No files yet.</td></tr>";
    return R"HTML(<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width">
<title>CHLOME: files</title><style>
body { font: 16px/1.5 system-ui, sans-serif; background: #202124; color: #e8eaed; margin: 0; }
main { max-width: 860px; margin: 0 auto; padding: 24px; }
h1 { font-size: 28px; } a { color: #8ab4f8; } .dim { color: #9aa0a6; }
table { width: 100%; border-collapse: collapse; } td { padding: 8px; border-bottom: 1px solid #3c4043; }
td:last-child { text-align: right; white-space: nowrap; }
.drop { border: 2px dashed #5f6368; border-radius: 14px; padding: 28px; text-align: center; margin: 18px 0; }
.drop.over { border-color: #8ab4f8; } #log { white-space: pre-wrap; color: #9aa0a6; }
</style></head><body><main><h1>CHLOME on your PS4</h1>
<p class="dim">Files sent here go into CHLOME's Downloads folder (<b>)HTML" + html(folder) + R"HTML(</b>).</p>
<div class="drop" id="drop">Drop files here, or <input type="file" id="pick" multiple></div><div id="log"></div>
<h2>In Downloads</h2><table>)HTML" + rows + R"HTML(</table></main><script>
const log = document.getElementById('log');
async function send(files) {
  for (const f of files) {
    log.textContent += 'Sending ' + f.name + ' (' + Math.round(f.size / 1048576) + ' MB)...\n';
    try {
      const r = await fetch('/u/' + encodeURIComponent(f.name), { method: 'PUT', body: f });
      log.textContent += (r.ok ? 'Done: ' : 'Failed: ') + f.name + '\n';
    } catch (e) { log.textContent += 'Failed: ' + f.name + ' (' + e + ')\n'; }
  }
  setTimeout(() => location.reload(), 800);
}
document.getElementById('pick').onchange = e => send(e.target.files);
const drop = document.getElementById('drop');
drop.ondragover = e => { e.preventDefault(); drop.classList.add('over'); };
drop.ondragleave = () => drop.classList.remove('over');
drop.ondrop = e => { e.preventDefault(); drop.classList.remove('over'); send(e.dataTransfer.files); };
</script></body></html>)HTML";
}

void send_file(int fd, const std::string &name)
{
    const std::string path = wisp_download_folder() + "/" + name;
    const int file = open(path.c_str(), O_RDONLY);
    struct stat st{};
    if (!name_ok(name) || file < 0 || fstat(file, &st) != 0 || !S_ISREG(st.st_mode)) {
        if (file >= 0)
            close(file);
        send_text(fd, 404, "Not Found", "text/plain", "No such file in Downloads\n");
        return;
    }
    char head[512];
    snprintf(head, sizeof head,
             "HTTP/1.0 200 OK\r\nContent-Type: application/octet-stream\r\nContent-Length: %lld\r\n"
             "Content-Disposition: attachment; filename*=UTF-8''%s\r\nConnection: close\r\n\r\n",
             static_cast<long long>(st.st_size), url_encode(name).c_str());
    if (send_all(fd, head, strlen(head))) {
        std::vector<char> buf(256 * 1024);
        ssize_t n;
        while (g_run && (n = read(file, buf.data(), buf.size())) > 0)
            if (!send_all(fd, buf.data(), static_cast<size_t>(n)))
                break;
    }
    close(file);
}

// A name not taken in Downloads: "name (2).ext" and so on
std::string free_path(const std::string &folder, const std::string &name)
{
    std::string path = folder + "/" + name;
    struct stat st{};
    const size_t dot = name.rfind('.');
    const std::string stem = dot == std::string::npos || dot == 0 ? name : name.substr(0, dot);
    const std::string ext = dot == std::string::npos || dot == 0 ? std::string() : name.substr(dot);
    for (int n = 2; stat(path.c_str(), &st) == 0 && n < 1000; n++)
        path = folder + "/" + stem + " (" + std::to_string(n) + ")" + ext;
    return path;
}

void receive_file(int fd, const std::string &name, long long length, const std::string &already)
{
    if (!name_ok(name) || length < 0) {
        send_text(fd, 400, "Bad Request", "text/plain", "That name or size can't be taken\n");
        return;
    }
    const std::string folder = wisp_download_folder();
    mkdir(folder.c_str(), 0777);
    const std::string path = free_path(folder, name);
    const std::string part = path + ".part";
    const int file = open(part.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (file < 0) {
        send_text(fd, 500, "Error", "text/plain", std::string("Can't write: ") + strerror(errno) + "\n");
        return;
    }
    long long got = 0;
    bool ok = true;
    if (!already.empty()) {
        const size_t n = std::min<size_t>(already.size(), static_cast<size_t>(length));
        ok = write(file, already.data(), n) == static_cast<ssize_t>(n);
        got = static_cast<long long>(n);
    }
    std::vector<char> buf(256 * 1024);
    while (ok && got < length && g_run) {
        const ssize_t n = recv(fd, buf.data(), static_cast<size_t>(std::min<long long>(buf.size(), length - got)), 0);
        if (n <= 0) {
            if (n < 0 && errno == EINTR)
                continue;
            ok = false;
            break;
        }
        ok = write(file, buf.data(), static_cast<size_t>(n)) == n;
        got += n;
    }
    ok = close(file) == 0 && ok && got == length;
    if (!ok) {
        unlink(part.c_str());
        send_text(fd, 500, "Error", "text/plain", "The file did not arrive whole\n");
        tell("a file from a PC did not arrive whole: " + name);
        return;
    }
    rename(part.c_str(), path.c_str());
    send_text(fd, 200, "OK", "text/plain", "Saved\n");
    const size_t slash = path.rfind('/');
    tell("From a PC into Downloads: " + path.substr(slash + 1) + " (" + size_text(length) + ")");
}

void serve(int fd)
{
    timeval wait{30, 0};
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &wait, sizeof wait);
    std::string head;
    char buf[4096];
    size_t end = std::string::npos;
    while (head.size() < 16384) {
        const ssize_t n = recv(fd, buf, sizeof buf, 0);
        if (n <= 0)
            return;
        head.append(buf, static_cast<size_t>(n));
        if ((end = head.find("\r\n\r\n")) != std::string::npos)
            break;
    }
    if (end == std::string::npos)
        return;
    const std::string rest = head.substr(end + 4);
    head.resize(end);
    const size_t sp1 = head.find(' '), sp2 = sp1 == std::string::npos ? sp1 : head.find(' ', sp1 + 1);
    if (sp2 == std::string::npos)
        return;
    const std::string method = head.substr(0, sp1);
    std::string target = head.substr(sp1 + 1, sp2 - sp1 - 1);
    target = target.substr(0, target.find('?'));
    long long length = -1;
    for (size_t at = head.find("\r\n"); at != std::string::npos; at = head.find("\r\n", at + 2)) {
        const std::string line = head.substr(at + 2, head.find("\r\n", at + 2) - at - 2);
        if (g_ascii_strncasecmp(line.c_str(), "content-length:", 15) == 0)
            length = atoll(line.c_str() + 15);
    }
    if (method == "GET" && (target == "/" || target == "/index.html"))
        send_text(fd, 200, "OK", "text/html; charset=utf-8", page());
    else if (method == "GET" && target.rfind("/f/", 0) == 0)
        send_file(fd, url_decode(target.substr(3)));
    else if ((method == "PUT" || method == "POST") && target.rfind("/u/", 0) == 0)
        receive_file(fd, url_decode(target.substr(3)), length, rest);
    else
        send_text(fd, 404, "Not Found", "text/plain", "Not here\n");
}

void server_main()
{
    const int listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0) {
        tell(std::string("could not start: ") + strerror(errno));
        g_alive = false;
        return;
    }
    const int yes = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
    sockaddr_in at{};
    at.sin_family = AF_INET;
    at.sin_port = htons(PORT);
    at.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(listener, reinterpret_cast<sockaddr *>(&at), sizeof at) != 0 || listen(listener, 4) != 0) {
        tell(std::string("could not listen on port 8090: ") + strerror(errno));
        close(listener);
        g_alive = false;
        return;
    }
    g_address = local_address();
    tell(g_address.empty() ? std::string("on, port 8090") : "on: open http://" + g_address + ":8090 on a PC");
    while (g_run) {
        pollfd p{listener, POLLIN, 0};
        if (poll(&p, 1, 500) <= 0)
            continue;
        const int fd = accept(listener, nullptr, nullptr);
        if (fd < 0)
            continue;
        serve(fd);
        close(fd);
    }
    close(listener);
    g_alive = false;
    wisp_log("upload server: off");
}

} // namespace

void apply(std::function<void(const std::string &)> notify)
{
    g_notify = std::move(notify);
    const bool want = wisp_setting_int("upload_server", 0) != 0;
    if (want && !g_alive) {
        if (g_thread.joinable())
            g_thread.join();
        g_run = true;
        g_alive = true;
        g_thread = std::thread(server_main);
    } else if (!want && g_alive) {
        g_run = false;
        if (g_thread.joinable())
            g_thread.join();
        g_address.clear();
    }
}

bool running() { return g_alive; }

std::string address() { return g_alive && !g_address.empty() ? "http://" + g_address + ":" + std::to_string(PORT) : std::string(); }

} // namespace wisp::upload_server
