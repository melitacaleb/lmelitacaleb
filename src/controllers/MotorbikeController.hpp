#pragma once
#include <httplib.h>
#include "../core/AppContext.hpp"
#include "../core/Http.hpp"
#include "../models/Motorist.hpp"
#include "../models/Motorbike.hpp"
#include "AuthController.hpp"

namespace controllers {

class MotorbikeController {
public:
    explicit MotorbikeController(core::AppContext ctx) : ctx_(ctx) {}

    void showAddForm(const httplib::Request& req, httplib::Response& res, core::Session& session) {
        if (!requireAdmin(session, res)) return;
        renderForm(res, "", "");
    }

    void handleAdd(const httplib::Request& req, httplib::Response& res, core::Session& session) {
        if (!requireAdmin(session, res)) return;

        models::Motorbike m;
        m.motoristId = std::atoi(req.get_param_value("motorist_id").c_str());
        m.registrationNumber = req.get_param_value("registration_number");
        m.brand = req.get_param_value("brand");
        m.model = req.get_param_value("model");
        m.color = req.get_param_value("color");
        m.manufactureYear = req.has_param("manufacture_year")
            ? std::atoi(req.get_param_value("manufacture_year").c_str()) : 0;
        m.purpose = req.get_param_value("purpose");

        if (m.purpose == "hire") {
            m.hire.present = true;
            m.hire.ownerName = req.get_param_value("owner_name");
            m.hire.ownerPhone = req.get_param_value("owner_phone");
            m.hire.ownerEmail = req.get_param_value("owner_email");
            m.hire.ownerAddress = req.get_param_value("owner_address");
            m.hire.hireRate = req.has_param("hire_rate") ? std::atof(req.get_param_value("hire_rate").c_str()) : 0;
            m.hire.hireStartDate = req.get_param_value("hire_start_date");
            m.hire.hireEndDate = req.get_param_value("hire_end_date");
        }

        try {
            m.insertWithHire();
            renderForm(res, "Motorbike added successfully!", "success");
        } catch (const std::exception& e) {
            renderForm(res, std::string("Error adding motorbike: ") + e.what(), "danger");
        }
    }

private:
    bool requireAdmin(core::Session& session, httplib::Response& res) {
        if (!AuthController::isAdminLoggedIn(session)) {
            core::Http::redirect(res, "/admin/login.php");
            return false;
        }
        return true;
    }

    void renderForm(httplib::Response& res, const std::string& message, const std::string& type) {
        auto motorists = models::Motorist::allForDropdown();
        nlohmann::json motoristsJson = nlohmann::json::array();
        for (const auto& m : motorists) {
            motoristsJson.push_back({
                {"id", m.id},
                {"full_name", m.fullName},
                {"license_number", m.licenseNumber}
            });
        }

        nlohmann::json context = {
            {"site_name", ctx_.config.siteName},
            {"active_page", "add_motorbike"},
            {"motorists", motoristsJson},
            {"message", message},
            {"message_type", type},
            {"current_year", currentYear()}
        };
        res.set_content(ctx_.view.render("admin/add_motorbike.html", context), "text/html");
    }

    static int currentYear() {
        time_t t = time(nullptr);
        tm* lt = localtime(&t);
        return lt->tm_year + 1900;
    }

    core::AppContext ctx_;
};

} // namespace controllers
