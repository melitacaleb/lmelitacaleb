#pragma once
#include <httplib.h>
#include <string>
#include <unordered_map>
#include "Session.hpp"

namespace core {

class Http {
public:
    static std::unordered_map<std::string, std::string> parseCookies(const httplib::Request& req) {
        std::unordered_map<std::string, std::string> cookies;
        auto it = req.headers.find("Cookie");
        if (it == req.headers.end()) return cookies;

        std::string header = it->second;
        size_t pos = 0;
        while (pos < header.size()) {
            size_t semi = header.find(';', pos);
            std::string pair = header.substr(pos, semi == std::string::npos ? std::string::npos : semi - pos);
            size_t eq = pair.find('=');
            if (eq != std::string::npos) {
                std::string key = trim(pair.substr(0, eq));
                std::string val = trim(pair.substr(eq + 1));
                cookies[key] = val;
            }
            if (semi == std::string::npos) break;
            pos = semi + 1;
        }
        return cookies;
    }

    /** Loads the session for this request, creating a new one if needed.
     *  The (possibly new) cookie is attached to res so the browser stores it. */
    static Session loadSession(const httplib::Request& req, httplib::Response& res) {
        auto cookies = parseCookies(req);
        auto it = cookies.find(SessionManager::kCookieName);

        if (it != cookies.end() && SessionManager::instance().exists(it->second)) {
            return Session(it->second, false);
        }

        std::string newId = SessionManager::instance().create();
        std::string cookie = std::string(SessionManager::kCookieName) + "=" + newId +
                              "; Path=/; HttpOnly; SameSite=Lax";
        res.set_header("Set-Cookie", cookie);
        return Session(newId, true);
    }

    static void redirect(httplib::Response& res, const std::string& location) {
        res.status = 302;
        res.set_header("Location", location);
    }

    static std::string trim(const std::string& s) {
        size_t start = s.find_first_not_of(" \t\r\n");
        size_t end = s.find_last_not_of(" \t\r\n");
        if (start == std::string::npos) return "";
        return s.substr(start, end - start + 1);
    }
};

} // namespace core
