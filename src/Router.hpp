#pragma once
#include <httplib.h>
#include "core/AppContext.hpp"
#include "core/Http.hpp"
#include "controllers/AuthController.hpp"
#include "controllers/DashboardController.hpp"
#include "controllers/MotoristController.hpp"
#include "controllers/MotorbikeController.hpp"

/**
 * Router - registers every route on the httplib::Server.
 *
 * URLs intentionally keep the original ".php" paths (e.g. /admin/index.php)
 * so the site's structure/navigation matches the PHP version exactly, even
 * though nothing PHP is involved anymore.
 */
class Router {
public:
    explicit Router(httplib::Server& server, core::AppContext ctx)
        : server_(server), ctx_(ctx),
          auth_(ctx), dashboard_(ctx), motorists_(ctx), motorbikes_(ctx) {}

    void registerRoutes() {
        server_.set_mount_point("/public", "./public");

        server_.Get("/", [](const httplib::Request&, httplib::Response& res) {
            core::Http::redirect(res, "/admin/login.php");
        });

        // --- Auth ---
        get("/admin/login.php", [this](auto& req, auto& res, auto& s) { auth_.showLoginForm(req, res, s); });
        post("/admin/login.php", [this](auto& req, auto& res, auto& s) { auth_.handleLogin(req, res, s); });
        get("/admin/logout.php", [this](auto& req, auto& res, auto& s) { auth_.handleLogout(req, res, s); });

        // --- Dashboard ---
        get("/admin/index.php", [this](auto& req, auto& res, auto& s) { dashboard_.index(req, res, s); });

        // --- Motorists ---
        get("/admin/add_motorist.php", [this](auto& req, auto& res, auto& s) { motorists_.showAddForm(req, res, s); });
        post("/admin/add_motorist.php", [this](auto& req, auto& res, auto& s) { motorists_.handleAdd(req, res, s); });

        get("/admin/view_motorists.php", [this](auto& req, auto& res, auto& s) {
            if (req.has_param("action") && req.get_param_value("action") == "delete") {
                motorists_.remove(req, res, s);
            } else {
                motorists_.list(req, res, s);
            }
        });

        get("/admin/view_motorist.php", [this](auto& req, auto& res, auto& s) { motorists_.view(req, res, s); });

        get("/admin/edit_motorist.php", [this](auto& req, auto& res, auto& s) { motorists_.showEditForm(req, res, s); });
        post("/admin/edit_motorist.php", [this](auto& req, auto& res, auto& s) { motorists_.handleEdit(req, res, s); });

        // --- Motorbikes ---
        get("/admin/add_motorbike.php", [this](auto& req, auto& res, auto& s) { motorbikes_.showAddForm(req, res, s); });
        post("/admin/add_motorbike.php", [this](auto& req, auto& res, auto& s) { motorbikes_.handleAdd(req, res, s); });
    }

private:
    using Handler = std::function<void(const httplib::Request&, httplib::Response&, core::Session&)>;

    void get(const std::string& path, Handler handler) {
        server_.Get(path, [this, handler](const httplib::Request& req, httplib::Response& res) {
            core::Session session = core::Http::loadSession(req, res);
            handler(req, res, session);
        });
    }

    void post(const std::string& path, Handler handler) {
        server_.Post(path, [this, handler](const httplib::Request& req, httplib::Response& res) {
            core::Session session = core::Http::loadSession(req, res);
            handler(req, res, session);
        });
    }

    httplib::Server& server_;
    core::AppContext ctx_;
    controllers::AuthController auth_;
    controllers::DashboardController dashboard_;
    controllers::MotoristController motorists_;
    controllers::MotorbikeController motorbikes_;
};
