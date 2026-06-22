#pragma once
#include <httplib.h>
#include "../core/AppContext.hpp"
#include "../core/Http.hpp"
#include "../core/PasswordHasher.hpp"
#include "../models/User.hpp"

namespace controllers {

class AuthController {
public:
    explicit AuthController(core::AppContext ctx) : ctx_(ctx) {}

    /** Equivalent of admin/functions.php requireAdmin() - call at the top of any protected handler. */
    static bool isAdminLoggedIn(core::Session& session) {
        return session.has("user_id") && session.get<std::string>("user_role", "") == "admin";
    }

    void showLoginForm(const httplib::Request& req, httplib::Response& res, core::Session& session) {
        if (isAdminLoggedIn(session)) {
            core::Http::redirect(res, "/admin/index.php");
            return;
        }

        nlohmann::json context = {
            {"site_name", ctx_.config.siteName},
            {"error", session.get<std::string>("error_message", "")},
            {"old_email", ""}
        };
        session.unset("error_message");

        res.set_content(ctx_.view.render("admin/login.html", context), "text/html");
    }

    void handleLogin(const httplib::Request& req, httplib::Response& res, core::Session& session) {
        std::string email = req.get_param_value("email");
        std::string password = req.get_param_value("password");
        std::string error;

        if (email.empty() || password.empty()) {
            error = "Please enter both email and password.";
        } else {
            auto user = models::User::findByEmail(email);
            if (!user || !core::PasswordHasher::verify(password, user->passwordHash)) {
                error = "Invalid email or password.";
            } else if (user->role != "admin") {
                error = "Only admin users can sign in here.";
            } else if (user->status != "active") {
                error = "Your admin account is not active.";
            } else {
                session.set("user_id", user->id);
                session.set("user_role", user->role);
                session.set("user_name", user->fullName);
                session.set("user_email", user->email);
                core::Http::redirect(res, "/admin/index.php");
                return;
            }
        }

        nlohmann::json context = {
            {"site_name", ctx_.config.siteName},
            {"error", error},
            {"old_email", email}
        };
        res.set_content(ctx_.view.render("admin/login.html", context), "text/html");
    }

    void handleLogout(const httplib::Request& req, httplib::Response& res, core::Session& session) {
        session.destroy();
        core::Http::redirect(res, "/admin/login.php");
    }

private:
    core::AppContext ctx_;
};

} // namespace controllers
