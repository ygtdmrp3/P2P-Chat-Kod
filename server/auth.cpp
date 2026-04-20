#include "auth.h"

#include <fstream>
#include <sstream>

Auth::Auth(const std::string& filepath) : m_filepath(filepath) {
    load();
}

std::string Auth::hashPassword(const std::string& pw) const {
    // djb2 variant with secondary mixing pass
    unsigned long h1 = 5381;
    for (unsigned char c : pw)
        h1 = ((h1 << 5) + h1) ^ c;

    unsigned long h2 = 0x27d4eb2dUL;
    for (unsigned char c : pw)
        h2 = (h2 ^ (unsigned long)c) * 0x01000193UL;

    std::ostringstream oss;
    oss << std::hex << h1 << h2;
    return oss.str();
}

bool Auth::registerUser(const std::string& username, const std::string& password) {
    std::lock_guard<std::mutex> lk(m_mutex);
    if (m_users.count(username))
        return false;
    m_users[username] = hashPassword(password);
    save();
    return true;
}

bool Auth::verifyUser(const std::string& username, const std::string& password) {
    std::lock_guard<std::mutex> lk(m_mutex);
    auto it = m_users.find(username);
    if (it == m_users.end())
        return false;
    return it->second == hashPassword(password);
}

void Auth::load() {
    std::ifstream f(m_filepath);
    if (!f.is_open()) return;

    std::string line;
    while (std::getline(f, line)) {
        auto sep = line.find(':');
        if (sep == std::string::npos) continue;
        m_users[line.substr(0, sep)] = line.substr(sep + 1);
    }
}

void Auth::save() {
    std::ofstream f(m_filepath);
    for (const auto& p : m_users)
        f << p.first << ':' << p.second << '\n';
}
