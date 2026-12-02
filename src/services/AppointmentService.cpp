#include "services/AppointmentService.h"

#include "services/Lookup.h"
#include "services/Validation.h"

namespace ehc {

Status AppointmentService::book(const Session& session, const Appointment& a) const {
    if (Status s = requirePermission(session, Permission::BookAppointment); !s) return s;
    if (session.isPatient() && a.patientId() != session.linkedPatientId)
        return Status::failure("You can only book appointments for yourself.");
    if (Status s = validate(a); !s) return s;
    if (Status s = requireNotExists(appointments_, a.id(), "Appointment"); !s) return s;
    if (Status s = requireExists(patients_, a.patientId(), "Patient"); !s) return s;
    if (Status s = requireExists(doctors_, a.doctorId(), "Doctor"); !s) return s;

    auto all = appointments_.getAll();
    if (!all) return all.status();
    for (const auto& old : all.value())
        if (old.sameSlot(a)) return Status::failure("Doctor is already booked at this time.");

    return appointments_.add(a);
}

Result<std::vector<Appointment>> AppointmentService::list(const Session& session) const {
    if (Status s = requirePermission(session, Permission::ViewAppointments); !s)
        return Result<std::vector<Appointment>>::failure(s.message);
    auto all = appointments_.getAll();
    if (!all || !session.isPatient()) return all;
    std::vector<Appointment> own;
    for (const auto& a : all.value())
        if (a.patientId() == session.linkedPatientId) own.push_back(a);
    return Result<std::vector<Appointment>>::success(std::move(own), all.warnings());
}

Status AppointmentService::cancel(const Session& session, int appointmentId) const {
    if (Status s = requirePermission(session, Permission::CancelAppointment); !s) return s;
    auto found = appointments_.findById(appointmentId);
    if (!found) return found.status();
    if (!found.value()) return Status::failure("Appointment not found.");
    Appointment a = *found.value();
    a.cancel();
    return appointments_.update(a);
}

}  // namespace ehc
