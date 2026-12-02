#include "services/RecordService.h"

#include "services/Lookup.h"
#include "services/Validation.h"

namespace ehc {

namespace {
// Effective patient filter: patient accounts are pinned to their own record.
int effectivePatientId(const Session& session, int requested) {
    return session.isPatient() ? session.linkedPatientId : requested;
}
}  // namespace

Status RecordService::add(const Session& session, const MedicalRecord& r) const {
    if (Status s = requirePermission(session, Permission::AddRecord); !s) return s;
    if (Status s = validate(r); !s) return s;
    if (Status s = requireNotExists(records_, r.id(), "Medical record"); !s) return s;
    if (Status s = requireExists(patients_, r.patientId(), "Patient"); !s) return s;
    if (requireExistingDoctor_)
        if (Status s = requireExists(doctors_, r.doctorId(), "Doctor"); !s) return s;
    return records_.add(r);
}

Result<std::vector<MedicalRecord>> RecordService::list(const Session& session,
                                                       int patientId) const {
    if (Status s = requirePermission(session, Permission::ViewRecords); !s)
        return Result<std::vector<MedicalRecord>>::failure(s.message);
    auto all = records_.getAll();
    if (!all) return all;
    int wanted = effectivePatientId(session, patientId);
    if (wanted == 0) return all;
    std::vector<MedicalRecord> matches;
    for (const auto& r : all.value())
        if (r.patientId() == wanted) matches.push_back(r);
    return Result<std::vector<MedicalRecord>>::success(std::move(matches), all.warnings());
}

Status PrescriptionService::create(const Session& session, const Prescription& p) const {
    if (Status s = requirePermission(session, Permission::CreatePrescription); !s) return s;
    if (Status s = validate(p); !s) return s;
    if (Status s = requireNotExists(prescriptions_, p.id(), "Prescription"); !s) return s;
    if (Status s = requireExists(patients_, p.patientId(), "Patient"); !s) return s;
    if (requireExistingDoctor_)
        if (Status s = requireExists(doctors_, p.doctorId(), "Doctor"); !s) return s;
    return prescriptions_.add(p);
}

Result<std::vector<Prescription>> PrescriptionService::list(const Session& session,
                                                            int patientId) const {
    if (Status s = requirePermission(session, Permission::ViewPrescriptions); !s)
        return Result<std::vector<Prescription>>::failure(s.message);
    auto all = prescriptions_.getAll();
    if (!all) return all;
    int wanted = effectivePatientId(session, patientId);
    if (wanted == 0) return all;
    std::vector<Prescription> matches;
    for (const auto& p : all.value())
        if (p.patientId() == wanted) matches.push_back(p);
    return Result<std::vector<Prescription>>::success(std::move(matches), all.warnings());
}

}  // namespace ehc
