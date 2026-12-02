#include "ui/ConsoleApp.h"

#include <iostream>
#include <memory>

#include "domain/Format.h"
#include "ui/Console.h"

namespace ehc {

using namespace console;

namespace {

void printWarnings(const std::vector<std::string>& warnings) {
    if (warnings.empty()) return;
    std::cout << "\nWARNING: " << warnings.size()
              << " stored row(s) could not be read and are not shown (the file is unchanged):\n";
    for (const auto& w : warnings) std::cout << "  - " << w << "\n";
}

void printStatus(const Status& s, const std::string& successMessage) {
    if (s.ok) std::cout << "\n" << successMessage;
    else std::cout << "\nERROR: " << s.message;
}

template <class T>
void showItems(const Result<std::vector<T>>& r, const std::string& emptyMessage,
               const std::string& totalLabel, bool withDivider) {
    if (!r) {
        std::cout << "\nERROR: " << r.error();
        return;
    }
    for (const auto& item : r.value()) {
        std::cout << item.describe();
        if (withDivider) std::cout << "\n" << divider() << "\n";
    }
    if (r.value().empty()) std::cout << "\n" << emptyMessage;
    else if (!totalLabel.empty()) std::cout << "\n" << totalLabel << r.value().size() << "\n";
    printWarnings(r.warnings());
}

}  // namespace

// ------------------------------------------------------------------ menus

void ConsoleApp::runMenu(const std::string& title, const std::vector<MenuItem>& items,
                         const std::string& exitLabel) {
    for (;;) {
        header(title);
        for (std::size_t i = 0; i < items.size(); ++i)
            std::cout << (i + 1) << ". " << items[i].label << "\n";
        std::cout << "0. " << exitLabel << "\n";

        int choice = readChoice();
        if (choice == 0) return;
        if (choice >= 1 && choice <= static_cast<int>(items.size())) {
            items[choice - 1].action();
        } else {
            std::cout << "\nInvalid choice.";
            pause();
        }
    }
}

int ConsoleApp::run() {
    header("MAIN MENU");
    std::cout << "\n  COURSE PROJECT - C++17 (console, file storage)\n";

    firstRunSetup();

    runMenu("MAIN MENU",
            {{"Login", [this] { login(); }}, {"About Project", [this] { aboutProject(); }}},
            "Exit");

    clearScreen();
    std::cout << "\n==============================================================\n"
              << "        THANK YOU FOR USING E-HEALTHCARE SYSTEM\n"
              << "==============================================================\n"
              << "\nProject closed successfully.\n";
    return 0;
}

void ConsoleApp::firstRunSetup() {
    auto needs = s_.auth.needsInitialSetup();
    if (!needs) {
        std::cout << "\nERROR: " << needs.error() << "\n";
        return;
    }
    if (!needs.value()) return;

    header("FIRST-TIME SETUP");
    std::cout << "No user accounts exist yet. Create the administrator account.\n"
              << "(There are no built-in default logins.)\n\n";
    for (;;) {
        std::string user = readLine("Admin username : ");
        std::string pw1 = readPassword("Password       : ");
        std::string pw2 = readPassword("Repeat password: ");
        if (pw1 != pw2) {
            std::cout << "\nERROR: The passwords do not match. Try again.\n\n";
            continue;
        }
        Status s = s_.auth.createInitialAdmin(user, pw1);
        if (s.ok) {
            std::cout << "\nAdministrator account created.";
            pause();
            return;
        }
        std::cout << "\nERROR: " << s.message << "\n\n";
    }
}

void ConsoleApp::login() {
    header("SECURE LOGIN");
    std::string user = readLine("Username: ");
    std::string pw = readPassword("Password: ");

    auto result = s_.auth.login(user, pw);
    if (!result) {
        std::cout << "\n" << result.error();
        pause();
        return;
    }
    session_ = result.value();
    switch (session_->role) {
        case Role::Admin: adminDashboard(); break;
        case Role::Doctor: doctorDashboard(); break;
        case Role::Patient: patientDashboard(); break;
    }
    session_.reset();  // logout
}

void ConsoleApp::adminDashboard() {
    runMenu("ADMINISTRATOR DASHBOARD",
            {{"Patient Management", [this] { patientManagement(); }},
             {"Doctor Management", [this] { doctorManagement(); }},
             {"Appointment Management", [this] { appointmentManagement(); }},
             {"Medical Records", [this] { recordManagement(); }},
             {"Prescription Management", [this] { prescriptionManagement(); }},
             {"Billing Management", [this] { billingManagement(); }},
             {"System Reports", [this] { showReports(); }},
             {"OOP Demonstration", [this] { oopDemonstration(); }},
             {"User Accounts", [this] { userAccounts(); }},
             {"Settings & Data", [this] { settingsAndData(); }},
             {"Change My Password", [this] { changePassword(); }}},
            "Logout");
}

void ConsoleApp::doctorDashboard() {
    runMenu("DOCTOR DASHBOARD",
            {{"View Patients", [this] { viewPatients(); }},
             {"View Appointments", [this] { viewAppointments(); }},
             {"Add Medical Record", [this] { addMedicalRecord(); }},
             {"Create Prescription", [this] { createPrescription(); }},
             {"View Medical Records", [this] { viewMedicalRecords(); }},
             {"View Prescriptions", [this] { viewPrescriptions(); }},
             {"Change My Password", [this] { changePassword(); }}},
            "Logout");
}

void ConsoleApp::patientDashboard() {
    runMenu("PATIENT DASHBOARD",
            {{"Book Appointment", [this] { bookAppointment(); }},
             {"View Appointments", [this] { viewAppointments(); }},
             {"View Medical Records", [this] { viewMedicalRecords(); }},
             {"View Prescriptions", [this] { viewPrescriptions(); }},
             {"View Bills", [this] { viewBills(); }},
             {"Change My Password", [this] { changePassword(); }}},
            "Logout");
}

void ConsoleApp::patientManagement() {
    runMenu("PATIENT MANAGEMENT",
            {{"Add Patient", [this] { addPatient(); }},
             {"View All Patients", [this] { viewPatients(); }},
             {"Search Patient", [this] { searchPatient(); }},
             {"Sort Patients by ID", [this] { sortPatients(); }}},
            "Back");
}

void ConsoleApp::doctorManagement() {
    runMenu("DOCTOR MANAGEMENT",
            {{"Add Doctor", [this] { addDoctor(); }},
             {"View All Doctors", [this] { viewDoctors(); }},
             {"Search Doctor", [this] { searchDoctor(); }}},
            "Back");
}

void ConsoleApp::appointmentManagement() {
    runMenu("APPOINTMENT MANAGEMENT",
            {{"Book Appointment", [this] { bookAppointment(); }},
             {"View Appointments", [this] { viewAppointments(); }},
             {"Cancel Appointment", [this] { cancelAppointment(); }}},
            "Back");
}

void ConsoleApp::recordManagement() {
    runMenu("MEDICAL RECORD MANAGEMENT",
            {{"Add Medical Record", [this] { addMedicalRecord(); }},
             {"View Medical Records", [this] { viewMedicalRecords(); }}},
            "Back");
}

void ConsoleApp::prescriptionManagement() {
    runMenu("PRESCRIPTION MANAGEMENT",
            {{"Create Prescription", [this] { createPrescription(); }},
             {"View Prescriptions", [this] { viewPrescriptions(); }}},
            "Back");
}

void ConsoleApp::billingManagement() {
    runMenu("BILLING MANAGEMENT",
            {{"Generate Bill", [this] { generateBill(); }},
             {"View Bills", [this] { viewBills(); }}},
            "Back");
}

void ConsoleApp::userAccounts() {
    runMenu("USER ACCOUNTS", {{"Add User Account", [this] { addUser(); }}}, "Back");
}

void ConsoleApp::settingsAndData() {
    runMenu("SETTINGS & DATA",
            {{"Show Data Location", [this] { showDataLocation(); }},
             {"Create Backup", [this] { createBackup(); }}},
            "Back");
}

// --------------------------------------------------------------- patients

void ConsoleApp::addPatient() {
    header("PATIENT REGISTRATION");
    int id = readInt("ID           : ");
    std::string name = readLine("Name         : ");
    int age = readInt("Age          : ");
    std::string gender = readLine("Gender       : ");
    std::string phone = readLine("Phone        : ");
    std::string email = readLine("Email        : ");
    std::string blood = readLine("Blood Group  : ");
    std::string problem = readLine("Health Issue : ");
    std::string emergency = readLine("Emergency No.: ");

    Patient p(id, name, age, gender, phone, email, blood, problem, emergency);
    printStatus(s_.patients.add(*session_, p), "Patient registered successfully!");
    pause();
}

void ConsoleApp::viewPatients() {
    header("ALL PATIENTS");
    showItems(s_.patients.list(*session_), "No patient records found.\n", "Total Patients: ", true);
    pause();
}

void ConsoleApp::searchPatient() {
    header("SEARCH PATIENT");
    std::cout << "1. Search by ID\n2. Search by Name\n";
    int choice = readInt("\nChoice: ");

    if (choice == 1) {
        int id = readInt("Patient ID: ");
        auto r = s_.patients.findById(*session_, id);
        if (!r) std::cout << "\nERROR: " << r.error();
        else if (!r.value()) std::cout << "\nPatient not found.";
        else std::cout << r.value()->describe();
    } else if (choice == 2) {
        std::string key = readLine("Name: ");
        auto r = s_.patients.searchByName(*session_, key);
        if (r && r.value().empty()) std::cout << "\nPatient not found.";
        else showItems(r, "", "", true);
    } else {
        std::cout << "\nInvalid choice.";
    }
    pause();
}

void ConsoleApp::sortPatients() {
    header("PATIENTS SORTED BY ID");
    showItems(s_.patients.sortedById(*session_), "No patients found.", "", true);
    pause();
}

// ---------------------------------------------------------------- doctors

void ConsoleApp::addDoctor() {
    header("DOCTOR REGISTRATION");
    int id = readInt("ID           : ");
    std::string name = readLine("Name         : ");
    int age = readInt("Age          : ");
    std::string gender = readLine("Gender       : ");
    std::string phone = readLine("Phone        : ");
    std::string email = readLine("Email        : ");
    std::string spec = readLine("Specialization: ");
    double fee = readDouble("Consultation Fee: Rs. ");

    Doctor d(id, name, age, gender, phone, email, spec, fee);
    printStatus(s_.doctors.add(*session_, d), "Doctor registered successfully!");
    pause();
}

void ConsoleApp::viewDoctors() {
    header("ALL DOCTORS");
    showItems(s_.doctors.list(*session_), "No doctor records found.", "Total Doctors: ", true);
    pause();
}

void ConsoleApp::searchDoctor() {
    header("SEARCH DOCTOR");
    std::cout << "1. Search by ID\n2. Search by Name\n3. Search by Specialization\n";
    int choice = readInt("\nChoice: ");

    if (choice == 1) {
        int id = readInt("Doctor ID: ");
        auto r = s_.doctors.findById(*session_, id);
        if (!r) std::cout << "\nERROR: " << r.error();
        else if (!r.value()) std::cout << "\nDoctor not found.";
        else std::cout << r.value()->describe();
    } else if (choice == 2 || choice == 3) {
        std::string key = readLine("Search Text: ");
        auto r = choice == 2 ? s_.doctors.searchByName(*session_, key)
                             : s_.doctors.searchBySpecialization(*session_, key);
        if (r && r.value().empty()) std::cout << "\nDoctor not found.";
        else showItems(r, "", "", true);
    } else {
        std::cout << "\nInvalid choice.";
    }
    pause();
}

// ----------------------------------------------------------- appointments

void ConsoleApp::bookAppointment() {
    header("BOOK APPOINTMENT");
    int id = readInt("Appointment ID: ");
    int patientId;
    if (session_->isPatient()) {
        patientId = session_->linkedPatientId;  // patients book only for themselves
        std::cout << "Patient ID    : " << patientId << " (your record)\n";
    } else {
        patientId = readInt("Patient ID    : ");
    }
    int doctorId = readInt("Doctor ID     : ");
    std::cout << "\n";
    Date date = readDate("Date (DD MM YYYY): ");
    int hour = readInt("Time Hour (0-23): ");
    std::string reason = readLine("Reason        : ");

    Appointment a(id, patientId, doctorId, date, hour, reason);
    printStatus(s_.appointments.book(*session_, a), "Appointment booked successfully!");
    pause();
}

void ConsoleApp::viewAppointments() {
    header("ALL APPOINTMENTS");
    showItems(s_.appointments.list(*session_), "No appointments found.", "", true);
    pause();
}

void ConsoleApp::cancelAppointment() {
    header("CANCEL APPOINTMENT");
    int id = readInt("Appointment ID: ");
    printStatus(s_.appointments.cancel(*session_, id), "Appointment cancelled successfully.");
    pause();
}

// ------------------------------------------------------- records & rx

int ConsoleApp::askPatientFilter() {
    if (session_->isPatient()) return session_->linkedPatientId;
    return readInt("Patient ID (0 = all): ");
}

void ConsoleApp::addMedicalRecord() {
    header("MEDICAL RECORD");
    int id = readInt("Record ID : ");
    int patientId = readInt("Patient ID: ");
    int doctorId = readInt("Doctor ID : ");
    std::cout << "\n";
    Date date = readDate("Date (DD MM YYYY): ");
    std::string diagnosis = readLine("Diagnosis : ");
    std::string treatment = readLine("Treatment : ");
    std::string test = readLine("Test Result: ");
    std::string notes = readLine("Doctor Notes: ");

    MedicalRecord r(id, patientId, doctorId, date, diagnosis, treatment, test, notes);
    printStatus(s_.records.add(*session_, r), "Medical record saved successfully!");
    pause();
}

void ConsoleApp::viewMedicalRecords() {
    header("MEDICAL RECORDS");
    int patientId = askPatientFilter();
    showItems(s_.records.list(*session_, patientId), "No medical records found.", "", true);
    pause();
}

void ConsoleApp::createPrescription() {
    header("CREATE PRESCRIPTION");
    int id = readInt("Prescription ID: ");
    int patientId = readInt("Patient ID     : ");
    int doctorId = readInt("Doctor ID      : ");
    std::cout << "\n";
    Date date = readDate("Date (DD MM YYYY): ");

    std::cout << "\nMedicine Details\n" << divider() << "\n";
    std::string medName = readLine("Medicine Name: ");
    std::string dosage = readLine("Dosage       : ");
    std::string frequency = readLine("Frequency    : ");
    int days = readInt("Duration Days: ");
    std::string instructions = readLine("Instructions   : ");

    Prescription p(id, patientId, doctorId, date, Medicine(medName, dosage, frequency, days),
                   instructions);
    printStatus(s_.prescriptions.create(*session_, p), "Prescription created successfully!");
    pause();
}

void ConsoleApp::viewPrescriptions() {
    header("PRESCRIPTIONS");
    int patientId = askPatientFilter();
    showItems(s_.prescriptions.list(*session_, patientId), "No prescriptions found.", "", true);
    pause();
}

// ---------------------------------------------------------------- billing

void ConsoleApp::generateBill() {
    header("GENERATE BILL");
    int id = readInt("Bill ID          : ");
    int patientId = readInt("Patient ID       : ");
    double consultation = readDouble("Consultation     : Rs. ");
    double medicine = readDouble("Medicine         : Rs. ");
    double tests = readDouble("Tests            : Rs. ");
    double room = readDouble("Room Charges     : Rs. ");
    double discount = readDouble("Discount         : Rs. ");
    double tax = readDouble("Tax (%)          : ");

    Bill input(id, patientId, consultation, medicine, tests, room, discount, tax);
    auto r = s_.billing.generate(*session_, input);
    if (!r) {
        std::cout << "\nERROR: " << r.error();
    } else {
        std::cout << "\nBill generated successfully.\n" << r.value().describe() << "\n"
                  << billTotalViaFriend(r.value()) << "\n";
    }
    pause();
}

void ConsoleApp::viewBills() {
    header("BILLING RECORDS");
    int patientId = askPatientFilter();
    showItems(s_.billing.list(*session_, patientId), "No billing records found.", "", false);
    pause();
}

// ---------------------------------------------------------------- reports

void ConsoleApp::showReports() {
    header("SYSTEM REPORT");
    auto r = s_.reports.generate(*session_);
    if (!r) {
        std::cout << "\nERROR: " << r.error();
    } else {
        const SystemReport& rep = r.value();
        std::cout << "\n================ SYSTEM STATISTICS ================\n"
                  << "Patients              : " << rep.patients << "\n"
                  << "Doctors               : " << rep.doctors << "\n"
                  << "Appointments          : " << rep.appointments << "\n"
                  << "Medical Records       : " << rep.records << "\n"
                  << "Prescriptions         : " << rep.prescriptions << "\n"
                  << "Bills                 : " << rep.bills << "\n"
                  << "Total Bill Value      : Rs. " << formatMoney(rep.totalBillValue) << "\n"
                  << "====================================================\n";
        printWarnings(rep.warnings);
    }
    pause();
}

// ---------------------------------------------- accounts, settings, data

void ConsoleApp::addUser() {
    header("ADD USER ACCOUNT");
    std::cout << "Roles: 1 = Administrator, 2 = Doctor, 3 = Patient\n";
    int roleChoice = readInt("Role: ");
    Role role;
    if (roleChoice == 1) role = Role::Admin;
    else if (roleChoice == 2) role = Role::Doctor;
    else if (roleChoice == 3) role = Role::Patient;
    else {
        std::cout << "\nInvalid role.";
        pause();
        return;
    }
    int linked = 0;
    if (role == Role::Patient) linked = readInt("Patient ID this login belongs to: ");

    std::string user = readLine("Username: ");
    std::string pw1 = readPassword("Password: ");
    std::string pw2 = readPassword("Repeat password: ");
    if (pw1 != pw2) {
        std::cout << "\nERROR: The passwords do not match.";
    } else {
        printStatus(s_.auth.addUser(*session_, user, pw1, role, linked), "User account created.");
    }
    pause();
}

void ConsoleApp::changePassword() {
    header("CHANGE PASSWORD");
    std::string current = readPassword("Current password: ");
    std::string next = readPassword("New password    : ");
    std::string again = readPassword("Repeat new      : ");
    if (next != again) std::cout << "\nERROR: The new passwords do not match.";
    else printStatus(s_.auth.changeOwnPassword(*session_, current, next), "Password changed.");
    pause();
}

void ConsoleApp::showDataLocation() {
    header("DATA LOCATION");
    auto r = s_.data.location(*session_);
    if (r) std::cout << "\nData files are stored in:\n  " << r.value() << "\n";
    else std::cout << "\nERROR: " << r.error();
    pause();
}

void ConsoleApp::createBackup() {
    header("CREATE BACKUP");
    std::cout << "This copies all data files into a new time-stamped folder.\n"
              << "Existing data is not changed.\n";
    std::string answer = readLine("\nContinue? (y/n): ");
    if (answer != "y" && answer != "Y") {
        std::cout << "\nBackup cancelled.";
    } else {
        auto r = s_.data.createBackup(*session_);
        if (r) std::cout << "\nBackup created:\n  " << r.value() << "\n";
        else std::cout << "\nERROR: " << r.error();
    }
    pause();
}

// ------------------------------------------------------------ info screens

void ConsoleApp::oopDemonstration() {
    header("OOP CONCEPTS USED");
    std::cout
        << "\n1. CLASS & OBJECT\n   Patient, Doctor, Appointment, Bill, etc.\n"
        << "\n2. ENCAPSULATION\n   Data members are private; they are read through getters.\n"
        << "\n3. INHERITANCE\n   Patient, Doctor and Receptionist inherit Person.\n"
        << "\n4. ABSTRACTION\n   Person is an abstract base class (pure virtual describe()).\n"
        << "\n5. POLYMORPHISM\n   Person::describe() is virtual; each subclass overrides it.\n"
        << "\n6. CONSTRUCTOR\n   Classes initialise their data through constructors.\n"
        << "\n7. COPY CONSTRUCTOR\n   Members are std::string/Date, so the compiler-generated\n"
        << "   copy constructor is correct (the \"rule of zero\"). The hand-written\n"
        << "   strcpy copy constructors of the old version are no longer needed.\n"
        << "\n8. DESTRUCTOR\n   Person has a virtual destructor; other classes release their\n"
        << "   resources automatically (RAII).\n"
        << "\n9. OPERATOR OVERLOADING\n   Date uses == and !=; Bill uses >.\n"
        << "\n10. FRIEND FUNCTION\n    billTotalViaFriend() accesses Bill's private total.\n"
        << "    " << billTotalViaFriend(Bill(0, 0, 100, 0, 0, 0, 0, 10)) << "  (sample bill)\n"
        << "\n11. TEMPLATE\n    " << describeValue(123)
        << "\n12. COMPOSITION\n    Prescription contains a Medicine object.\n"
        << "\n13. FILE HANDLING\n    Records are stored in text .dat files, accessed only through\n"
        << "    repository classes (the UI and services never touch the files).\n";
    pause();
}

void ConsoleApp::aboutProject() {
    header("ABOUT THE COURSE PROJECT");
    std::cout
        << "\nPROJECT TITLE\nE-Healthcare Management System\n"
        << "\nPROJECT OBJECTIVE\nTo develop a computerized healthcare management\n"
        << "system that organizes patient information, doctors,\n"
        << "appointments, medical records, prescriptions and billing.\n"
        << "\nTECHNOLOGY\nLanguage       : C++17\nInterface      : Console / Menu Driven\n"
        << "Storage        : File Handling (.dat files)\n"
        << "Structure      : Domain / Repositories / Services / Console UI\n"
        << "\nMODULES\nPatient Management\nDoctor Management\nAppointment Management\n"
        << "Medical Records\nPrescription Management\nBilling\nReports\nAuthentication\n"
        << "\nNOTE\nThis program is developed for academic demonstration.\n";
    pause();
}

}  // namespace ehc
