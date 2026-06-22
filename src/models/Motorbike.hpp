#pragma once
#include <string>
#include <vector>
#include <optional>
#include <pqxx/pqxx>
#include <nlohmann/json.hpp>
#include "../core/Database.hpp"

namespace models {

struct HireDetail {
    std::string ownerName;
    std::string ownerPhone;
    std::string ownerEmail;
    std::string ownerAddress;
    double hireRate = 0;
    std::string hireStartDate;
    std::string hireEndDate;
    bool present = false;

    nlohmann::json toJson() const {
        return {
            {"present", present},
            {"owner_name", ownerName},
            {"owner_phone", ownerPhone},
            {"owner_email", ownerEmail},
            {"owner_address", ownerAddress},
            {"hire_rate", hireRate},
            {"hire_start_date", hireStartDate},
            {"hire_end_date", hireEndDate}
        };
    }
};

class Motorbike {
public:
    int id = 0;
    int motoristId = 0;
    std::string registrationNumber;
    std::string brand;
    std::string model;
    std::string color;
    int manufactureYear = 0;
    std::string purpose; // commercial | personal_transport | hire
    std::string status = "active";
    HireDetail hire;

    nlohmann::json toJson() const {
        nlohmann::json j = {
            {"id", id},
            {"motorist_id", motoristId},
            {"registration_number", registrationNumber},
            {"brand", brand},
            {"model", model},
            {"color", color},
            {"manufacture_year", manufactureYear},
            {"purpose", purpose},
            {"status", status},
            {"hire", hire.toJson()}
        };
        return j;
    }

    /** Inserts the motorbike and, if purpose == "hire", the hire_details row too,
     *  in a single transaction (mirrors admin/add_motorbike.php). */
    int insertWithHire() const {
        auto guard = core::Database::instance().acquire();
        pqxx::work tx(guard.get());

        auto r = tx.exec_params(
            "INSERT INTO motorbikes (motorist_id, registration_number, brand, model, color, "
            "manufacture_year, purpose) VALUES ($1, $2, $3, $4, $5, $6, $7) RETURNING id",
            motoristId, registrationNumber, brand, model, color, manufactureYear, purpose
        );
        int newId = r[0]["id"].as<int>();

        if (purpose == "hire") {
            std::optional<std::string> startDate = hire.hireStartDate.empty()
                ? std::optional<std::string>(std::nullopt) : std::optional<std::string>(hire.hireStartDate);
            std::optional<std::string> endDate = hire.hireEndDate.empty()
                ? std::optional<std::string>(std::nullopt) : std::optional<std::string>(hire.hireEndDate);

            tx.exec_params(
                "INSERT INTO hire_details (motorbike_id, owner_name, owner_phone, owner_email, "
                "owner_address, hire_rate, hire_start_date, hire_end_date) "
                "VALUES ($1, $2, $3, $4, $5, $6, $7, $8)",
                newId, hire.ownerName, hire.ownerPhone, hire.ownerEmail, hire.ownerAddress,
                hire.hireRate, startDate, endDate
            );
        }

        tx.commit();
        return newId;
    }

    static std::vector<Motorbike> findByMotorist(int motoristId) {
        auto guard = core::Database::instance().acquire();
        pqxx::work tx(guard.get());
        auto r = tx.exec_params(
            "SELECT mb.id, mb.motorist_id, mb.registration_number, mb.brand, mb.model, mb.color, "
            "mb.manufacture_year, mb.purpose, mb.status, "
            "hd.owner_name, hd.owner_phone, hd.owner_email, hd.owner_address, hd.hire_rate, "
            "hd.hire_start_date::text, hd.hire_end_date::text "
            "FROM motorbikes mb LEFT JOIN hire_details hd ON mb.id = hd.motorbike_id "
            "WHERE mb.motorist_id = $1",
            motoristId
        );
        tx.commit();

        std::vector<Motorbike> out;
        for (const auto& row : r) {
            Motorbike m;
            m.id = row["id"].as<int>();
            m.motoristId = row["motorist_id"].as<int>();
            m.registrationNumber = row["registration_number"].as<std::string>();
            m.brand = row["brand"].as<std::string>();
            m.model = row["model"].as<std::string>();
            m.color = row["color"].is_null() ? "" : row["color"].as<std::string>();
            m.manufactureYear = row["manufacture_year"].is_null() ? 0 : row["manufacture_year"].as<int>();
            m.purpose = row["purpose"].as<std::string>();
            m.status = row["status"].as<std::string>();

            if (!row["owner_name"].is_null()) {
                m.hire.present = true;
                m.hire.ownerName = row["owner_name"].as<std::string>();
                m.hire.ownerPhone = row["owner_phone"].as<std::string>();
                m.hire.ownerEmail = row["owner_email"].is_null() ? "" : row["owner_email"].as<std::string>();
                m.hire.ownerAddress = row["owner_address"].is_null() ? "" : row["owner_address"].as<std::string>();
                m.hire.hireRate = row["hire_rate"].is_null() ? 0 : row["hire_rate"].as<double>();
                m.hire.hireStartDate = row["hire_start_date"].is_null() ? "" : row["hire_start_date"].as<std::string>();
                m.hire.hireEndDate = row["hire_end_date"].is_null() ? "" : row["hire_end_date"].as<std::string>();
            }
            out.push_back(m);
        }
        return out;
    }
};

} // namespace models
