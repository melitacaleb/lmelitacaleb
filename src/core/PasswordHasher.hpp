#pragma once
#include <string>
#include <vector>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <sstream>
#include <iomanip>

namespace core {

/**
 * PasswordHasher - PBKDF2-HMAC-SHA256 with a random salt, self-describing
 * stored format: "pbkdf2_sha256$<iterations>$<salt-hex>$<hash-hex>"
 *
 * This replaces PHP's password_hash()/password_verify() (bcrypt) from the
 * old codebase. Existing PHP-era bcrypt hashes in the DB will NOT verify
 * against this - re-seed the admin user (see main.cpp --create-admin) after
 * switching to this backend.
 */
class PasswordHasher {
public:
    static constexpr int kIterations = 210000;
    static constexpr int kSaltBytes = 16;
    static constexpr int kHashBytes = 32;

    static std::string hash(const std::string& password) {
        unsigned char salt[kSaltBytes];
        RAND_bytes(salt, kSaltBytes);

        unsigned char digest[kHashBytes];
        PKCS5_PBKDF2_HMAC(password.c_str(), (int)password.size(),
                           salt, kSaltBytes,
                           kIterations, EVP_sha256(),
                           kHashBytes, digest);

        std::ostringstream out;
        out << "pbkdf2_sha256$" << kIterations << "$"
            << toHex(salt, kSaltBytes) << "$"
            << toHex(digest, kHashBytes);
        return out.str();
    }

    static bool verify(const std::string& password, const std::string& stored) {
        auto parts = split(stored, '$');
        if (parts.size() != 4 || parts[0] != "pbkdf2_sha256") {
            return false;
        }
        int iterations = std::atoi(parts[1].c_str());
        std::vector<unsigned char> salt = fromHex(parts[2]);
        std::vector<unsigned char> expected = fromHex(parts[3]);

        std::vector<unsigned char> digest(expected.size());
        PKCS5_PBKDF2_HMAC(password.c_str(), (int)password.size(),
                           salt.data(), (int)salt.size(),
                           iterations, EVP_sha256(),
                           (int)digest.size(), digest.data());

        if (digest.size() != expected.size()) return false;
        // constant-time compare
        unsigned char diff = 0;
        for (size_t i = 0; i < digest.size(); ++i) {
            diff |= digest[i] ^ expected[i];
        }
        return diff == 0;
    }

private:
    static std::string toHex(const unsigned char* data, size_t len) {
        std::ostringstream out;
        for (size_t i = 0; i < len; ++i) {
            out << std::hex << std::setw(2) << std::setfill('0') << (int)data[i];
        }
        return out.str();
    }

    static std::vector<unsigned char> fromHex(const std::string& hex) {
        std::vector<unsigned char> out;
        out.reserve(hex.size() / 2);
        for (size_t i = 0; i + 1 < hex.size(); i += 2) {
            out.push_back((unsigned char)std::stoi(hex.substr(i, 2), nullptr, 16));
        }
        return out;
    }

    static std::vector<std::string> split(const std::string& s, char delim) {
        std::vector<std::string> parts;
        std::stringstream ss(s);
        std::string item;
        while (std::getline(ss, item, delim)) parts.push_back(item);
        return parts;
    }
};

} // namespace core
