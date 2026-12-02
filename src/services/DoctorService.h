#pragma once
#include <optional>
#include <string>
#include <vector>

#include "repositories/Repositories.h"
#include "services/Permissions.h"

namespace ehc {

class DoctorService {
public:
    explicit DoctorService(DoctorRepository& doctors) : doctors_(doctors) {}

    Status add(const Session& session, const Doctor& doctor) const;
    Result<std::vector<Doctor>> list(const Session& session) const;
    Result<std::optional<Doctor>> findById(const Session& session, int id) const;
    Result<std::vector<Doctor>> searchByName(const Session& session, const std::string& text) const;
    Result<std::vector<Doctor>> searchBySpecialization(const Session& session,
                                                       const std::string& text) const;

private:
    DoctorRepository& doctors_;
};

}  // namespace ehc
