#pragma once
#include <string>

#include "common/Result.h"
#include "domain/UserAccount.h"

namespace ehc {

// Password hashing with PBKDF2-HMAC-SHA256 from OpenSSL (no custom crypto),
// a random 16-byte salt per password and constant-time comparison.
class PasswordHasher {
public:
    static constexpr int kDefaultIterations = 600000;  // OWASP guidance for PBKDF2-SHA256

    // A lower iteration count is only meant for fast unit tests.
    explicit PasswordHasher(int iterations = kDefaultIterations) : iterations_(iterations) {}

    Result<PasswordHash> hash(const std::string& password) const;
    bool verify(const std::string& password, const PasswordHash& stored) const;

private:
    int iterations_;
};

}  // namespace ehc
