#pragma once
#include <string>
#include <cstdlib>
#include <regex>
#include <stdexcept>

namespace core {

/**
 * Config - small value object holding everything read from the environment.
 * Mirrors what includes/db.php did for the PHP version: prefer a single
 * DATABASE_URL (what Neon gives you), fall back to discrete PG* vars.
 */
class Config {
public:
    std::string pgHost = "localhost";
    std::string pgPort = "5432";
    std::string pgDatabase = "motorist_system";
    std::string pgUser = "postgres";
    std::string pgPassword;
    std::string pgSslMode = "prefer";

    std::string siteName = "Motorcycle Traffic Control System";
    std::string siteUrl = "/";
    int httpPort = 8080;
    bool isProduction = false;

    static Config load() {
        Config cfg;

        if (const char* port = std::getenv("PORT")) {
            cfg.httpPort = std::atoi(port);
        }
        if (const char* env = std::getenv("APP_ENV")) {
            cfg.isProduction = (std::string(env) == "production");
        }
        if (const char* name = std::getenv("SITE_NAME")) {
            cfg.siteName = name;
        }
        if (const char* url = std::getenv("SITE_URL")) {
            cfg.siteUrl = url;
        }

        if (const char* dbUrl = std::getenv("DATABASE_URL")) {
            cfg.parseDatabaseUrl(dbUrl);
        } else {
            if (const char* v = std::getenv("PGHOST")) cfg.pgHost = v;
            if (const char* v = std::getenv("PGPORT")) cfg.pgPort = v;
            if (const char* v = std::getenv("PGDATABASE")) cfg.pgDatabase = v;
            if (const char* v = std::getenv("PGUSER")) cfg.pgUser = v;
            if (const char* v = std::getenv("PGPASSWORD")) cfg.pgPassword = v;
            if (const char* v = std::getenv("PGSSLMODE")) cfg.pgSslMode = v;
        }

        return cfg;
    }

    /** Builds a libpqxx-compatible connection string ("key=value ..."). */
    std::string connectionString() const {
        std::string out;
        out += "host=" + pgHost;
        out += " port=" + pgPort;
        out += " dbname=" + pgDatabase;
        out += " user=" + pgUser;
        out += " password=" + pgPassword;
        out += " sslmode=" + pgSslMode;
        return out;
    }

private:
    // postgres://user:pass@host:port/dbname?sslmode=require
    void parseDatabaseUrl(const std::string& url) {
        static const std::regex re(
            R"(postgres(?:ql)?:\/\/([^:]+):([^@]+)@([^:\/]+)(?::(\d+))?\/([^?]+)(?:\?(.*))?)"
        );
        std::smatch m;
        if (!std::regex_match(url, m, re)) {
            throw std::runtime_error("Could not parse DATABASE_URL");
        }
        pgUser = m[1];
        pgPassword = m[2];
        pgHost = m[3];
        pgPort = m[4].matched ? m[4].str() : "5432";
        pgDatabase = m[5];

        std::string query = m[6].matched ? m[6].str() : "";
        if (query.find("sslmode=") != std::string::npos) {
            std::smatch sm;
            std::regex sslRe(R"(sslmode=([a-zA-Z]+))");
            if (std::regex_search(query, sm, sslRe)) {
                pgSslMode = sm[1];
            }
        } else {
            pgSslMode = "require"; // Neon always requires SSL
        }
    }
};

} // namespace core
