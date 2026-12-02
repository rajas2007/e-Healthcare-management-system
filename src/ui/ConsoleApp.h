#pragma once
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "services/AppointmentService.h"
#include "services/AuthenticationService.h"
#include "services/BillingService.h"
#include "services/DoctorService.h"
#include "services/PatientService.h"
#include "services/RecordService.h"
#include "services/ReportService.h"

namespace ehc {

// Everything the UI is allowed to talk to. The UI never touches files.
struct Services {
    AuthenticationService& auth;
    PatientService& patients;
    DoctorService& doctors;
    AppointmentService& appointments;
    RecordService& records;
    PrescriptionService& prescriptions;
    BillingService& billing;
    ReportService& reports;
    DataService& data;
};

class ConsoleApp {
public:
    explicit ConsoleApp(Services services) : s_(services) {}
    int run();

private:
    struct MenuItem {
        std::string label;
        std::function<void()> action;
    };

    void runMenu(const std::string& title, const std::vector<MenuItem>& items,
                 const std::string& exitLabel);

    void firstRunSetup();
    void login();
    void aboutProject();
    void oopDemonstration();

    void adminDashboard();
    void doctorDashboard();
    void patientDashboard();

    void patientManagement();
    void doctorManagement();
    void appointmentManagement();
    void recordManagement();
    void prescriptionManagement();
    void billingManagement();
    void userAccounts();
    void settingsAndData();
    void changePassword();

    void addPatient();
    void viewPatients();
    void searchPatient();
    void sortPatients();
    void addDoctor();
    void viewDoctors();
    void searchDoctor();
    void bookAppointment();
    void viewAppointments();
    void cancelAppointment();
    void addMedicalRecord();
    void viewMedicalRecords();
    void createPrescription();
    void viewPrescriptions();
    void generateBill();
    void viewBills();
    void showReports();
    void addUser();
    void showDataLocation();
    void createBackup();

    int askPatientFilter();  // 0 = all; patient accounts are not asked

    Services s_;
    std::optional<Session> session_;
};

}  // namespace ehc
