#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <direct.h>
#include <io.h>
#include <windows.h>
#else
#include <sys/stat.h>
#include <termios.h>
#include <unistd.h>
#endif

#include "services.cpp"

using namespace std;

namespace ehc {
namespace cli {

struct InputClosed {};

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

    Services(AuthenticationService& a, PatientService& p, DoctorService& d,
             AppointmentService& ap, RecordService& r, PrescriptionService& rx,
             BillingService& b, ReportService& rep, DataService& dat)
        : auth(a), patients(p), doctors(d), appointments(ap), records(r), prescriptions(rx),
          billing(b), reports(rep), data(dat) {}
};

bool stdinIsTerminal() {
#ifdef _WIN32
    return _isatty(0) != 0;
#else
    return isatty(0) != 0;
#endif
}

string trim(const string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

string readLine(const string& prompt) {
    cout << prompt << flush;
    string line;
    if (!getline(cin, line)) throw InputClosed();
    if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
    return line;
}

string readPassword(const string& prompt) {
    if (!stdinIsTerminal()) return readLine(prompt);
    cout << prompt << flush;
    string pw;
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    GetConsoleMode(h, &mode);
    SetConsoleMode(h, mode & ~ENABLE_ECHO_INPUT);
    bool ok = static_cast<bool>(getline(cin, pw));
    SetConsoleMode(h, mode);
#else
    termios oldt;
    tcgetattr(STDIN_FILENO, &oldt);
    termios newt = oldt;
    newt.c_lflag &= ~static_cast<tcflag_t>(ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    bool ok = static_cast<bool>(getline(cin, pw));
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
#endif
    cout << "\n";
    if (!ok) throw InputClosed();
    if (!pw.empty() && pw[pw.size() - 1] == '\r') pw.erase(pw.size() - 1);
    return pw;
}

int readInt(const string& prompt) {
    for (;;) {
        string t = trim(readLine(prompt));
        if (!t.empty()) {
            char* end = NULL;
            long v = strtol(t.c_str(), &end, 10);
            if (*end == '\0' && v >= -2147483647L && v <= 2147483647L)
                return static_cast<int>(v);
        }
        cout << "Please enter a whole number.\n";
    }
}

double readDouble(const string& prompt) {
    for (;;) {
        string t = trim(readLine(prompt));
        if (!t.empty()) {
            char* end = NULL;
            double v = strtod(t.c_str(), &end);
            if (*end == '\0') return v;
        }
        cout << "Please enter a number.\n";
    }
}

Date readDate(const string& prompt) {
    for (;;) {
        istringstream in(readLine(prompt));
        int d = 0, m = 0, y = 0;
        string extra;
        if ((in >> d >> m >> y) && !(in >> extra)) return Date(d, m, y);
        cout << "Please enter the date as: DD MM YYYY\n";
    }
}

void printHeader(const string& title) {
    cout << "\n==============================================================\n"
         << "              E-HEALTHCARE MANAGEMENT SYSTEM\n"
         << "==============================================================\n"
         << "  " << title << "\n"
         << "--------------------------------------------------------------\n";
}

void printWarnings(const vector<string>& warnings) {
    for (size_t i = 0; i < warnings.size(); ++i)
        cout << "[Warning] " << warnings[i] << "\n";
}

void printStatus(const Status& s, const string& okMsg) {
    if (s)
        cout << "\n" << okMsg << "\n";
    else
        cout << "\nError: " << s.message << "\n";
}

template <class T>
void printList(const Result<vector<T> >& res, const char* emptyMsg) {
    if (!res) {
        cout << "\nError: " << res.error() << "\n";
        return;
    }
    printWarnings(res.warnings());
    if (res.value().empty()) {
        cout << "\n" << emptyMsg << "\n";
        return;
    }
    for (size_t i = 0; i < res.value().size(); ++i)
        cout << res.value()[i].describe();
}

bool ensureDirExists(const string& dir) {
    if (dir.empty() || dir == ".") return true;
#ifdef _WIN32
    int rc = _mkdir(dir.c_str());
#else
    int rc = mkdir(dir.c_str(), 0755);
#endif
    return rc == 0 || errno == EEXIST;
}

void handlePatients(Services& svc, const Session& session) {
    for (;;) {
        printHeader("PATIENTS");
        if (isAllowed(session.role, PERM_ADD_PATIENT)) cout << "1. Register Patient\n";
        if (isAllowed(session.role, PERM_VIEW_PATIENTS)) cout << "2. List All Patients\n";
        if (isAllowed(session.role, PERM_SEARCH_PATIENTS)) {
            cout << "3. Find Patient by ID\n";
            cout << "4. Search Patients by Name\n";
        }
        cout << "0. Back\n";

        int ch = readInt("\nChoice: ");
        if (ch == 0) return;
        if (ch == 1 && isAllowed(session.role, PERM_ADD_PATIENT)) {
            int id = readInt("Patient ID       : ");
            string name = readLine("Name             : ");
            int age = readInt("Age              : ");
            string gender = readLine("Gender           : ");
            string phone = readLine("Phone            : ");
            string email = readLine("Email            : ");
            string blood = readLine("Blood Group      : ");
            string issue = readLine("Health Issue     : ");
            string emerg = readLine("Emergency Phone  : ");
            Patient p(id, name, age, gender, phone, email, blood, issue, emerg);
            printStatus(svc.patients.add(session, p), "Patient registered.");
        } else if (ch == 2 && isAllowed(session.role, PERM_VIEW_PATIENTS)) {
            printList(svc.patients.list(session), "No patients found.");
        } else if (ch == 3 && isAllowed(session.role, PERM_SEARCH_PATIENTS)) {
            int id = readInt("Patient ID: ");
            Result<Found<Patient> > r = svc.patients.findById(session, id);
            if (!r) cout << "\nError: " << r.error() << "\n";
            else if (!r.value()) cout << "\nPatient not found.\n";
            else cout << r.value().item.describe();
        } else if (ch == 4 && isAllowed(session.role, PERM_SEARCH_PATIENTS)) {
            string text = readLine("Name contains: ");
            printList(svc.patients.searchByName(session, text), "No matching patients.");
        } else {
            cout << "Invalid choice.\n";
        }
    }
}

void handleDoctors(Services& svc, const Session& session) {
    for (;;) {
        printHeader("DOCTORS");
        if (isAllowed(session.role, PERM_ADD_DOCTOR)) cout << "1. Register Doctor\n";
        if (isAllowed(session.role, PERM_VIEW_DOCTORS)) cout << "2. List All Doctors\n";
        if (isAllowed(session.role, PERM_SEARCH_DOCTORS)) {
            cout << "3. Find Doctor by ID\n";
            cout << "4. Search Doctors by Name\n";
            cout << "5. Search Doctors by Specialization\n";
        }
        cout << "0. Back\n";

        int ch = readInt("\nChoice: ");
        if (ch == 0) return;
        if (ch == 1 && isAllowed(session.role, PERM_ADD_DOCTOR)) {
            int id = readInt("Doctor ID        : ");
            string name = readLine("Name             : ");
            int age = readInt("Age              : ");
            string gender = readLine("Gender           : ");
            string phone = readLine("Phone            : ");
            string email = readLine("Email            : ");
            string spec = readLine("Specialization   : ");
            double fee = readDouble("Consultation Fee : ");
            Doctor d(id, name, age, gender, phone, email, spec, fee);
            printStatus(svc.doctors.add(session, d), "Doctor registered.");
        } else if (ch == 2 && isAllowed(session.role, PERM_VIEW_DOCTORS)) {
            printList(svc.doctors.list(session), "No doctors found.");
        } else if (ch == 3 && isAllowed(session.role, PERM_SEARCH_DOCTORS)) {
            int id = readInt("Doctor ID: ");
            Result<Found<Doctor> > r = svc.doctors.findById(session, id);
            if (!r) cout << "\nError: " << r.error() << "\n";
            else if (!r.value()) cout << "\nDoctor not found.\n";
            else cout << r.value().item.describe();
        } else if (ch == 4 && isAllowed(session.role, PERM_SEARCH_DOCTORS)) {
            string text = readLine("Name contains: ");
            printList(svc.doctors.searchByName(session, text), "No matching doctors.");
        } else if (ch == 5 && isAllowed(session.role, PERM_SEARCH_DOCTORS)) {
            string text = readLine("Specialization contains: ");
            printList(svc.doctors.searchBySpecialization(session, text), "No matching doctors.");
        } else {
            cout << "Invalid choice.\n";
        }
    }
}

void handleAppointments(Services& svc, const Session& session) {
    for (;;) {
        printHeader("APPOINTMENTS");
        if (isAllowed(session.role, PERM_BOOK_APPOINTMENT)) cout << "1. Book Appointment\n";
        if (isAllowed(session.role, PERM_VIEW_APPOINTMENTS)) cout << "2. List Appointments\n";
        if (isAllowed(session.role, PERM_CANCEL_APPOINTMENT)) cout << "3. Cancel Appointment\n";
        cout << "0. Back\n";

        int ch = readInt("\nChoice: ");
        if (ch == 0) return;
        if (ch == 1 && isAllowed(session.role, PERM_BOOK_APPOINTMENT)) {
            int id = readInt("Appointment ID   : ");
            int pid = session.isPatient() ? session.linkedPatientId : readInt("Patient ID       : ");
            int did = readInt("Doctor ID        : ");
            Date dt = readDate("Date (DD MM YYYY): ");
            int hr = readInt("Hour (0-23)      : ");
            string reason = readLine("Reason           : ");
            Appointment a(id, pid, did, dt, hr, reason);
            printStatus(svc.appointments.book(session, a), "Appointment booked.");
        } else if (ch == 2 && isAllowed(session.role, PERM_VIEW_APPOINTMENTS)) {
            printList(svc.appointments.list(session), "No appointments found.");
        } else if (ch == 3 && isAllowed(session.role, PERM_CANCEL_APPOINTMENT)) {
            int id = readInt("Appointment ID to cancel: ");
            printStatus(svc.appointments.cancel(session, id), "Appointment cancelled.");
        } else {
            cout << "Invalid choice.\n";
        }
    }
}

void handleRecords(Services& svc, const Session& session) {
    for (;;) {
        printHeader("MEDICAL RECORDS");
        if (isAllowed(session.role, PERM_ADD_RECORD)) cout << "1. Add Medical Record\n";
        if (isAllowed(session.role, PERM_VIEW_RECORDS)) cout << "2. View Medical Records\n";
        cout << "0. Back\n";

        int ch = readInt("\nChoice: ");
        if (ch == 0) return;
        if (ch == 1 && isAllowed(session.role, PERM_ADD_RECORD)) {
            int id = readInt("Record ID        : ");
            int pid = readInt("Patient ID       : ");
            int did = readInt("Doctor ID        : ");
            Date dt = readDate("Visit Date (DD MM YYYY): ");
            string diag = readLine("Diagnosis        : ");
            string treat = readLine("Treatment        : ");
            string test = readLine("Test Result      : ");
            string notes = readLine("Notes            : ");
            MedicalRecord r(id, pid, did, dt, diag, treat, test, notes);
            printStatus(svc.records.add(session, r), "Medical record saved.");
        } else if (ch == 2 && isAllowed(session.role, PERM_VIEW_RECORDS)) {
            int pid = session.isPatient() ? session.linkedPatientId
                                          : readInt("Patient ID (0 for all): ");
            printList(svc.records.list(session, pid), "No medical records found.");
        } else {
            cout << "Invalid choice.\n";
        }
    }
}

void handlePrescriptions(Services& svc, const Session& session) {
    for (;;) {
        printHeader("PRESCRIPTIONS");
        if (isAllowed(session.role, PERM_CREATE_PRESCRIPTION)) cout << "1. Create Prescription\n";
        if (isAllowed(session.role, PERM_VIEW_PRESCRIPTIONS)) cout << "2. View Prescriptions\n";
        cout << "0. Back\n";

        int ch = readInt("\nChoice: ");
        if (ch == 0) return;
        if (ch == 1 && isAllowed(session.role, PERM_CREATE_PRESCRIPTION)) {
            int id = readInt("Prescription ID  : ");
            int pid = readInt("Patient ID       : ");
            int did = readInt("Doctor ID        : ");
            Date dt = readDate("Date (DD MM YYYY): ");
            string mName = readLine("Medicine Name    : ");
            string dosage = readLine("Dosage           : ");
            string freq = readLine("Frequency        : ");
            int days = readInt("Duration (days)  : ");
            string instr = readLine("Instructions     : ");
            Prescription p(id, pid, did, dt, Medicine(mName, dosage, freq, days), instr);
            printStatus(svc.prescriptions.create(session, p), "Prescription saved.");
        } else if (ch == 2 && isAllowed(session.role, PERM_VIEW_PRESCRIPTIONS)) {
            int pid = session.isPatient() ? session.linkedPatientId
                                          : readInt("Patient ID (0 for all): ");
            printList(svc.prescriptions.list(session, pid), "No prescriptions found.");
        } else {
            cout << "Invalid choice.\n";
        }
    }
}

void handleBilling(Services& svc, const Session& session) {
    for (;;) {
        printHeader("BILLING");
        if (isAllowed(session.role, PERM_GENERATE_BILL)) cout << "1. Generate Bill\n";
        if (isAllowed(session.role, PERM_VIEW_BILLS)) cout << "2. View Bills\n";
        cout << "0. Back\n";

        int ch = readInt("\nChoice: ");
        if (ch == 0) return;
        if (ch == 1 && isAllowed(session.role, PERM_GENERATE_BILL)) {
            int id = readInt("Bill ID          : ");
            int pid = readInt("Patient ID       : ");
            double consult = readDouble("Consultation Fee : ");
            double med = readDouble("Medicine Charge  : ");
            double test = readDouble("Test Charge      : ");
            double room = readDouble("Room Charge      : ");
            double disc = readDouble("Discount         : ");
            double tax = readDouble("Tax (%)          : ");
            Bill input(id, pid, consult, med, test, room, disc, tax);
            Result<Bill> res = svc.billing.generate(session, input);
            if (!res) cout << "\nError: " << res.error() << "\n";
            else cout << "\nBill generated:\n" << res.value().describe();
        } else if (ch == 2 && isAllowed(session.role, PERM_VIEW_BILLS)) {
            int pid = session.isPatient() ? session.linkedPatientId
                                          : readInt("Patient ID (0 for all): ");
            printList(svc.billing.list(session, pid), "No bills found.");
        } else {
            cout << "Invalid choice.\n";
        }
    }
}

void handleReports(Services& svc, const Session& session) {
    printHeader("SYSTEM REPORT");
    Result<SystemReport> r = svc.reports.generate(session);
    if (!r) {
        cout << "Error: " << r.error() << "\n";
        return;
    }
    const SystemReport& rep = r.value();
    printWarnings(rep.warnings);
    cout << "Patients     : " << rep.patients << "\n"
         << "Doctors      : " << rep.doctors << "\n"
         << "Appointments : " << rep.appointments << "\n"
         << "Records      : " << rep.records << "\n"
         << "Prescriptions: " << rep.prescriptions << "\n"
         << "Bills        : " << rep.bills << "\n"
         << "Total Billed : Rs. " << formatMoney(rep.totalBillValue) << "\n";
}

void handleUserAccounts(Services& svc, const Session& session) {
    printHeader("CREATE USER ACCOUNT");
    string username = readLine("Username         : ");
    string pw = readPassword("Password         : ");
    cout << "Role (1=Admin, 2=Doctor, 3=Patient): ";
    int rChoice = readInt("");
    Role role = ROLE_PATIENT;
    if (rChoice == 1) role = ROLE_ADMIN;
    else if (rChoice == 2) role = ROLE_DOCTOR;
    else if (rChoice != 3) {
        cout << "Invalid role.\n";
        return;
    }
    int linkedPid = (role == ROLE_PATIENT) ? readInt("Linked Patient ID: ") : 0;
    printStatus(svc.auth.addUser(session, username, pw, role, linkedPid), "User account created.");
}

void handleSettings(Services& svc, const Session& session) {
    for (;;) {
        printHeader("SETTINGS & DATA");
        if (isAllowed(session.role, PERM_MANAGE_DATA)) {
            cout << "1. Show Data Folder\n";
            cout << "2. Create Backup\n";
        }
        cout << "3. Change My Password\n";
        cout << "0. Back\n";

        int ch = readInt("\nChoice: ");
        if (ch == 0) return;
        if (ch == 1 && isAllowed(session.role, PERM_MANAGE_DATA)) {
            Result<string> loc = svc.data.location(session);
            if (!loc) cout << "\nError: " << loc.error() << "\n";
            else cout << "\nData folder: " << loc.value() << "\n";
        } else if (ch == 2 && isAllowed(session.role, PERM_MANAGE_DATA)) {
            Result<string> b = svc.data.createBackup(session);
            if (!b) cout << "\nError: " << b.error() << "\n";
            else cout << "\nBackup created with prefix: " << b.value() << "\n";
        } else if (ch == 3) {
            string cur = readPassword("Current password : ");
            string nw = readPassword("New password     : ");
            printStatus(svc.auth.changeOwnPassword(session, cur, nw), "Password updated.");
        } else {
            cout << "Invalid choice.\n";
        }
    }
}

void runSession(Services& svc, const Session& session) {
    for (;;) {
        printHeader("DASHBOARD (" + session.username + " - " + roleToString(session.role) + ")");
        cout << "1. Patients\n"
             << "2. Doctors\n"
             << "3. Appointments\n"
             << "4. Medical Records\n"
             << "5. Prescriptions\n"
             << "6. Billing\n";
        if (isAllowed(session.role, PERM_VIEW_REPORTS)) cout << "7. Reports\n";
        if (isAllowed(session.role, PERM_MANAGE_USERS)) cout << "8. Create User Account\n";
        cout << "9. Settings & Data\n"
             << "0. Logout\n";

        int ch = readInt("\nChoice: ");
        switch (ch) {
            case 1: handlePatients(svc, session); break;
            case 2: handleDoctors(svc, session); break;
            case 3: handleAppointments(svc, session); break;
            case 4: handleRecords(svc, session); break;
            case 5: handlePrescriptions(svc, session); break;
            case 6: handleBilling(svc, session); break;
            case 7:
                if (isAllowed(session.role, PERM_VIEW_REPORTS)) handleReports(svc, session);
                else cout << "Access denied.\n";
                break;
            case 8:
                if (isAllowed(session.role, PERM_MANAGE_USERS)) handleUserAccounts(svc, session);
                else cout << "Access denied.\n";
                break;
            case 9: handleSettings(svc, session); break;
            case 0: return;
            default: cout << "Invalid choice.\n";
        }
    }
}

void runFirstTimeSetup(Services& svc) {
    for (;;) {
        Result<bool> needs = svc.auth.needsInitialSetup();
        if (!needs || !needs.value()) return;
        printHeader("FIRST-TIME SETUP");
        cout << "No user accounts exist yet. Create the administrator account.\n";
        string u = readLine("Admin username : ");
        string p1 = readPassword("Password       : ");
        string p2 = readPassword("Repeat password: ");
        if (p1 != p2) {
            cout << "\nPasswords do not match.\n";
            continue;
        }
        Status s = svc.auth.createInitialAdmin(u, p1);
        if (s) {
            cout << "\nAdministrator account created.\n";
            return;
        }
        cout << "\nError: " << s.message << "\n";
    }
}

}  // namespace cli
}  // namespace ehc

int main(int argc, char** argv) {
    string dataDir = "data";
    const char* env = getenv("EHEALTHCARE_DATA_DIR");
    if (env && *env) dataDir = env;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--data-dir") == 0 && i + 1 < argc) {
            dataDir = argv[++i];
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            cout << "E-Healthcare Management System (Console)\n\n"
                 << "Usage: ehealthcare_cli [--data-dir <folder>]\n"
                 << "Defaults to EHEALTHCARE_DATA_DIR or \"data\".\n";
            return 0;
        } else {
            cerr << "Unknown option: " << argv[i] << "\n";
            return 2;
        }
    }

    try {
        if (!ehc::cli::ensureDirExists(dataDir)) {
            cerr << "Cannot create data folder: " << dataDir << "\n";
            return 1;
        }

        ehc::FileStorage storage(dataDir);
        ehc::Status initStatus = storage.initialize();
        if (!initStatus) {
            cerr << "Cannot start: " << initStatus.message << "\n";
            return 1;
        }

        ehc::AuthenticationService auth(storage.users(), storage.patients(), ehc::PasswordHasher());
        ehc::PatientService patients(storage.patients());
        ehc::DoctorService doctors(storage.doctors());
        ehc::AppointmentService appointments(storage.appointments(), storage.patients(),
                                             storage.doctors());
        ehc::RecordService records(storage.records(), storage.patients(), storage.doctors());
        ehc::PrescriptionService prescriptions(storage.prescriptions(), storage.patients(),
                                               storage.doctors());
        ehc::BillingService billing(storage.bills(), storage.patients());
        ehc::ReportService reports(storage.patients(), storage.doctors(), storage.appointments(),
                                   storage.records(), storage.prescriptions(), storage.bills());
        ehc::DataService data(storage);

        ehc::cli::Services svc(auth, patients, doctors, appointments, records, prescriptions,
                               billing, reports, data);

        ehc::cli::runFirstTimeSetup(svc);
        for (;;) {
            ehc::cli::printHeader("MAIN MENU");
            cout << "1. Login\n0. Exit\n";
            int ch = ehc::cli::readInt("\nChoice: ");
            if (ch == 0) break;
            if (ch == 1) {
                string u = ehc::cli::readLine("Username: ");
                string p = ehc::cli::readPassword("Password: ");
                ehc::Result<ehc::Session> s = svc.auth.login(u, p);
                if (!s) cout << "\nError: " << s.error() << "\n";
                else ehc::cli::runSession(svc, s.value());
            } else {
                cout << "Invalid choice.\n";
            }
        }
        cout << "\nProject closed successfully.\n";
        return 0;
    } catch (const ehc::cli::InputClosed&) {
        cout << "\nInput closed. Goodbye.\n";
        return 0;
    } catch (const exception& e) {
        cerr << "Unexpected error: " << e.what() << "\n";
        return 1;
    }
}
