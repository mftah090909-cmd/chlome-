// CHLOME's saved logins (logins.h).
#include "logins.h"

#include "../common/wisp.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <glib.h>
#include <random>

namespace wisp::logins {
namespace {

constexpr const char *LOGINS_FILE = WISP_DATA "/logins.tsv";
constexpr const char *KEY_FILE = WISP_DATA "/logins.key";
constexpr const char *NEVER_FILE = WISP_DATA "/logins-never.txt";

std::vector<Login> g_logins;   // oldest first
std::vector<std::string> g_never;
bool g_loaded = false;
std::string g_key;

// This console's scrambling key: 32 bytes made at the first save
const std::string &key()
{
    if (!g_key.empty())
        return g_key;
    if (FILE *f = fopen(KEY_FILE, "rb")) {
        char buf[32];
        if (fread(buf, 1, sizeof buf, f) == sizeof buf)
            g_key.assign(buf, sizeof buf);
        fclose(f);
    }
    if (g_key.size() != 32) {
        std::random_device random;
        g_key.clear();
        for (int i = 0; i < 32; i++)
            g_key += static_cast<char>(random() & 0xff);
        if (FILE *f = fopen(KEY_FILE, "wb")) {
            fwrite(g_key.data(), 1, g_key.size(), f);
            fclose(f);
        }
    }
    return g_key;
}

std::string scramble(const std::string &text)
{
    const std::string &k = key();
    std::string mixed = text;
    for (size_t i = 0; i < mixed.size(); i++)
        mixed[i] = static_cast<char>(mixed[i] ^ k[i % k.size()] ^ static_cast<char>(i * 31));
    gchar *encoded = g_base64_encode(reinterpret_cast<const guchar *>(mixed.data()), mixed.size());
    std::string out = encoded ? encoded : "";
    g_free(encoded);
    return out;
}

std::string unscramble(const std::string &text)
{
    gsize size = 0;
    guchar *decoded = g_base64_decode(text.c_str(), &size);
    std::string mixed(reinterpret_cast<const char *>(decoded), size);
    g_free(decoded);
    const std::string &k = key();
    for (size_t i = 0; i < mixed.size(); i++)
        mixed[i] = static_cast<char>(mixed[i] ^ k[i % k.size()] ^ static_cast<char>(i * 31));
    return mixed;
}

void load()
{
    if (g_loaded)
        return;
    g_loaded = true;
    if (FILE *f = fopen(LOGINS_FILE, "r")) {
        char line[8192];
        while (fgets(line, sizeof line, f)) {
            line[strcspn(line, "\r\n")] = 0;
            char *fields[4] = {line, nullptr, nullptr, nullptr};
            for (int i = 1; i < 4; i++) {
                char *tab = fields[i - 1] ? strchr(fields[i - 1], '\t') : nullptr;
                if (!tab)
                    break;
                *tab = 0;
                fields[i] = tab + 1;
            }
            if (!fields[2])
                continue;
            g_logins.push_back({fields[0], unscramble(fields[1]), unscramble(fields[2]), fields[3] ? atoll(fields[3]) : 0});
        }
        fclose(f);
    }
    if (FILE *f = fopen(NEVER_FILE, "r")) {
        char line[2048];
        while (fgets(line, sizeof line, f)) {
            line[strcspn(line, "\r\n")] = 0;
            if (line[0])
                g_never.push_back(line);
        }
        fclose(f);
    }
}

void store()
{
    const std::string temp = std::string(LOGINS_FILE) + ".new";
    if (FILE *f = fopen(temp.c_str(), "w")) {
        for (const Login &l : g_logins)
            fprintf(f, "%s\t%s\t%s\t%lld\n", l.origin.c_str(), scramble(l.user).c_str(), scramble(l.password).c_str(), l.when);
        fclose(f);
        rename(temp.c_str(), LOGINS_FILE);
    }
    if (FILE *f = fopen(NEVER_FILE, "w")) {
        for (const std::string &origin : g_never)
            fprintf(f, "%s\n", origin.c_str());
        fclose(f);
    }
}

} // namespace

std::vector<Login> for_origin(const std::string &origin)
{
    load();
    std::vector<Login> out;
    for (auto it = g_logins.rbegin(); it != g_logins.rend(); ++it)
        if (it->origin == origin)
            out.push_back(*it);
    return out;
}

std::vector<Login> all()
{
    load();
    return std::vector<Login>(g_logins.rbegin(), g_logins.rend());
}

bool known(const std::string &origin, const std::string &user, const std::string &password)
{
    load();
    for (const Login &l : g_logins)
        if (l.origin == origin && l.user == user && l.password == password)
            return true;
    return false;
}

void save(const std::string &origin, const std::string &user, const std::string &password)
{
    load();
    g_logins.erase(std::remove_if(g_logins.begin(), g_logins.end(),
                                  [&](const Login &l) { return l.origin == origin && l.user == user; }),
                   g_logins.end());
    g_logins.push_back({origin, user, password, static_cast<long long>(time(nullptr))});
    store();
    wisp_log("logins: kept one for %s", origin.c_str());
}

void remove(const std::string &origin, const std::string &user)
{
    load();
    g_logins.erase(std::remove_if(g_logins.begin(), g_logins.end(),
                                  [&](const Login &l) { return l.origin == origin && l.user == user; }),
                   g_logins.end());
    store();
}

bool never(const std::string &origin)
{
    load();
    return std::find(g_never.begin(), g_never.end(), origin) != g_never.end();
}

void set_never(const std::string &origin, bool on)
{
    load();
    g_never.erase(std::remove(g_never.begin(), g_never.end(), origin), g_never.end());
    if (on)
        g_never.push_back(origin);
    store();
}

std::vector<std::string> never_list()
{
    load();
    return g_never;
}

} // namespace wisp::logins
