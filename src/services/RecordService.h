#pragma once
#include <vector>

#include "repositories/Repositories.h"
#include "services/Permissions.h"

namespace ehc {

class RecordService {
public:
    // The original program checked that the patient exists but did NOT verify the
    // doctor id (the check was written against the wrong id and was non-blocking).
    // That behaviour is kept by default; pass true to also require a known doctor.
    RecordService(RecordRepository& records, PatientRepository& patients, DoctorRepository& doctors,
                  bool requireExistingDoctor = false)
        : records_(records), patients_(patients), doctors_(doctors),
          requireExistingDoctor_(requireExistingDoctor) {}

    Status add(const Session& session, const MedicalRecord& record) const;
    // patientId 0 = all records. Patient accounts always get only their own.
    Result<std::vector<MedicalRecord>> list(const Session& session, int patientId) const;

private:
    RecordRepository& records_;
    PatientRepository& patients_;
    DoctorRepository& doctors_;
    bool requireExistingDoctor_;
};

class PrescriptionService {
public:
    PrescriptionService(PrescriptionRepository& prescriptions, PatientRepository& patients,
                        DoctorRepository& doctors, bool requireExistingDoctor = false)
        : prescriptions_(prescriptions), patients_(patients), doctors_(doctors),
          requireExistingDoctor_(requireExistingDoctor) {}

    Status create(const Session& session, const Prescription& prescription) const;
    Result<std::vector<Prescription>> list(const Session& session, int patientId) const;

private:
    PrescriptionRepository& prescriptions_;
    PatientRepository& patients_;
    DoctorRepository& doctors_;
    bool requireExistingDoctor_;
};

}  // namespace ehc
