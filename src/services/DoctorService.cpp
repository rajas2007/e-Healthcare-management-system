#include "services/DoctorService.h"

#include "services/Lookup.h"
#include "services/Validation.h"

namespace ehc {

Status DoctorService::add(const Session& session, const Doctor& doctor) const {
    if (Status s = requirePermission(session, Permission::AddDoctor); !s) return s;
    if (Status s = validate(doctor); !s) return s;
    if (Status s = requireNotExists(doctors_, doctor.id(), "Doctor"); !s) return s;
    return doctors_.add(doctor);
}

Result<std::vector<Doctor>> DoctorService::list(const Session& session) const {
    if (Status s = requirePermission(session, Permission::ViewDoctors); !s)
        return Result<std::vector<Doctor>>::failure(s.message);
    return doctors_.getAll();
}

Result<std::optional<Doctor>> DoctorService::findById(const Session& session, int id) const {
    if (Status s = requirePermission(session, Permission::SearchDoctors); !s)
        return Result<std::optional<Doctor>>::failure(s.message);
    return doctors_.findById(id);
}

Result<std::vector<Doctor>> DoctorService::searchByName(const Session& session,
                                                        const std::string& text) const {
    if (Status s = requirePermission(session, Permission::SearchDoctors); !s)
        return Result<std::vector<Doctor>>::failure(s.message);
    auto all = doctors_.getAll();
    if (!all) return all;
    std::vector<Doctor> matches;
    for (const auto& d : all.value())
        if (d.name().find(text) != std::string::npos) matches.push_back(d);
    return Result<std::vector<Doctor>>::success(std::move(matches), all.warnings());
}

Result<std::vector<Doctor>> DoctorService::searchBySpecialization(const Session& session,
                                                                  const std::string& text) const {
    if (Status s = requirePermission(session, Permission::SearchDoctors); !s)
        return Result<std::vector<Doctor>>::failure(s.message);
    auto all = doctors_.getAll();
    if (!all) return all;
    std::vector<Doctor> matches;
    for (const auto& d : all.value())
        if (d.specialization().find(text) != std::string::npos) matches.push_back(d);
    return Result<std::vector<Doctor>>::success(std::move(matches), all.warnings());
}

}  // namespace ehc
