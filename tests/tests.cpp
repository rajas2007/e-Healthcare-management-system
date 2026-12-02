// Dependency-free tests. Run with: ctest  (or ./ehc_tests)
#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>

#include "domain/Format.h"
#include "repositories/file/FileStorage.h"
#include "repositories/file/FileTable.h"
#include "services/AppointmentService.h"
#include "services/AuthenticationService.h"
#include "services/BillingService.h"
#include "services/DoctorService.h"
#include "services/PatientService.h"
#include "services/RecordService.h"
#include "services/ReportService.h"
#include "services/Validation.h"

using namespace ehc;
namespace fs = std::filesystem;

static int g_checks = 0, g_failures = 0;
static std::string g_current;

#define CHECK(cond)                                                                      \
    do {                                                                                 \
        ++g_checks;                                                                      \
        if (!(cond)) {                                                                   \
            ++g_failures;                                                                \
            std::cout << "  FAIL [" << g_current << "] line " << __LINE__ << ": " #cond "\n"; \
        }                                                                                \
    } while (0)

// ---------------------------------------------------------------- fixture
struct Fixture {
    fs::path dir;
    std::unique_ptr<FileStorage> storage;

    Fixture() {
        static int n = 0;
        auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        dir = fs::temp_directory_path() / ("ehc-test-" + std::to_string(stamp) + "-" + std::to_string(++n));
        fs::remove_all(dir);
        reopen();
    }
    ~Fixture() { std::error_code ec; fs::remove_all(dir, ec); }

    void reopen() {  // simulates closing and restarting the program
        storage = std::make_unique<FileStorage>(dir);
        CHECK(storage->initialize().ok);
    }
    void writeFile(const std::string& name, const std::string& text) {
        std::ofstream(dir / name, std::ios::trunc | std::ios::binary) << text;
    }
    std::string readFile(const std::string& name) {
        std::ifstream in(dir / name, std::ios::binary);
        std::stringstream ss;
        ss << in.rdbuf();
        return ss.str();
    }
};

static const Session kAdmin{"admin", Role::Admin, 0};
static const Session kDoctor{"doc", Role::Doctor, 0};
static Session patientSession(int id) { return Session{"pat", Role::Patient, id}; }

static Patient makePatient(int id, const std::string& name = "Asha Rao") {
    return Patient(id, name, 30, "F", "9876543210", "a@b.com", "A+", "Fever", "9000000000");
}
static Doctor makeDoctor(int id) {
    return Doctor(id, "Dr. Mehta", 45, "M", "9123456780", "m@x.org", "Cardiology", 500);
}
static Appointment makeAppt(int id, int pid, int did, int hour = 10) {
    return Appointment(id, pid, did, Date(5, 3, 2026), hour, "Checkup");
}

// ------------------------------------------------------------------ tests
static void testDate() {
    CHECK(Date(29, 2, 2024).isValid());
    CHECK(!Date(29, 2, 2023).isValid());
    CHECK(!Date(31, 4, 2026).isValid());
    CHECK(!Date(1, 13, 2026).isValid());
    CHECK(!Date(0, 1, 2026).isValid());
    CHECK(Date(1, 1, 2026) == Date());
    CHECK(Date(5, 3, 2026).toString() == "5/3/2026");
}

static void testBillFormula() {
    // Same formula as the original: (500+200+300+1000-100) = 1900; +10% = 2090
    Bill b(1, 1, 500, 200, 300, 1000, 100, 10);
    CHECK(std::abs(b.total() - 2090.0) < 1e-9);
    Bill negative(2, 1, 100, 0, 0, 0, 500, 18);  // discount larger than charges
    CHECK(negative.total() == 0.0);
    CHECK(b > negative);
    CHECK(billTotalViaFriend(b) == "Friend Function Access -> Total: Rs. 2090.00");
    CHECK(formatMoney(1234.5) == "1234.50");
}

static void testValidation() {
    CHECK(validate(makePatient(1)).ok);
    CHECK(!validate(makePatient(0)).ok);                       // id must be positive
    CHECK(!validate(makePatient(1, "")).ok);                   // name required
    CHECK(!validate(makePatient(1, "A|B")).ok);                // delimiter would corrupt the file
    CHECK(!validate(makePatient(1, std::string(50, 'x'))).ok); // longer than the legacy buffer
    CHECK(!validate(Patient(1, "A", 200, "", "", "", "", "", "")).ok);
    CHECK(!validate(Patient(1, "A", 20, "", "12ab", "", "", "", "")).ok);
    CHECK(!validate(Patient(1, "A", 20, "", "", "not-an-email", "", "", "")).ok);
    CHECK(!validate(makeAppt(1, 1, 1, 24)).ok);                // hour 0-23
    CHECK(!validate(Appointment(1, 1, 1, Date(31, 2, 2026), 9, "")).ok);
    CHECK(!validate(Bill(1, 1, -5, 0, 0, 0, 0, 0)).ok);        // negative amount
    CHECK(!validate(Bill(1, 1, 5, 0, 0, 0, 0, 101)).ok);       // tax > 100%
    CHECK(!validate(Doctor(1, "D", 40, "", "", "", "", 10)).ok);  // specialization required
    CHECK(validateUsername("ab").ok == false);
    CHECK(validateUsername("good.user-1").ok);
    CHECK(!validatePassword("short").ok);
}

static void testFieldSplitting() {
    auto f = splitFields("1|Name|||x|");
    CHECK(f.size() == 6);  // empty fields are kept (strtok in the original dropped them)
    CHECK(f[2].empty() && f[3].empty() && f[4] == "x" && f[5].empty());
    CHECK(joinFields(f) == "1|Name|||x|");
    int i = 0; double d = 0;
    CHECK(parseInt("42", i) && i == 42);
    CHECK(!parseInt("42x", i) && !parseInt("", i));
    CHECK(parseDouble("1500", d) && d == 1500.0);
    CHECK(!parseDouble("abc", d));
}

static void testPatientPersistence() {
    Fixture fx;
    PatientService svc(fx.storage->patients());
    CHECK(svc.add(kAdmin, makePatient(2, "Zed")).ok);
    CHECK(svc.add(kAdmin, makePatient(1, "Amy")).ok);
    Status dup = svc.add(kAdmin, makePatient(1, "Other"));
    CHECK(!dup.ok && dup.message == "Patient ID already exists.");

    fx.reopen();  // data must survive a restart
    PatientService again(fx.storage->patients());
    auto all = again.list(kAdmin);
    CHECK(all.ok() && all.value().size() == 2);
    auto sorted = again.sortedById(kAdmin);
    CHECK(sorted.ok() && sorted.value()[0].id() == 1 && sorted.value()[1].id() == 2);
    auto byName = again.searchByName(kAdmin, "Zed");
    CHECK(byName.ok() && byName.value().size() == 1);
    auto none = again.searchByName(kAdmin, "zed");  // case-sensitive like the original
    CHECK(none.ok() && none.value().empty());
    auto byId = again.findById(kAdmin, 2);
    CHECK(byId.ok() && byId.value() && byId.value()->name() == "Zed");
}

static void testLegacyFiles() {
    Fixture fx;
    // Rows written by the original program, incl. empty phone/email fields,
    // plus one malformed row.
    fx.writeFile("patients.dat",
                 "1|Ravi Kumar|40|M|||B+|Cough|9999999999\n"
                 "this is not a record\n"
                 "2|Sita|25|F|123|s@x.com|O-|None|111\n");
    PatientService svc(fx.storage->patients());
    auto all = svc.list(kAdmin);
    CHECK(all.ok());
    CHECK(all.value().size() == 2);
    CHECK(all.warnings().size() == 1);  // reported, not silently dropped
    CHECK(all.value()[0].phone().empty() && all.value()[0].bloodGroup() == "B+");  // no field shift

    // Legacy prescription row (no medicine columns) still loads.
    fx.writeFile("prescriptions.dat", "7|1|3|4|5|2026|Take after meals\n");
    PrescriptionService rx(fx.storage->prescriptions(), fx.storage->patients(), fx.storage->doctors());
    auto list = rx.list(kAdmin, 0);
    CHECK(list.ok() && list.value().size() == 1 && list.value()[0].medicine().name().empty());

    // Legacy bill row (10 fields, float formatting like "1234.5").
    fx.writeFile("bills.dat", "1|1|500|200|300|1000|100|10|2090|UNPAID\n");
    BillingService billing(fx.storage->bills(), fx.storage->patients());
    auto bills = billing.list(kAdmin, 0);
    CHECK(bills.ok() && bills.value().size() == 1 && bills.value()[0].total() == 2090.0);
}

static void testAppointments() {
    Fixture fx;
    PatientService patients(fx.storage->patients());
    DoctorService doctors(fx.storage->doctors());
    AppointmentService appts(fx.storage->appointments(), fx.storage->patients(), fx.storage->doctors());

    CHECK(patients.add(kAdmin, makePatient(1)).ok);
    CHECK(doctors.add(kAdmin, makeDoctor(10)).ok);

    CHECK(appts.book(kAdmin, makeAppt(1, 1, 10)).ok);
    Status conflict = appts.book(kAdmin, makeAppt(2, 1, 10));  // same doctor, date, hour
    CHECK(!conflict.ok && conflict.message == "Doctor is already booked at this time.");
    CHECK(appts.book(kAdmin, makeAppt(3, 1, 10, 11)).ok);       // another hour is fine
    Status noPat = appts.book(kAdmin, makeAppt(4, 99, 10, 12));
    CHECK(!noPat.ok && noPat.message == "Patient does not exist.");
    Status noDoc = appts.book(kAdmin, makeAppt(5, 1, 99, 12));
    CHECK(!noDoc.ok && noDoc.message == "Doctor does not exist.");
    CHECK(!appts.book(kAdmin, makeAppt(1, 1, 10, 15)).ok);      // duplicate appointment id

    CHECK(appts.cancel(kAdmin, 1).ok);
    auto list = appts.list(kAdmin);
    CHECK(list.ok() && list.value().size() == 2 && list.value()[0].isCancelled());
    Status missing = appts.cancel(kAdmin, 777);
    CHECK(!missing.ok && missing.message == "Appointment not found.");
}

static void testCancelKeepsMoreThan200Records() {
    // The original cancelAppointment() kept only the first 200 appointments and
    // wrote the file back, silently deleting the rest.
    Fixture fx;
    PatientService(fx.storage->patients()).add(kAdmin, makePatient(1));
    DoctorService(fx.storage->doctors()).add(kAdmin, makeDoctor(10));
    AppointmentService appts(fx.storage->appointments(), fx.storage->patients(), fx.storage->doctors());
    for (int i = 1; i <= 250; ++i)
        CHECK(fx.storage->appointments().add(Appointment(i, 1, 10, Date(1 + i % 28, 1 + i % 12, 2026), i % 24, "x")).ok);
    fx.writeFile("appointments.dat", fx.readFile("appointments.dat") + "garbage row\n");
    CHECK(appts.cancel(kAdmin, 250).ok);
    auto list = appts.list(kAdmin);
    CHECK(list.ok() && list.value().size() == 250);
    CHECK(list.value().back().isCancelled());
    CHECK(fx.readFile("appointments.dat").find("garbage row") != std::string::npos);  // unreadable row kept
}

static void testRolesAreEnforcedInServices() {
    Fixture fx;
    PatientService patients(fx.storage->patients());
    DoctorService doctors(fx.storage->doctors());
    BillingService billing(fx.storage->bills(), fx.storage->patients());
    ReportService reports(fx.storage->patients(), fx.storage->doctors(), fx.storage->appointments(),
                          fx.storage->records(), fx.storage->prescriptions(), fx.storage->bills());
    DataService data(*fx.storage);

    CHECK(!patients.add(kDoctor, makePatient(1)).ok);               // doctors cannot add patients
    CHECK(patients.add(kAdmin, makePatient(1)).ok);
    CHECK(patients.list(kDoctor).ok());                             // but can view them
    CHECK(!patients.sortedById(kDoctor).ok());                      // search/sort is admin-only (as before)
    CHECK(!patients.list(patientSession(1)).ok());                  // patients cannot list patients
    CHECK(!doctors.add(kDoctor, makeDoctor(1)).ok);
    CHECK(!billing.generate(kDoctor, Bill(1, 1, 1, 0, 0, 0, 0, 0)).ok());
    CHECK(!billing.list(kDoctor, 0).ok());
    CHECK(!reports.generate(kDoctor).ok());
    CHECK(!data.createBackup(kDoctor).ok());
    CHECK(!data.location(patientSession(1)).ok());
    CHECK(isAllowed(Role::Patient, Permission::ViewBills));
    CHECK(!isAllowed(Role::Patient, Permission::AddPatient));
}

static void testPatientSeesOnlyOwnData() {
    Fixture fx;
    PatientService patients(fx.storage->patients());
    DoctorService doctors(fx.storage->doctors());
    CHECK(patients.add(kAdmin, makePatient(1)).ok);
    CHECK(patients.add(kAdmin, makePatient(2, "Other Person")).ok);
    CHECK(doctors.add(kAdmin, makeDoctor(10)).ok);

    AppointmentService appts(fx.storage->appointments(), fx.storage->patients(), fx.storage->doctors());
    RecordService records(fx.storage->records(), fx.storage->patients(), fx.storage->doctors());
    PrescriptionService rx(fx.storage->prescriptions(), fx.storage->patients(), fx.storage->doctors());
    BillingService billing(fx.storage->bills(), fx.storage->patients());

    Session p1 = patientSession(1);
    CHECK(appts.book(p1, makeAppt(1, 1, 10)).ok);
    Status forOther = appts.book(p1, makeAppt(2, 2, 10, 11));  // booking for someone else
    CHECK(!forOther.ok);
    CHECK(appts.book(kAdmin, makeAppt(3, 2, 10, 12)).ok);
    CHECK(appts.list(p1).value().size() == 1);                 // only own appointment visible
    CHECK(appts.list(kAdmin).value().size() == 2);

    CHECK(records.add(kDoctor, MedicalRecord(1, 1, 10, Date(1, 1, 2026), "Flu", "", "", "")).ok);
    CHECK(records.add(kDoctor, MedicalRecord(2, 2, 10, Date(1, 1, 2026), "Cold", "", "", "")).ok);
    CHECK(records.list(p1, 0).value().size() == 1);            // requesting "all" still gives own
    CHECK(records.list(p1, 2).value().size() == 1 && records.list(p1, 2).value()[0].patientId() == 1);
    CHECK(records.list(kDoctor, 0).value().size() == 2);

    Prescription pr(1, 2, 10, Date(2, 2, 2026), Medicine("Paracetamol", "500mg", "2x/day", 5), "After food");
    CHECK(rx.create(kDoctor, pr).ok);
    CHECK(rx.list(p1, 0).value().empty());                     // belongs to patient 2

    CHECK(billing.generate(kAdmin, Bill(1, 2, 100, 0, 0, 0, 0, 0)).ok());
    CHECK(billing.list(p1, 0).value().empty());
    CHECK(billing.list(patientSession(2), 0).value().size() == 1);
}

static void testRecordsPrescriptionsAndDoctorOption() {
    Fixture fx;
    PatientService(fx.storage->patients()).add(kAdmin, makePatient(1));
    // Default (original behaviour): the doctor id is not verified.
    RecordService lenient(fx.storage->records(), fx.storage->patients(), fx.storage->doctors());
    CHECK(lenient.add(kDoctor, MedicalRecord(1, 1, 999, Date(1, 1, 2026), "Flu", "", "", "")).ok);
    // Optional strict mode.
    RecordService strict(fx.storage->records(), fx.storage->patients(), fx.storage->doctors(), true);
    CHECK(!strict.add(kDoctor, MedicalRecord(2, 1, 999, Date(1, 1, 2026), "Flu", "", "", "")).ok);
    CHECK(!lenient.add(kDoctor, MedicalRecord(3, 55, 1, Date(1, 1, 2026), "Flu", "", "", "")).ok);  // patient must exist
    CHECK(!lenient.add(kDoctor, MedicalRecord(1, 1, 1, Date(1, 1, 2026), "Dup", "", "", "")).ok);   // duplicate id

    // The medicine is now stored (the original program lost it).
    PrescriptionService rx(fx.storage->prescriptions(), fx.storage->patients(), fx.storage->doctors());
    Prescription p(1, 1, 5, Date(9, 9, 2026), Medicine("Amoxicillin", "250mg", "3x/day", 7), "Finish the course");
    CHECK(rx.create(kDoctor, p).ok);
    fx.reopen();
    PrescriptionService rx2(fx.storage->prescriptions(), fx.storage->patients(), fx.storage->doctors());
    auto got = rx2.list(kAdmin, 1);
    CHECK(got.ok() && got.value().size() == 1);
    CHECK(got.value()[0].medicine().name() == "Amoxicillin");
    CHECK(got.value()[0].medicine().durationDays() == 7);
    CHECK(got.value()[0].instructions() == "Finish the course");
    // Old program compatibility: the first 7 fields keep the legacy layout.
    CHECK(fx.readFile("prescriptions.dat").rfind("1|1|5|9|9|2026|Finish the course|", 0) == 0);
}

static void testBillingAndReports() {
    Fixture fx;
    PatientService(fx.storage->patients()).add(kAdmin, makePatient(1));
    BillingService billing(fx.storage->bills(), fx.storage->patients());

    // A caller-supplied total is never trusted: always recalculated.
    Bill forged = Bill::restore(1, 1, 100, 0, 0, 0, 0, 10, 1.0, PaymentStatus::Paid);
    auto r = billing.generate(kAdmin, forged);
    CHECK(r.ok() && std::abs(r.value().total() - 110.0) < 1e-9 && r.value().status() == PaymentStatus::Unpaid);
    CHECK(!billing.generate(kAdmin, Bill(1, 1, 5, 0, 0, 0, 0, 0)).ok());   // duplicate bill id
    CHECK(!billing.generate(kAdmin, Bill(2, 42, 5, 0, 0, 0, 0, 0)).ok());  // unknown patient
    CHECK(billing.generate(kAdmin, Bill(3, 1, 50, 25, 0, 0, 0, 0)).ok());

    ReportService reports(fx.storage->patients(), fx.storage->doctors(), fx.storage->appointments(),
                          fx.storage->records(), fx.storage->prescriptions(), fx.storage->bills());
    auto rep = reports.generate(kAdmin);
    CHECK(rep.ok() && rep.value().patients == 1 && rep.value().bills == 2);
    CHECK(std::abs(rep.value().totalBillValue - 185.0) < 1e-9);
}

static void testPasswordHasher() {
    PasswordHasher hasher(1000);  // low cost only for test speed
    auto h = hasher.hash("correct horse battery");
    CHECK(h.ok());
    CHECK(h.value().hashHex.find("correct") == std::string::npos);
    CHECK(hasher.verify("correct horse battery", h.value()));
    CHECK(!hasher.verify("wrong password!!", h.value()));
    auto h2 = hasher.hash("correct horse battery");
    CHECK(h.value().saltHex != h2.value().saltHex);          // random salt per hash
    PasswordHash broken = h.value();
    broken.hashHex = "zz";
    CHECK(!hasher.verify("correct horse battery", broken));  // corrupted data is rejected
    CHECK(PasswordHasher::kDefaultIterations >= 600000);
}

static void testAuthentication() {
    Fixture fx;
    PatientService patients(fx.storage->patients());
    AuthenticationService auth(fx.storage->users(), fx.storage->patients(), PasswordHasher(1000));

    CHECK(auth.needsInitialSetup().value());
    CHECK(!auth.login("admin", "admin123").ok());                 // no built-in default logins
    CHECK(!auth.createInitialAdmin("root", "short").ok);          // weak password rejected
    CHECK(auth.createInitialAdmin("Root", "S3cure-pass!").ok);
    CHECK(!auth.needsInitialSetup().value());
    CHECK(!auth.createInitialAdmin("second", "S3cure-pass!").ok); // setup only works once

    // Passwords are never stored in plain text.
    CHECK(fx.readFile("users.dat").find("S3cure-pass!") == std::string::npos);

    auto bad1 = auth.login("root", "wrong-password");
    auto bad2 = auth.login("nobody", "wrong-password");
    CHECK(!bad1.ok() && !bad2.ok() && bad1.error() == bad2.error());  // same message either way
    auto good = auth.login("ROOT", "S3cure-pass!");                    // usernames are case-insensitive
    CHECK(good.ok() && good.value().role == Role::Admin);

    Session admin = good.value();
    CHECK(!auth.addUser(admin, "pat1", "password-1", Role::Patient, 1).ok);  // patient 1 does not exist yet
    CHECK(patients.add(admin, makePatient(1)).ok);
    CHECK(auth.addUser(admin, "pat1", "password-1", Role::Patient, 1).ok);
    CHECK(!auth.addUser(admin, "PAT1", "password-2", Role::Doctor, 0).ok);  // duplicate username
    CHECK(auth.addUser(admin, "drwho", "password-3", Role::Doctor, 0).ok);
    CHECK(!auth.addUser(kDoctor, "x-user", "password-4", Role::Doctor, 0).ok);  // only admins

    auto p = auth.login("pat1", "password-1");
    CHECK(p.ok() && p.value().role == Role::Patient && p.value().linkedPatientId == 1);

    CHECK(!auth.changeOwnPassword(p.value(), "nope-nope", "new-password-1").ok);
    CHECK(auth.changeOwnPassword(p.value(), "password-1", "new-password-1").ok);
    CHECK(!auth.login("pat1", "password-1").ok());
    CHECK(auth.login("pat1", "new-password-1").ok());
}

static void testBackupAndAtomicWrite() {
    Fixture fx;
    PatientService(fx.storage->patients()).add(kAdmin, makePatient(1));
    DataService data(*fx.storage);
    auto loc = data.location(kAdmin);
    CHECK(loc.ok() && loc.value() == fx.dir.string());
    auto b = data.createBackup(kAdmin);
    CHECK(b.ok());
    CHECK(fs::exists(fs::path(b.value()) / "patients.dat"));
    std::ifstream orig(fx.dir / "patients.dat"), copy(fs::path(b.value()) / "patients.dat");
    std::stringstream a, c;
    a << orig.rdbuf();
    c << copy.rdbuf();
    CHECK(a.str() == c.str() && !a.str().empty());
    auto b2 = data.createBackup(kAdmin);  // second backup in the same second must not overwrite
    CHECK(b2.ok() && b2.value() != b.value());
    CHECK(!fs::exists(fx.dir / "appointments.dat.tmp"));
}

static void testAppendAfterMissingNewline() {
    Fixture fx;
    fx.writeFile("patients.dat", "1|A|20|M|||O+|x|1");  // hand-edited file without trailing newline
    PatientService svc(fx.storage->patients());
    CHECK(svc.add(kAdmin, makePatient(2)).ok);
    auto all = svc.list(kAdmin);
    CHECK(all.ok() && all.value().size() == 2 && all.warnings().empty());
}

int main() {
    const std::vector<std::pair<std::string, std::function<void()>>> tests = {
        {"date", testDate},
        {"bill formula", testBillFormula},
        {"validation", testValidation},
        {"field splitting", testFieldSplitting},
        {"patient persistence", testPatientPersistence},
        {"legacy files", testLegacyFiles},
        {"appointments", testAppointments},
        {"cancel keeps >200 records", testCancelKeepsMoreThan200Records},
        {"roles enforced in services", testRolesAreEnforcedInServices},
        {"patient sees only own data", testPatientSeesOnlyOwnData},
        {"records / prescriptions", testRecordsPrescriptionsAndDoctorOption},
        {"billing and reports", testBillingAndReports},
        {"password hasher", testPasswordHasher},
        {"authentication", testAuthentication},
        {"backup / atomic write", testBackupAndAtomicWrite},
        {"append after missing newline", testAppendAfterMissingNewline},
    };
    for (const auto& [name, fn] : tests) {
        g_current = name;
        int before = g_failures;
        fn();
        std::cout << (g_failures == before ? "[ OK ] " : "[FAIL] ") << name << "\n";
    }
    std::cout << "\n" << g_checks << " checks, " << g_failures << " failed\n";
    return g_failures == 0 ? 0 : 1;
}
