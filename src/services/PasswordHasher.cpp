#include "services/PasswordHasher.h"

#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#include <vector>

namespace ehc {

namespace {

constexpr std::size_t kSaltBytes = 16;
constexpr std::size_t kHashBytes = 32;
constexpr int kMaxAcceptedIterations = 10000000;  // protects against a corrupted file

std::string toHex(const std::vector<unsigned char>& bytes) {
    static const char* digits = "0123456789abcdef";
    std::string out;
    for (unsigned char b : bytes) {
        out += digits[b >> 4];
        out += digits[b & 15];
    }
    return out;
}

bool fromHex(const std::string& hex, std::vector<unsigned char>& out) {
    if (hex.empty() || hex.size() % 2 != 0) return false;
    auto val = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        return -1;
    };
    out.clear();
    for (std::size_t i = 0; i < hex.size(); i += 2) {
        int hi = val(hex[i]), lo = val(hex[i + 1]);
        if (hi < 0 || lo < 0) return false;
        out.push_back(static_cast<unsigned char>(hi * 16 + lo));
    }
    return true;
}

bool derive(const std::string& password, const std::vector<unsigned char>& salt, int iterations,
            std::vector<unsigned char>& out) {
    return PKCS5_PBKDF2_HMAC(password.data(), static_cast<int>(password.size()), salt.data(),
                             static_cast<int>(salt.size()), iterations, EVP_sha256(),
                             static_cast<int>(out.size()), out.data()) == 1;
}

}  // namespace

Result<PasswordHash> PasswordHasher::hash(const std::string& password) const {
    std::vector<unsigned char> salt(kSaltBytes), digest(kHashBytes);
    if (RAND_bytes(salt.data(), static_cast<int>(salt.size())) != 1)
        return Result<PasswordHash>::failure("Could not generate a random salt.");
    if (!derive(password, salt, iterations_, digest))
        return Result<PasswordHash>::failure("Password hashing failed.");
    PasswordHash h;
    h.iterations = iterations_;
    h.saltHex = toHex(salt);
    h.hashHex = toHex(digest);
    return Result<PasswordHash>::success(std::move(h));
}

bool PasswordHasher::verify(const std::string& password, const PasswordHash& stored) const {
    if (stored.iterations < 1 || stored.iterations > kMaxAcceptedIterations) return false;
    std::vector<unsigned char> salt, expected;
    if (!fromHex(stored.saltHex, salt) || !fromHex(stored.hashHex, expected)) return false;
    if (salt.size() < 8 || expected.size() < 16 || expected.size() > 64) return false;
    std::vector<unsigned char> actual(expected.size());
    if (!derive(password, salt, stored.iterations, actual)) return false;
    return CRYPTO_memcmp(actual.data(), expected.data(), expected.size()) == 0;
}

}  // namespace ehc
