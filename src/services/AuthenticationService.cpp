#include "services/AuthenticationService.h"

#include <algorithm>

#include "services/Lookup.h"
#include "services/Validation.h"

namespace ehc {

std::string AuthenticationService::normalize(const std::string& username) {
    std::string u = username;
    std::transform(u.begin(), u.end(), u.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return u;
}

Result<bool> AuthenticationService::needsInitialSetup() const {
    auto all = users_.getAll();
    if (!all) return Result<bool>::failure(all.error());
    return Result<bool>::success(all.value().empty());
}

Status AuthenticationService::createInitialAdmin(const std::string& username,
                                                 const std::string& password) {
    auto needs = needsInitialSetup();
    if (!needs) return needs.status();
    if (!needs.value()) return Status::failure("An account already exists; setup is not allowed.");
    if (Status s = validateUsername(username); !s) return s;
    if (Status s = validatePassword(password); !s) return s;
    auto h = hasher_.hash(password);
    if (!h) return h.status();
    UserAccount u;
    u.username = normalize(username);
    u.role = Role::Admin;
    u.password = h.value();
    return users_.add(u);
}

Result<Session> AuthenticationService::login(const std::string& username,
                                             const std::string& password) const {
    static const char* const kInvalid = "Invalid username or password.";
    auto found = users_.findByUsername(normalize(username));
    if (!found) return Result<Session>::failure("Login is currently unavailable: " + found.error());

    if (!found.value()) {
        // Do the same amount of work as for a real account so the response time
        // does not reveal whether the username exists.
        if (!dummyHash_) {
            auto h = hasher_.hash("not-a-real-password");
            if (h) dummyHash_ = h.value();
        }
        if (dummyHash_) hasher_.verify(password, *dummyHash_);
        return Result<Session>::failure(kInvalid);
    }
    const UserAccount& u = *found.value();
    if (!hasher_.verify(password, u.password)) return Result<Session>::failure(kInvalid);

    Session s;
    s.username = u.username;
    s.role = u.role;
    s.linkedPatientId = u.linkedPatientId;
    return Result<Session>::success(std::move(s));
}

Status AuthenticationService::addUser(const Session& actor, const std::string& username,
                                      const std::string& password, Role role,
                                      int linkedPatientId) {
    if (Status s = requirePermission(actor, Permission::ManageUsers); !s) return s;
    if (Status s = validateUsername(username); !s) return s;
    if (Status s = validatePassword(password); !s) return s;

    if (role == Role::Patient) {
        // A patient login only ever sees that patient's own data.
        if (Status s = requireExists(patients_, linkedPatientId, "Patient"); !s) return s;
    } else {
        linkedPatientId = 0;
    }

    auto existing = users_.findByUsername(normalize(username));
    if (!existing) return existing.status();
    if (existing.value()) return Status::failure("That username is already taken.");

    auto h = hasher_.hash(password);
    if (!h) return h.status();
    UserAccount u;
    u.username = normalize(username);
    u.role = role;
    u.linkedPatientId = linkedPatientId;
    u.password = h.value();
    return users_.add(u);
}

Status AuthenticationService::changeOwnPassword(const Session& session,
                                                const std::string& currentPassword,
                                                const std::string& newPassword) {
    auto found = users_.findByUsername(normalize(session.username));
    if (!found) return found.status();
    if (!found.value() || !hasher_.verify(currentPassword, found.value()->password))
        return Status::failure("The current password is incorrect.");
    if (Status s = validatePassword(newPassword); !s) return s;
    auto h = hasher_.hash(newPassword);
    if (!h) return h.status();
    UserAccount u = *found.value();
    u.password = h.value();
    return users_.update(u);
}

}  // namespace ehc
