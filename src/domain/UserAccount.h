#pragma once
#include <optional>
#include <string>

namespace ehc {

enum class Role { Admin, Doctor, Patient };

inline const char* roleToString(Role r) {
    switch (r) {
        case Role::Admin: return "ADMIN";
        case Role::Doctor: return "DOCTOR";
        case Role::Patient: return "PATIENT";
    }
    return "PATIENT";
}

inline std::optional<Role> roleFromString(const std::string& s) {
    if (s == "ADMIN") return Role::Admin;
    if (s == "DOCTOR") return Role::Doctor;
    if (s == "PATIENT") return Role::Patient;
    return std::nullopt;
}

// Salted PBKDF2 result. The password itself is never stored.
struct PasswordHash {
    int iterations = 0;
    std::string saltHex;
    std::string hashHex;
};

struct UserAccount {
    std::string username;       // stored lower-case
    Role role = Role::Patient;
    int linkedPatientId = 0;    // required for PATIENT accounts, 0 otherwise
    PasswordHash password;
};

}  // namespace ehc
