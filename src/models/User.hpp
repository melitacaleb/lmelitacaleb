#pragma once
#include <string>
#include <optional>
#include <pqxx/pqxx>
#include <nlohmann/json.hpp>
#include "../core/Database.hpp"

namespace models {

/** User - the `users` table (admin accounts). */
class User {
public:
    int id = 0;
    std::string fullName;
    std::string email;
    std::string passwordHash;
    std::string role;
    std::string status;
    std::string createdAt;

    nlohmann::json toJson() const {
        return {
            {"id", id},
            {"full_name", fullName},
            {"email", email},
            {"role", role},
            {"status", status},
            {"created_at", createdAt}
        };
    }

    static std::optional<User> findByEmail(const std::string& email) {
        auto guard = core::Database::instance().acquire();
        pqxx::work tx(guard.get());
        auto r = tx.exec_params(
            "SELECT id, full_name, email, password, role, status, created_at::text "
            "FROM users WHERE email = $1 LIMIT 1",
            email
        );
        tx.commit();
        if (r.empty()) return std::nullopt;
        return fromRow(r[0]);
    }

    static std::optional<User> findById(int id) {
        auto guard = core::Database::instance().acquire();
        pqxx::work tx(guard.get());
        auto r = tx.exec_params(
            "SELECT id, full_name, email, password, role, status, created_at::text "
            "FROM users WHERE id = $1 LIMIT 1",
            id
        );
        tx.commit();
        if (r.empty()) return std::nullopt;
        return fromRow(r[0]);
    }

    /** Inserts (or upserts) an admin user - used by the --create-admin CLI flag. */
    static void createOrUpdateAdmin(const std::string& email, const std::string& fullName,
                                     const std::string& passwordHash) {
        auto guard = core::Database::instance().acquire();
        pqxx::work tx(guard.get());
        tx.exec_params(
            "INSERT INTO users (full_name, email, password, role, status) "
            "VALUES ($1, $2, $3, 'admin', 'active') "
            "ON CONFLICT (email) DO UPDATE SET password = EXCLUDED.password, full_name = EXCLUDED.full_name",
            fullName, email, passwordHash
        );
        tx.commit();
    }

private:
    static User fromRow(const pqxx::row& row) {
        User u;
        u.id = row["id"].as<int>();
        u.fullName = row["full_name"].as<std::string>();
        u.email = row["email"].as<std::string>();
        u.passwordHash = row["password"].as<std::string>();
        u.role = row["role"].as<std::string>();
        u.status = row["status"].as<std::string>();
        u.createdAt = row["created_at"].as<std::string>();
        return u;
    }
};

} // namespace models
