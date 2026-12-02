#include "services/PatientService.h"

#include <algorithm>

#include "services/Lookup.h"
#include "services/Validation.h"

namespace ehc {

Status PatientService::add(const Session& session, const Patient& patient) const {
    if (Status s = requirePermission(session, Permission::AddPatient); !s) return s;
    if (Status s = validate(patient); !s) return s;
    if (Status s = requireNotExists(patients_, patient.id(), "Patient"); !s) return s;
    return patients_.add(patient);
}

Result<std::vector<Patient>> PatientService::list(const Session& session) const {
    if (Status s = requirePermission(session, Permission::ViewPatients); !s)
        return Result<std::vector<Patient>>::failure(s.message);
    return patients_.getAll();
}

Result<std::vector<Patient>> PatientService::sortedById(const Session& session) const {
    if (Status s = requirePermission(session, Permission::SearchPatients); !s)
        return Result<std::vector<Patient>>::failure(s.message);
    auto all = patients_.getAll();
    if (!all) return all;
    std::vector<Patient> sorted = all.value();
    std::stable_sort(sorted.begin(), sorted.end(),
                     [](const Patient& a, const Patient& b) { return a.id() < b.id(); });
    return Result<std::vector<Patient>>::success(std::move(sorted), all.warnings());
}

Result<std::optional<Patient>> PatientService::findById(const Session& session, int id) const {
    if (Status s = requirePermission(session, Permission::SearchPatients); !s)
        return Result<std::optional<Patient>>::failure(s.message);
    return patients_.findById(id);
}

Result<std::vector<Patient>> PatientService::searchByName(const Session& session,
                                                          const std::string& text) const {
    if (Status s = requirePermission(session, Permission::SearchPatients); !s)
        return Result<std::vector<Patient>>::failure(s.message);
    auto all = patients_.getAll();
    if (!all) return all;
    std::vector<Patient> matches;
    for (const auto& p : all.value())
        if (p.name().find(text) != std::string::npos) matches.push_back(p);
    return Result<std::vector<Patient>>::success(std::move(matches), all.warnings());
}

}  // namespace ehc
