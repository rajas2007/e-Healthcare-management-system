#pragma once
#include <string>

#include "common/Result.h"
#include "domain/UserAccount.h"

namespace ehc {

// Every action a user can take. The matrix in isAllowed() reproduces the three
// menus of the original program (admin / doctor / patient) and is enforced by
// the services, so hiding a menu item in the UI is never the only protection.
enum class Permission {
    ViewPatients,       // list patients
    SearchPatients,     // search / sort patients
    AddPatient,
    ViewDoctors,
    SearchDoctors,
    AddDoctor,
    BookAppointment,
    ViewAppointments,
    CancelAppointment,
    AddRecord,
    ViewRecords,
    CreatePrescription,
    ViewPrescriptions,
    GenerateBill,
    ViewBills,
    ViewReports,
    ManageUsers,        // new: replaces the hard-coded demo logins
    ManageData          // new: show data location, create backups
};

struct Session {
    std::string username;
    Role role = Role::Patient;
    int linkedPatientId = 0;  // PATIENT accounts only

    bool isPatient() const { return role == Role::Patient; }
};

bool isAllowed(Role role, Permission permission);
Status requirePermission(const Session& session, Permission permission);

}  // namespace ehc
