#pragma once
#include <pqxx/pqxx>
#include <memory>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <string>
#include "Config.hpp"

namespace core {

/**
 * Database - a small thread-safe connection pool.
 *
 * cpp-httplib handles each request on a worker thread, so a naive
 * "one global pqxx::connection" would not be safe to share. This pool
 * hands out connections (RAII-guarded so they're always returned) and
 * blocks briefly if all are checked out.
 */
class Database {
public:
    static Database& instance() {
        static Database db;
        return db;
    }

    void init(const Config& cfg, size_t poolSize = 5) {
        std::lock_guard<std::mutex> lock(mutex_);
        connStr_ = cfg.connectionString();
        for (size_t i = 0; i < poolSize; ++i) {
            pool_.push(std::make_shared<pqxx::connection>(connStr_));
        }
    }

    class ConnectionGuard {
    public:
        ConnectionGuard(Database& db, std::shared_ptr<pqxx::connection> conn)
            : db_(db), conn_(std::move(conn)) {}

        ~ConnectionGuard() {
            if (conn_) db_.release(conn_);
        }

        pqxx::connection& get() { return *conn_; }
        pqxx::connection* operator->() { return conn_.get(); }

        ConnectionGuard(const ConnectionGuard&) = delete;
        ConnectionGuard& operator=(const ConnectionGuard&) = delete;
        ConnectionGuard(ConnectionGuard&&) = default;

    private:
        Database& db_;
        std::shared_ptr<pqxx::connection> conn_;
    };

    ConnectionGuard acquire() {
        std::unique_lock<std::mutex> lock(mutex_);
        cv_.wait(lock, [this] { return !pool_.empty(); });
        auto conn = pool_.front();
        pool_.pop();
        return ConnectionGuard(*this, conn);
    }

private:
    void release(const std::shared_ptr<pqxx::connection>& conn) {
        std::lock_guard<std::mutex> lock(mutex_);
        pool_.push(conn);
        cv_.notify_one();
    }

    std::mutex mutex_;
    std::condition_variable cv_;
    std::queue<std::shared_ptr<pqxx::connection>> pool_;
    std::string connStr_;
};

} // namespace core
