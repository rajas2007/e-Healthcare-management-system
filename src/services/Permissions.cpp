#include "services/Permissions.h"

namespace ehc {

bool isAllowed(Role role, Permission p) {
    switch (role) {
        case Role::Admin:
            return true;
        case Role::Doctor:
            switch (p) {
                case Permission::ViewPatients:
                case Permission::ViewAppointments:
                case Permission::AddRecord:
                case Permission::CreatePrescription:
                case Permission::ViewRecords:
                case Permission::ViewPrescriptions:
                    return true;
                default:
                    return false;
            }
        case Role::Patient:
            switch (p) {
                case Permission::BookAppointment:
                case Permission::ViewAppointments:
                case Permission::ViewRecords:
                case Permission::ViewPrescriptions:
                case Permission::ViewBills:
                    return true;
                default:
                    return false;
            }
    }
    return false;
}

Status requirePermission(const Session& session, Permission p) {
    if (isAllowed(session.role, p)) return Status::success();
    return Status::failure("Access denied: your account is not allowed to do this.");
}

}  // namespace ehc
