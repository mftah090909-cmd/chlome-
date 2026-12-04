// CHLOME's saved logins (v1.01, ui/logins.cpp): a site's user name and password, offered to be saved when
// a form with a password is sent and filled in when the site's page has a password field again.
// /data/CHLOME/logins.tsv holds them (origin, user, password, when), the user and password scrambled with a key
// of this console's own (/data/CHLOME/logins.key): out of plain sight, not safe from someone who has the console's
// files. Sites the user said "never" to: /data/CHLOME/logins-never.txt.
#pragma once

#include <string>
#include <vector>

namespace wisp::logins {

struct Login {
    std::string origin, user, password;
    long long when = 0;
};

// The logins kept for an origin ("https://example.com"), the newest first
std::vector<Login> for_origin(const std::string &origin);
// Every one kept, the newest first
std::vector<Login> all();
// Whether exactly this one is kept already
bool known(const std::string &origin, const std::string &user, const std::string &password);
// Keeps it (a user kept before for the origin gets the new password)
void save(const std::string &origin, const std::string &user, const std::string &password);
void remove(const std::string &origin, const std::string &user);
// The sites never to offer saving for
bool never(const std::string &origin);
void set_never(const std::string &origin, bool on);
std::vector<std::string> never_list();

} // namespace wisp::logins
