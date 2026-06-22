#pragma once
#include <httplib.h>
#include <cmath>
#include "../core/AppContext.hpp"
#include "../core/Http.hpp"
#include "../models/Motorist.hpp"
#include "../models/Motorbike.hpp"
#include "AuthController.hpp"

namespace controllers {

class MotoristController {
public:
    explicit MotoristController(core::AppContext ctx) : ctx_(ctx) {}

    // GET/POST /admin/add_motorist.php
    void showAddForm(const httplib::Request& req, httplib::Response& res, core::Session& session) {
        if (!requireAdmin(session, res)) return;
        renderAddForm(res, "", "");
    }

    void handleAdd(const httplib::Request& req, httplib::Response& res, core::Session& session) {
        if (!requireAdmin(session, res)) return;

        models::Motorist m;
        m.fullName = req.get_param_value("full_name");
        m.licenseNumber = req.get_param_value("license_number");
        m.phoneNumber = req.get_param_value("phone_number");
        m.email = req.get_param_value("email");
        m.address = req.get_param_value("address");

        try {
            m.insert();
            renderAddForm(res, "Motorist added successfully!", "success");
        } catch (const std::exception& e) {
            renderAddForm(res, std::string("Error: ") + e.what(), "danger");
        }
    }

    // GET /admin/view_motorists.php
    void list(const httplib::Request& req, httplib::Response& res, core::Session& session) {
        if (!requireAdmin(session, res)) return;

        int page = req.has_param("page") ? std::max(1, std::atoi(req.get_param_value("page").c_str())) : 1;
        int limit = 10;
        int offset = (page - 1) * limit;
        std::string search = req.has_param("search") ? req.get_param_value("search") : "";

        int total = 0;
        auto motorists = models::Motorist::list(search, limit, offset, total);
        int totalPages = total > 0 ? (int)std::ceil((double)total / limit) : 1;

        nlohmann::json items = nlohmann::json::array();
        for (const auto& m : motorists) items.push_back(m.toJson());

        std::string flashMsg = session.has("flash_message") ? session.get<std::string>("flash_message", "") : std::string("");
        std::string flashType = session.has("flash_type") ? session.get<std::string>("flash_type", "info") : std::string("info");

        nlohmann::json context = {
            {"site_name", ctx_.config.siteName},
            {"active_page", "view_motorists"},
            {"motorists", items},
            {"search", search},
            {"page", page},
            {"total_pages", totalPages},
            {"total_records", total},
            {"showing_from", total == 0 ? 0 : std::min((page - 1) * limit + 1, total)},
            {"showing_to", std::min(page * limit, total)},
            {"flash", flashMsg},
            {"flash_type", flashType}
        };
        session.unset("flash_message");
        session.unset("flash_type");

        res.set_content(ctx_.view.render("admin/view_motorists.html", context), "text/html");
    }

    // GET /admin/view_motorist.php?id=
    void view(const httplib::Request& req, httplib::Response& res, core::Session& session) {
        if (!requireAdmin(session, res)) return;

        int id = req.has_param("id") ? std::atoi(req.get_param_value("id").c_str()) : 0;
        auto motorist = models::Motorist::findById(id);
        if (!motorist) {
            core::Http::redirect(res, "/admin/view_motorists.php");
            return;
        }

        auto bikes = models::Motorbike::findByMotorist(id);
        nlohmann::json bikesJson = nlohmann::json::array();
        for (const auto& b : bikes) bikesJson.push_back(b.toJson());

        nlohmann::json context = {
            {"site_name", ctx_.config.siteName},
            {"active_page", "view_motorists"},
            {"motorist", motorist->toJson()},
            {"bikes", bikesJson}
        };
        res.set_content(ctx_.view.render("admin/view_motorist.html", context), "text/html");
    }

    // GET/POST /admin/edit_motorist.php?id=
    void showEditForm(const httplib::Request& req, httplib::Response& res, core::Session& session) {
        if (!requireAdmin(session, res)) return;

        int id = req.has_param("id") ? std::atoi(req.get_param_value("id").c_str()) : 0;
        auto motorist = models::Motorist::findById(id);
        if (!motorist) {
            core::Http::redirect(res, "/admin/view_motorists.php");
            return;
        }

        renderEditForm(res, *motorist, "", "");
    }

    void handleEdit(const httplib::Request& req, httplib::Response& res, core::Session& session) {
        if (!requireAdmin(session, res)) return;

        int id = req.has_param("id") ? std::atoi(req.get_param_value("id").c_str()) : 0;
        auto existing = models::Motorist::findById(id);
        if (!existing) {
            core::Http::redirect(res, "/admin/view_motorists.php");
            return;
        }

        models::Motorist m = *existing;
        m.fullName = req.get_param_value("full_name");
        m.licenseNumber = req.get_param_value("license_number");
        m.phoneNumber = req.get_param_value("phone_number");
        m.email = req.get_param_value("email");
        m.address = req.get_param_value("address");
        m.status = req.get_param_value("status");

        if (m.update()) {
            session.set("flash_message", std::string("Motorist updated successfully!"));
            session.set("flash_type", std::string("success"));
            core::Http::redirect(res, "/admin/view_motorists.php");
        } else {
            renderEditForm(res, m, "Error updating motorist.", "danger");
        }
    }

    // GET /admin/view_motorists.php?action=delete&id=
    void remove(const httplib::Request& req, httplib::Response& res, core::Session& session) {
        if (!requireAdmin(session, res)) return;

        int id = req.has_param("id") ? std::atoi(req.get_param_value("id").c_str()) : 0;
        auto motorist = models::Motorist::findById(id);
        if (motorist && models::Motorist::remove(id)) {
            session.set("flash_message", std::string("Motorist deleted successfully!"));
            session.set("flash_type", std::string("success"));
        } else {
            session.set("flash_message", std::string("Motorist not found."));
            session.set("flash_type", std::string("danger"));
        }
        core::Http::redirect(res, "/admin/view_motorists.php");
    }

private:
    bool requireAdmin(core::Session& session, httplib::Response& res) {
        if (!AuthController::isAdminLoggedIn(session)) {
            core::Http::redirect(res, "/admin/login.php");
            return false;
        }
        return true;
    }

    void renderAddForm(httplib::Response& res, const std::string& message, const std::string& type) {
        nlohmann::json context = {
            {"site_name", ctx_.config.siteName},
            {"active_page", "add_motorist"},
            {"message", message},
            {"message_type", type}
        };
        res.set_content(ctx_.view.render("admin/add_motorist.html", context), "text/html");
    }

    void renderEditForm(httplib::Response& res, const models::Motorist& m,
                         const std::string& message, const std::string& type) {
        nlohmann::json context = {
            {"site_name", ctx_.config.siteName},
            {"active_page", "view_motorists"},
            {"motorist", m.toJson()},
            {"message", message},
            {"message_type", type}
        };
        res.set_content(ctx_.view.render("admin/edit_motorist.html", context), "text/html");
    }

    core::AppContext ctx_;
};

} // namespace controllers
