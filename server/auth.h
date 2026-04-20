#pragma once

#include <string>
#include <map>
#include <mutex>

class Auth {
public:
    explicit Auth(const std::string& filepath);

    bool registerUser(const std::string& username, const std::string& password);
    bool verifyUser(const std::string& username, const std::string& password);

private:
    void load();
    void save();
    std::string hashPassword(const std::string& password) const;

    std::string                     m_filepath;
    std::map<std::string, std::string> m_users;
    std::mutex                      m_mutex;
};
