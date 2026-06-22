#pragma once
#include <httplib.h>
#include <pqxx/pqxx>
#include "../core/AppContext.hpp"
#include "../core/Http.hpp"
#include "../core/Database.hpp"
#include "AuthController.hpp"

namespace controllers {

class DashboardController {
public:
    explicit DashboardController(core::AppContext ctx) : ctx_(ctx) {}

    void index(const httplib::Request& req, httplib::Response& res, core::Session& session) {
        if (!AuthController::isAdminLoggedIn(session)) {
            core::Http::redirect(res, "/admin/login.php");
            return;
        }

        auto guard = core::Database::instance().acquire();
        pqxx::work tx(guard.get());

        int totalMotorists = tx.exec("SELECT COUNT(*) FROM motorists")[0][0].as<int>();
        int totalBikes = tx.exec("SELECT COUNT(*) FROM motorbikes")[0][0].as<int>();
        int commercial = tx.exec("SELECT COUNT(*) FROM motorbikes WHERE purpose='commercial'")[0][0].as<int>();
        int hireCount = tx.exec("SELECT COUNT(*) FROM motorbikes WHERE purpose='hire'")[0][0].as<int>();
        int personal = tx.exec("SELECT COUNT(*) FROM motorbikes WHERE purpose='personal_transport'")[0][0].as<int>();

        nlohmann::json searchResults = nlohmann::json::array();
        std::string searchTerm;
        bool didSearch = req.has_param("search");

        if (didSearch) {
            searchTerm = req.get_param_value("search");
            if (!searchTerm.empty()) {
                auto r = tx.exec_params(
                    "SELECT m.id, m.full_name, m.license_number, m.phone_number, "
                    "mb.registration_number, mb.brand, mb.model, mb.purpose, "
                    "hd.owner_name, hd.owner_phone "
                    "FROM motorists m "
                    "LEFT JOIN motorbikes mb ON m.id = mb.motorist_id "
                    "LEFT JOIN hire_details hd ON mb.id = hd.motorbike_id "
                    "WHERE m.full_name ILIKE $1 OR m.license_number ILIKE $1 "
                    "OR mb.registration_number ILIKE $1 OR mb.brand ILIKE $1",
                    "%" + searchTerm + "%"
                );
                for (const auto& row : r) {
                    searchResults.push_back({
                        {"id", row["id"].as<int>()},
                        {"full_name", row["full_name"].as<std::string>()},
                        {"license_number", row["license_number"].as<std::string>()},
                        {"phone_number", row["phone_number"].as<std::string>()},
                        {"registration_number", row["registration_number"].is_null() ? "" : row["registration_number"].as<std::string>()},
                        {"brand", row["brand"].is_null() ? "" : row["brand"].as<std::string>()},
                        {"model", row["model"].is_null() ? "" : row["model"].as<std::string>()},
                        {"purpose", row["purpose"].is_null() ? "" : row["purpose"].as<std::string>()},
                        {"owner_name", row["owner_name"].is_null() ? "" : row["owner_name"].as<std::string>()},
                        {"owner_phone", row["owner_phone"].is_null() ? "" : row["owner_phone"].as<std::string>()}
                    });
                }
            }
        }

        tx.commit();

        nlohmann::json context = {
            {"site_name", ctx_.config.siteName},
            {"active_page", "dashboard"},
            {"admin_name", session.get<std::string>("user_name", "Admin")},
            {"total_motorists", totalMotorists},
            {"total_motorbikes", totalBikes},
            {"commercial_count", commercial},
            {"hire_count", hireCount},
            {"personal_count", personal},
            {"did_search", didSearch},
            {"search_term", searchTerm},
            {"search_results", searchResults}
        };

        res.set_content(ctx_.view.render("admin/index.html", context), "text/html");
    }

private:
    core::AppContext ctx_;
};

} // namespace controllers
