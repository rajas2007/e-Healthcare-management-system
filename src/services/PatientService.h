#pragma once
#include <optional>
#include <string>
#include <vector>

#include "repositories/Repositories.h"
#include "services/Permissions.h"

namespace ehc {

class PatientService {
public:
    explicit PatientService(PatientRepository& patients) : patients_(patients) {}

    Status add(const Session& session, const Patient& patient) const;
    Result<std::vector<Patient>> list(const Session& session) const;
    Result<std::vector<Patient>> sortedById(const Session& session) const;
    Result<std::optional<Patient>> findById(const Session& session, int id) const;
    // Case-sensitive substring match, like the original strstr() search.
    Result<std::vector<Patient>> searchByName(const Session& session, const std::string& text) const;

private:
    PatientRepository& patients_;
};

}  // namespace ehc
