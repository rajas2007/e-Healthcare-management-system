#include "services/PasswordHasher.h"

#ifdef EHC_USE_WIN_CNG
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <bcrypt.h>
#else
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#endif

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

bool generateRandomSalt(std::vector<unsigned char>& salt) {
#ifdef EHC_USE_WIN_CNG
    const NTSTATUS status =
        BCryptGenRandom(nullptr, salt.data(), static_cast<ULONG>(salt.size()), BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    return BCRYPT_SUCCESS(status);
#else
    return RAND_bytes(salt.data(), static_cast<int>(salt.size())) == 1;
#endif
}

bool derive(const std::string& password, const std::vector<unsigned char>& salt, int iterations,
            std::vector<unsigned char>& out) {
#ifdef EHC_USE_WIN_CNG
    if (iterations < 1) return false;
    BCRYPT_ALG_HANDLE hAlg = nullptr;
    NTSTATUS status =
        BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, nullptr, BCRYPT_ALG_HANDLE_HMAC_FLAG);
    if (!BCRYPT_SUCCESS(status)) return false;

    auto* pwPtr =
        password.empty() ? nullptr : reinterpret_cast<PUCHAR>(const_cast<char*>(password.data()));
    status = BCryptDeriveKeyPBKDF2(hAlg, pwPtr, static_cast<ULONG>(password.size()),
                                   const_cast<PUCHAR>(salt.data()), static_cast<ULONG>(salt.size()),
                                   static_cast<ULONGLONG>(iterations), out.data(),
                                   static_cast<ULONG>(out.size()), 0);
    BCryptCloseAlgorithmProvider(hAlg, 0);
    return BCRYPT_SUCCESS(status);
#else
    return PKCS5_PBKDF2_HMAC(password.data(), static_cast<int>(password.size()), salt.data(),
                             static_cast<int>(salt.size()), iterations, EVP_sha256(),
                             static_cast<int>(out.size()), out.data()) == 1;
#endif
}

bool constantTimeEqual(const std::vector<unsigned char>& a, const std::vector<unsigned char>& b) {
    if (a.size() != b.size()) return false;
#ifdef EHC_USE_WIN_CNG
    // Compare all bytes via volatile accumulator to avoid short-circuit timing differences.
    volatile unsigned char diff = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        diff = static_cast<unsigned char>(diff | static_cast<unsigned char>(a[i] ^ b[i]));
    }
    return diff == 0;
#else
    return CRYPTO_memcmp(a.data(), b.data(), a.size()) == 0;
#endif
}

}  // namespace

Result<PasswordHash> PasswordHasher::hash(const std::string& password) const {
    if (iterations_ < 1) return Result<PasswordHash>::failure("Invalid iteration count.");
    std::vector<unsigned char> salt(kSaltBytes), digest(kHashBytes);
    if (!generateRandomSalt(salt))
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
    return constantTimeEqual(actual, expected);
}

}  // namespace ehc
