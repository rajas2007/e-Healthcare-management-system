#pragma once
#include <vector>

#include "repositories/Repositories.h"
#include "services/Permissions.h"

namespace ehc {

class AppointmentService {
public:
    AppointmentService(AppointmentRepository& appointments, PatientRepository& patients,
                       DoctorRepository& doctors)
        : appointments_(appointments), patients_(patients), doctors_(doctors) {}

    // Rules (as in the original): the patient and the doctor must exist and the
    // doctor must not already have an appointment at the same date and hour.
    // A patient account can only book for its own patient record.
    Status book(const Session& session, const Appointment& appointment) const;
    // Patient accounts only see their own appointments.
    Result<std::vector<Appointment>> list(const Session& session) const;
    Status cancel(const Session& session, int appointmentId) const;

private:
    AppointmentRepository& appointments_;
    PatientRepository& patients_;
    DoctorRepository& doctors_;
};

}  // namespace ehc
