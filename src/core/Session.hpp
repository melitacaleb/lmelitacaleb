#pragma once
#include <string>
#include <unordered_map>
#include <mutex>
#include <random>
#include <chrono>
#include <nlohmann/json.hpp>

namespace core {

/**
 * SessionManager - a process-wide, in-memory session store keyed by a
 * random session id stored in a cookie ("MSESSID"). Each session's data is
 * a free-form JSON object, used the same way the PHP code used $_SESSION
 * (e.g. session["user_id"], session["flash"]["motorist_action"]).
 *
 * NOTE: this only works correctly with a single server instance/process.
 * If you ever scale this to multiple Render instances, move session storage
 * to Postgres or Redis instead - documented in DEPLOY.md.
 */
class SessionManager {
public:
    static SessionManager& instance() {
        static SessionManager mgr;
        return mgr;
    }

    static constexpr const char* kCookieName = "MSESSID";

    std::string create() {
        std::string id = generateId();
        std::lock_guard<std::mutex> lock(mutex_);
        sessions_[id] = nlohmann::json::object();
        return id;
    }

    bool exists(const std::string& id) {
        std::lock_guard<std::mutex> lock(mutex_);
        return sessions_.find(id) != sessions_.end();
    }

    nlohmann::json& data(const std::string& id) {
        std::lock_guard<std::mutex> lock(mutex_);
        return sessions_[id];
    }

    void destroy(const std::string& id) {
        std::lock_guard<std::mutex> lock(mutex_);
        sessions_.erase(id);
    }

private:
    std::string generateId() {
        static std::mt19937_64 rng(std::chrono::steady_clock::now().time_since_epoch().count());
        static const char chars[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
        std::string id;
        for (int i = 0; i < 40; ++i) {
            id += chars[rng() % (sizeof(chars) - 1)];
        }
        return id;
    }

    std::mutex mutex_;
    std::unordered_map<std::string, nlohmann::json> sessions_;
};

/**
 * Session - convenience wrapper bound to one request's cookie, so
 * controllers can write `session.get("user_id")` / `session.set(...)`
 * without juggling the manager + id every time.
 */
class Session {
public:
    Session(std::string id, bool isNew) : id_(std::move(id)), isNew_(isNew) {}

    const std::string& id() const { return id_; }
    bool isNew() const { return isNew_; }

    nlohmann::json& raw() { return SessionManager::instance().data(id_); }

    template <typename T>
    T get(const std::string& key, T fallback) const {
        auto& d = SessionManager::instance().data(id_);
        if (d.contains(key)) return d[key].get<T>();
        return fallback;
    }

    bool has(const std::string& key) const {
        return SessionManager::instance().data(id_).contains(key);
    }

    template <typename T>
    void set(const std::string& key, T value) {
        SessionManager::instance().data(id_)[key] = value;
    }

    void unset(const std::string& key) {
        SessionManager::instance().data(id_).erase(key);
    }

    void destroy() {
        SessionManager::instance().destroy(id_);
    }

private:
    std::string id_;
    bool isNew_;
};

} // namespace core
