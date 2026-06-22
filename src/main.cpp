#include <httplib.h>
#include <iostream>
#include <string>
#include "core/Config.hpp"
#include "core/Database.hpp"
#include "core/View.hpp"
#include "core/AppContext.hpp"
#include "core/PasswordHasher.hpp"
#include "models/User.hpp"
#include "Router.hpp"

/**
 * --create-admin <email> <password> [full_name]
 *
 * There's no PHP runtime anymore to run a one-off password_hash() script,
 * so this CLI mode lets you (re)seed the admin account directly through the
 * same binary that serves the app, using the same PasswordHasher it verifies
 * logins with.
 *
 *   ./motorist_server --create-admin admin@example.com 's3cret' "System Administrator"
 */
int runCreateAdmin(core::Config& cfg, int argc, char** argv) {
    if (argc < 4) {
        std::cerr << "Usage: " << argv[0] << " --create-admin <email> <password> [full_name]\n";
        return 1;
    }
    std::string email = argv[2];
    std::string password = argv[3];
    std::string fullName = argc >= 5 ? argv[4] : "System Administrator";

    core::Database::instance().init(cfg, 1);
    std::string hash = core::PasswordHasher::hash(password);
    models::User::createOrUpdateAdmin(email, fullName, hash);

    std::cout << "Admin user ready: " << email << "\n";
    return 0;
}

int main(int argc, char** argv) {
    core::Config config = core::Config::load();

    if (argc >= 2 && std::string(argv[1]) == "--create-admin") {
        return runCreateAdmin(config, argc, argv);
    }

    try {
        core::Database::instance().init(config, 8);
    } catch (const std::exception& e) {
        std::cerr << "Failed to connect to database: " << e.what() << std::endl;
        return 1;
    }

    core::View view("./views");
    core::AppContext ctx{view, config};

    httplib::Server server;
    Router router(server, ctx);
    router.registerRoutes();

    std::cout << "Motorist System (C++) listening on port " << config.httpPort << std::endl;
    server.listen("0.0.0.0", config.httpPort);

    return 0;
}
