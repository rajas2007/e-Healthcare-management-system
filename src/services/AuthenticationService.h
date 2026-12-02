#pragma once
#include <optional>
#include <string>

#include "repositories/Repositories.h"
#include "services/PasswordHasher.h"
#include "services/Permissions.h"

namespace ehc {

class AuthenticationService {
public:
    AuthenticationService(UserRepository& users, PatientRepository& patients, PasswordHasher hasher)
        : users_(users), patients_(patients), hasher_(hasher) {}

    // True while no account exists yet (first run).
    Result<bool> needsInitialSetup() const;
    // First run only: creates the administrator account. There are no default logins.
    Status createInitialAdmin(const std::string& username, const std::string& password);

    // The failure message is the same whether the username or the password was wrong.
    Result<Session> login(const std::string& username, const std::string& password) const;

    Status addUser(const Session& actor, const std::string& username, const std::string& password,
                   Role role, int linkedPatientId);
    Status changeOwnPassword(const Session& session, const std::string& currentPassword,
                             const std::string& newPassword);

private:
    static std::string normalize(const std::string& username);

    UserRepository& users_;
    PatientRepository& patients_;
    PasswordHasher hasher_;
    mutable std::optional<PasswordHash> dummyHash_;
};

}  // namespace ehc
