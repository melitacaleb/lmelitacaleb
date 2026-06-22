#pragma once
#include <string>
#include <vector>
#include <optional>
#include <pqxx/pqxx>
#include <nlohmann/json.hpp>
#include "../core/Database.hpp"

namespace models {

class Motorist {
public:
    int id = 0;
    std::string fullName;
    std::string licenseNumber;
    std::string phoneNumber;
    std::string email;
    std::string address;
    std::string status = "active";
    std::string dateRegistered;

    // populated only by the listing query (aggregated from motorbikes)
    int bikeCount = 0;
    std::string registrations;
    std::string purposes;

    nlohmann::json toJson() const {
        return {
            {"id", id},
            {"full_name", fullName},
            {"license_number", licenseNumber},
            {"phone_number", phoneNumber},
            {"email", email},
            {"address", address},
            {"status", status},
            {"date_registered", dateRegistered},
            {"bike_count", bikeCount},
            {"registrations", registrations},
            {"purposes", purposes}
        };
    }

    static std::optional<Motorist> findById(int id) {
        auto guard = core::Database::instance().acquire();
        pqxx::work tx(guard.get());
        auto r = tx.exec_params(
            "SELECT id, full_name, license_number, phone_number, email, address, status, "
            "date_registered::text FROM motorists WHERE id = $1 LIMIT 1",
            id
        );
        tx.commit();
        if (r.empty()) return std::nullopt;
        return fromRow(r[0]);
    }

    int insert() const {
        auto guard = core::Database::instance().acquire();
        pqxx::work tx(guard.get());
        auto r = tx.exec_params(
            "INSERT INTO motorists (full_name, license_number, phone_number, email, address) "
            "VALUES ($1, $2, $3, $4, $5) RETURNING id",
            fullName, licenseNumber, phoneNumber, email, address
        );
        tx.commit();
        return r[0]["id"].as<int>();
    }

    bool update() const {
        auto guard = core::Database::instance().acquire();
        pqxx::work tx(guard.get());
        tx.exec_params(
            "UPDATE motorists SET full_name=$1, license_number=$2, phone_number=$3, "
            "email=$4, address=$5, status=$6 WHERE id=$7",
            fullName, licenseNumber, phoneNumber, email, address, status, id
        );
        tx.commit();
        return true;
    }

    static bool remove(int id) {
        auto guard = core::Database::instance().acquire();
        pqxx::work tx(guard.get());
        tx.exec_params("DELETE FROM motorists WHERE id = $1", id);
        tx.commit();
        return true;
    }

    /** Paginated + searchable listing, with aggregated bike info (string_agg). */
    static std::vector<Motorist> list(const std::string& search, int limit, int offset, int& totalOut) {
        auto guard = core::Database::instance().acquire();
        pqxx::work tx(guard.get());

        std::string whereClause;
        if (!search.empty()) {
            whereClause = " WHERE m.full_name ILIKE $1 OR m.license_number ILIKE $1 "
                          "OR m.phone_number ILIKE $1 OR m.email ILIKE $1 ";
        }

        std::string countSql = "SELECT COUNT(DISTINCT m.id) AS cnt FROM motorists m" + whereClause;
        pqxx::result countResult = search.empty()
            ? tx.exec(countSql)
            : tx.exec_params(countSql, "%" + search + "%");
        totalOut = countResult[0]["cnt"].as<int>();

        std::string sql =
            "SELECT m.id, m.full_name, m.license_number, m.phone_number, m.email, m.address, "
            "m.status, m.date_registered::text, COUNT(mb.id) AS bike_count, "
            "string_agg(DISTINCT mb.registration_number, ', ') AS registrations, "
            "string_agg(DISTINCT mb.purpose, ', ') AS purposes "
            "FROM motorists m LEFT JOIN motorbikes mb ON m.id = mb.motorist_id" +
            whereClause +
            " GROUP BY m.id ORDER BY m.full_name LIMIT $" + std::to_string(search.empty() ? 1 : 2) +
            " OFFSET $" + std::to_string(search.empty() ? 2 : 3);

        pqxx::result r = search.empty()
            ? tx.exec_params(sql, limit, offset)
            : tx.exec_params(sql, "%" + search + "%", limit, offset);

        tx.commit();

        std::vector<Motorist> out;
        for (const auto& row : r) {
            Motorist m = fromRow(row);
            m.bikeCount = row["bike_count"].as<int>();
            m.registrations = row["registrations"].is_null() ? "" : row["registrations"].as<std::string>();
            m.purposes = row["purposes"].is_null() ? "" : row["purposes"].as<std::string>();
            out.push_back(m);
        }
        return out;
    }

    static std::vector<Motorist> allForDropdown() {
        auto guard = core::Database::instance().acquire();
        pqxx::work tx(guard.get());
        auto r = tx.exec("SELECT id, full_name, license_number FROM motorists ORDER BY full_name");
        tx.commit();
        std::vector<Motorist> out;
        for (const auto& row : r) {
            Motorist m;
            m.id = row["id"].as<int>();
            m.fullName = row["full_name"].as<std::string>();
            m.licenseNumber = row["license_number"].as<std::string>();
            out.push_back(m);
        }
        return out;
    }

private:
    static Motorist fromRow(const pqxx::row& row) {
        Motorist m;
        m.id = row["id"].as<int>();
        m.fullName = row["full_name"].as<std::string>();
        m.licenseNumber = row["license_number"].as<std::string>();
        m.phoneNumber = row["phone_number"].as<std::string>();
        m.email = row["email"].is_null() ? "" : row["email"].as<std::string>();
        m.address = row["address"].is_null() ? "" : row["address"].as<std::string>();
        m.status = row["status"].as<std::string>();
        m.dateRegistered = row["date_registered"].as<std::string>();
        return m;
    }
};

} // namespace models
