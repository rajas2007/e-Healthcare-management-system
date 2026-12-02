// Pure standard C++ unit and integration tests.
#include <cmath>
#include <iostream>
#include "../src/services.cpp"

using namespace std;
using namespace ehc;

static int g_checks = 0, g_failures = 0;
static const char* g_current = "";

#define CHECK(cond)                                                                      \
    do {                                                                                 \
        ++g_checks;                                                                      \
        if (!(cond)) {                                                                   \
            ++g_failures;                                                                \
            cout << "  FAIL [" << g_current << "] line " << __LINE__ << ": " #cond "\n"; \
        }                                                                                \
    } while (0)

struct Fixture {
    string prefix;
    FileStorage* storage;
    vector<string> extraFiles;

    Fixture() : storage(NULL) {
        static int n = 0;
        prefix = "ehc_test_" + toStr(++n) + "_";
        cleanup();
        reopen();
    }

    ~Fixture() {
        delete storage;
        cleanup();
    }

    void cleanup() {
        for (int i = 0; i < 7; ++i) {
            string f = prefix + FileStorage::kFileNames[i];
            remove(f.c_str());
            remove((f + ".tmp").c_str());
        }
        for (size_t i = 0; i < extraFiles.size(); ++i)
            remove(extraFiles[i].c_str());
    }

    void reopen() {
        delete storage;
        storage = new FileStorage(".", prefix);
        CHECK(storage->initialize().ok);
    }

    void writeFile(const string& name, const string& text) {
        string full = prefix + name;
        ofstream out(full.c_str(), ios::trunc | ios::binary);
        out << text;
    }

    string readFile(const string& name) {
        string full = prefix + name;
        ifstream in(full.c_str(), ios::binary);
        stringstream ss;
        ss << in.rdbuf();
        return ss.str();
    }

    void trackBackup(const string& backupPrefix) {
        for (int i = 0; i < 7; ++i)
            extraFiles.push_back(backupPrefix + "-" + FileStorage::kFileNames[i]);
    }
};

static Session makeSession(const string& username, Role role, int linkedId = 0) {
    Session s;
    s.username = username;
    s.role = role;
    s.linkedPatientId = linkedId;
    return s;
}

static const Session kAdmin = makeSession("admin", ROLE_ADMIN);
static const Session kDoctor = makeSession("doc", ROLE_DOCTOR);
static Session patientSession(int id) { return makeSession("pat", ROLE_PATIENT, id); }

static Patient makePatient(int id, const string& name = "Asha Rao") {
    return Patient(id, name, 30, "F", "9876543210", "a@b.com", "A+", "Fever", "9000000000");
}

static Doctor makeDoctor(int id) {
    return Doctor(id, "Dr. Mehta", 45, "M", "9123456780", "m@x.org", "Cardiology", 500);
}

static Appointment makeAppt(int id, int pid, int did, int hour = 10) {
    return Appointment(id, pid, did, Date(5, 3, 2026), hour, "Checkup");
}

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
    Bill b(1, 1, 500, 200, 300, 1000, 100, 10);
    CHECK(fabs(b.total() - 2090.0) < 1e-9);
    Bill negative(2, 1, 100, 0, 0, 0, 500, 18);
    CHECK(negative.total() == 0.0);
    CHECK(b > negative);
    CHECK(formatMoney(1234.5) == "1234.50");
}

static void testValidation() {
    CHECK(validate(makePatient(1)).ok);
    CHECK(!validate(makePatient(0)).ok);
    CHECK(!validate(makePatient(1, "")).ok);
    CHECK(!validate(makePatient(1, "A|B")).ok);
    CHECK(!validate(makePatient(1, string(50, 'x'))).ok);
    CHECK(!validate(Patient(1, "A", 200, "", "", "", "", "", "")).ok);
    CHECK(!validate(Patient(1, "A", 20, "", "12ab", "", "", "", "")).ok);
    CHECK(!validate(Patient(1, "A", 20, "", "", "not-an-email", "", "", "")).ok);
    CHECK(!validate(makeAppt(1, 1, 1, 24)).ok);
    CHECK(!validate(Appointment(1, 1, 1, Date(31, 2, 2026), 9, "")).ok);
    CHECK(!validate(Bill(1, 1, -5, 0, 0, 0, 0, 0)).ok);
    CHECK(!validate(Bill(1, 1, 5, 0, 0, 0, 0, 101)).ok);
    CHECK(!validate(Doctor(1, "D", 40, "", "", "", "", 10)).ok);
    CHECK(!validateUsername("ab").ok);
    CHECK(validateUsername("good.user-1").ok);
    CHECK(!validatePassword("short").ok);
}

static void testFieldSplitting() {
    vector<string> f = splitFields("1|Name|||x|");
    CHECK(f.size() == 6);
    CHECK(f[2].empty() && f[3].empty() && f[4] == "x" && f[5].empty());
    CHECK(joinFields(f) == "1|Name|||x|");
    int i = 0;
    double d = 0;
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

    fx.reopen();
    PatientService again(fx.storage->patients());
    Result<vector<Patient> > all = again.list(kAdmin);
    CHECK(all.ok() && all.value().size() == 2);
    Result<vector<Patient> > sorted = again.sortedById(kAdmin);
    CHECK(sorted.ok() && sorted.value()[0].id() == 1 && sorted.value()[1].id() == 2);
    Result<vector<Patient> > byName = again.searchByName(kAdmin, "Zed");
    CHECK(byName.ok() && byName.value().size() == 1);
    Result<vector<Patient> > none = again.searchByName(kAdmin, "zed");
    CHECK(none.ok() && none.value().empty());
    Result<Found<Patient> > byId = again.findById(kAdmin, 2);
    CHECK(byId.ok() && byId.value().exists && byId.value().item.name() == "Zed");
}

static void testMalformedRowsAndEmptyFields() {
    Fixture fx;
    fx.writeFile("patients.dat",
                 "1|Ravi Kumar|40|M|||B+|Cough|9999999999\n"
                 "this is not a record\n"
                 "2|Sita|25|F|123|s@x.com|O-|None|111\n");
    PatientService svc(fx.storage->patients());
    Result<vector<Patient> > all = svc.list(kAdmin);
    CHECK(all.ok());
    CHECK(all.value().size() == 2);
    CHECK(all.warnings().size() == 1);
    CHECK(all.value()[0].phone().empty() && all.value()[0].bloodGroup() == "B+");

    fx.writeFile("prescriptions.dat",
                 "7|1|3|4|5|2026|Incomplete row\n"
                 "8|1|3|4|5|2026|After meals|Paracetamol|500mg|2x/day|5\n");
    PrescriptionService rx(fx.storage->prescriptions(), fx.storage->patients(),
                           fx.storage->doctors());
    Result<vector<Prescription> > list = rx.list(kAdmin, 0);
    CHECK(list.ok() && list.value().size() == 1 && list.warnings().size() == 1);
    CHECK(list.value()[0].medicine().name() == "Paracetamol");

    fx.writeFile("bills.dat", "1|1|500|200|300|1000|100|10|2090|UNPAID\n");
    BillingService billing(fx.storage->bills(), fx.storage->patients());
    Result<vector<Bill> > bills = billing.list(kAdmin, 0);
    CHECK(bills.ok() && bills.value().size() == 1 && bills.value()[0].total() == 2090.0);
}

static void testAppointments() {
    Fixture fx;
    PatientService patients(fx.storage->patients());
    DoctorService doctors(fx.storage->doctors());
    AppointmentService appts(fx.storage->appointments(), fx.storage->patients(),
                             fx.storage->doctors());

    CHECK(patients.add(kAdmin, makePatient(1)).ok);
    CHECK(doctors.add(kAdmin, makeDoctor(10)).ok);

    CHECK(appts.book(kAdmin, makeAppt(1, 1, 10)).ok);
    Status conflict = appts.book(kAdmin, makeAppt(2, 1, 10));
    CHECK(!conflict.ok && conflict.message == "Doctor is already booked at this time.");
    CHECK(appts.book(kAdmin, makeAppt(3, 1, 10, 11)).ok);
    Status noPat = appts.book(kAdmin, makeAppt(4, 99, 10, 12));
    CHECK(!noPat.ok && noPat.message == "Patient does not exist.");
    Status noDoc = appts.book(kAdmin, makeAppt(5, 1, 99, 12));
    CHECK(!noDoc.ok && noDoc.message == "Doctor does not exist.");
    CHECK(!appts.book(kAdmin, makeAppt(1, 1, 10, 15)).ok);

    CHECK(appts.cancel(kAdmin, 1).ok);
    Result<vector<Appointment> > list = appts.list(kAdmin);
    CHECK(list.ok() && list.value().size() == 2 && list.value()[0].isCancelled());
    Status missing = appts.cancel(kAdmin, 777);
    CHECK(!missing.ok && missing.message == "Appointment not found.");
}

static void testCancelKeepsMoreThan200Records() {
    Fixture fx;
    PatientService(fx.storage->patients()).add(kAdmin, makePatient(1));
    DoctorService(fx.storage->doctors()).add(kAdmin, makeDoctor(10));
    AppointmentService appts(fx.storage->appointments(), fx.storage->patients(),
                             fx.storage->doctors());
    for (int i = 1; i <= 250; ++i)
        CHECK(fx.storage->appointments()
                  .add(Appointment(i, 1, 10, Date(1 + i % 28, 1 + i % 12, 2026), i % 24, "x"))
                  .ok);
    fx.writeFile("appointments.dat", fx.readFile("appointments.dat") + "garbage row\n");
    CHECK(appts.cancel(kAdmin, 250).ok);
    Result<vector<Appointment> > list = appts.list(kAdmin);
    CHECK(list.ok() && list.value().size() == 250);
    CHECK(list.value()[list.value().size() - 1].isCancelled());
    CHECK(fx.readFile("appointments.dat").find("garbage row") != string::npos);
}

static void testRolesAreEnforcedInServices() {
    Fixture fx;
    PatientService patients(fx.storage->patients());
    DoctorService doctors(fx.storage->doctors());
    BillingService billing(fx.storage->bills(), fx.storage->patients());
    ReportService reports(fx.storage->patients(), fx.storage->doctors(), fx.storage->appointments(),
                          fx.storage->records(), fx.storage->prescriptions(), fx.storage->bills());
    DataService data(*fx.storage);

    CHECK(!patients.add(kDoctor, makePatient(1)).ok);
    CHECK(patients.add(kAdmin, makePatient(1)).ok);
    CHECK(patients.list(kDoctor).ok());
    CHECK(!patients.sortedById(kDoctor).ok());
    CHECK(!patients.list(patientSession(1)).ok());
    CHECK(!doctors.add(kDoctor, makeDoctor(1)).ok);
    CHECK(!billing.generate(kDoctor, Bill(1, 1, 1, 0, 0, 0, 0, 0)).ok());
    CHECK(!billing.list(kDoctor, 0).ok());
    CHECK(!reports.generate(kDoctor).ok());
    CHECK(!data.createBackup(kDoctor).ok());
    CHECK(!data.location(patientSession(1)).ok());
    CHECK(isAllowed(ROLE_PATIENT, PERM_VIEW_BILLS));
    CHECK(!isAllowed(ROLE_PATIENT, PERM_ADD_PATIENT));
}

static void testPatientSeesOnlyOwnData() {
    Fixture fx;
    PatientService patients(fx.storage->patients());
    DoctorService doctors(fx.storage->doctors());
    CHECK(patients.add(kAdmin, makePatient(1)).ok);
    CHECK(patients.add(kAdmin, makePatient(2, "Other Person")).ok);
    CHECK(doctors.add(kAdmin, makeDoctor(10)).ok);

    AppointmentService appts(fx.storage->appointments(), fx.storage->patients(),
                             fx.storage->doctors());
    RecordService records(fx.storage->records(), fx.storage->patients(), fx.storage->doctors());
    PrescriptionService rx(fx.storage->prescriptions(), fx.storage->patients(),
                           fx.storage->doctors());
    BillingService billing(fx.storage->bills(), fx.storage->patients());

    Session p1 = patientSession(1);
    CHECK(appts.book(p1, makeAppt(1, 1, 10)).ok);
    Status forOther = appts.book(p1, makeAppt(2, 2, 10, 11));
    CHECK(!forOther.ok);
    CHECK(appts.book(kAdmin, makeAppt(3, 2, 10, 12)).ok);
    CHECK(appts.list(p1).value().size() == 1);
    CHECK(appts.list(kAdmin).value().size() == 2);

    CHECK(records.add(kDoctor, MedicalRecord(1, 1, 10, Date(1, 1, 2026), "Flu", "", "", "")).ok);
    CHECK(records.add(kDoctor, MedicalRecord(2, 2, 10, Date(1, 1, 2026), "Cold", "", "", "")).ok);
    CHECK(records.list(p1, 0).value().size() == 1);
    CHECK(records.list(p1, 2).value().size() == 1 && records.list(p1, 2).value()[0].patientId() == 1);
    CHECK(records.list(kDoctor, 0).value().size() == 2);

    Prescription pr(1, 2, 10, Date(2, 2, 2026), Medicine("Paracetamol", "500mg", "2x/day", 5),
                    "After food");
    CHECK(rx.create(kDoctor, pr).ok);
    CHECK(rx.list(p1, 0).value().empty());

    CHECK(billing.generate(kAdmin, Bill(1, 2, 100, 0, 0, 0, 0, 0)).ok());
    CHECK(billing.list(p1, 0).value().empty());
    CHECK(billing.list(patientSession(2), 0).value().size() == 1);
}

static void testRecordsPrescriptionsAndDoctorOption() {
    Fixture fx;
    PatientService(fx.storage->patients()).add(kAdmin, makePatient(1));
    RecordService lenient(fx.storage->records(), fx.storage->patients(), fx.storage->doctors());
    CHECK(lenient.add(kDoctor, MedicalRecord(1, 1, 999, Date(1, 1, 2026), "Flu", "", "", "")).ok);
    RecordService strict(fx.storage->records(), fx.storage->patients(), fx.storage->doctors(), true);
    CHECK(!strict.add(kDoctor, MedicalRecord(2, 1, 999, Date(1, 1, 2026), "Flu", "", "", "")).ok);
    CHECK(!lenient.add(kDoctor, MedicalRecord(3, 55, 1, Date(1, 1, 2026), "Flu", "", "", "")).ok);
    CHECK(!lenient.add(kDoctor, MedicalRecord(1, 1, 1, Date(1, 1, 2026), "Dup", "", "", "")).ok);

    PrescriptionService rx(fx.storage->prescriptions(), fx.storage->patients(),
                           fx.storage->doctors());
    Prescription p(1, 1, 5, Date(9, 9, 2026), Medicine("Amoxicillin", "250mg", "3x/day", 7),
                   "Finish the course");
    CHECK(rx.create(kDoctor, p).ok);
    fx.reopen();
    PrescriptionService rx2(fx.storage->prescriptions(), fx.storage->patients(),
                            fx.storage->doctors());
    Result<vector<Prescription> > got = rx2.list(kAdmin, 1);
    CHECK(got.ok() && got.value().size() == 1);
    CHECK(got.value()[0].medicine().name() == "Amoxicillin");
    CHECK(got.value()[0].medicine().durationDays() == 7);
    CHECK(got.value()[0].instructions() == "Finish the course");
    CHECK(fx.readFile("prescriptions.dat") ==
          "1|1|5|9|9|2026|Finish the course|Amoxicillin|250mg|3x/day|7\n");
}

static void testBillingAndReports() {
    Fixture fx;
    PatientService(fx.storage->patients()).add(kAdmin, makePatient(1));
    BillingService billing(fx.storage->bills(), fx.storage->patients());

    Bill forged = Bill::restore(1, 1, 100, 0, 0, 0, 0, 10, 1.0, BILL_PAID);
    Result<Bill> r = billing.generate(kAdmin, forged);
    CHECK(r.ok() && fabs(r.value().total() - 110.0) < 1e-9 &&
          r.value().status() == BILL_UNPAID);
    CHECK(!billing.generate(kAdmin, Bill(1, 1, 5, 0, 0, 0, 0, 0)).ok());
    CHECK(!billing.generate(kAdmin, Bill(2, 42, 5, 0, 0, 0, 0, 0)).ok());
    CHECK(billing.generate(kAdmin, Bill(3, 1, 50, 25, 0, 0, 0, 0)).ok());

    ReportService reports(fx.storage->patients(), fx.storage->doctors(), fx.storage->appointments(),
                          fx.storage->records(), fx.storage->prescriptions(), fx.storage->bills());
    Result<SystemReport> rep = reports.generate(kAdmin);
    CHECK(rep.ok() && rep.value().patients == 1 && rep.value().bills == 2);
    CHECK(fabs(rep.value().totalBillValue - 185.0) < 1e-9);
}

static void testPasswordHasher() {
    PasswordHasher hasher(1000);
    Result<PasswordHash> h = hasher.hash("correct horse battery");
    CHECK(h.ok());
    CHECK(h.value().hashHex.find("correct") == string::npos);
    CHECK(hasher.verify("correct horse battery", h.value()));
    CHECK(!hasher.verify("wrong password!!", h.value()));
    Result<PasswordHash> h2 = hasher.hash("correct horse battery");
    CHECK(h.value().saltHex != h2.value().saltHex);
    PasswordHash broken = h.value();
    broken.hashHex = "zz";
    CHECK(!hasher.verify("correct horse battery", broken));
    CHECK(PasswordHasher::kDefaultIterations >= 100000);
}

static void testAuthentication() {
    Fixture fx;
    PatientService patients(fx.storage->patients());
    AuthenticationService auth(fx.storage->users(), fx.storage->patients(), PasswordHasher(1000));

    CHECK(auth.needsInitialSetup().value());
    CHECK(!auth.login("admin", "admin123").ok());
    CHECK(!auth.createInitialAdmin("root", "short").ok);
    CHECK(auth.createInitialAdmin("Root", "S3cure-pass!").ok);
    CHECK(!auth.needsInitialSetup().value());
    CHECK(!auth.createInitialAdmin("second", "S3cure-pass!").ok);

    CHECK(fx.readFile("users.dat").find("S3cure-pass!") == string::npos);

    Result<Session> bad1 = auth.login("root", "wrong-password");
    Result<Session> bad2 = auth.login("nobody", "wrong-password");
    CHECK(!bad1.ok() && !bad2.ok() && bad1.error() == bad2.error());
    Result<Session> good = auth.login("ROOT", "S3cure-pass!");
    CHECK(good.ok() && good.value().role == ROLE_ADMIN);

    Session admin = good.value();
    CHECK(!auth.addUser(admin, "pat1", "password-1", ROLE_PATIENT, 1).ok);
    CHECK(patients.add(admin, makePatient(1)).ok);
    CHECK(auth.addUser(admin, "pat1", "password-1", ROLE_PATIENT, 1).ok);
    CHECK(!auth.addUser(admin, "PAT1", "password-2", ROLE_DOCTOR, 0).ok);
    CHECK(auth.addUser(admin, "drwho", "password-3", ROLE_DOCTOR, 0).ok);
    CHECK(!auth.addUser(kDoctor, "x-user", "password-4", ROLE_DOCTOR, 0).ok);

    Result<Session> p = auth.login("pat1", "password-1");
    CHECK(p.ok() && p.value().role == ROLE_PATIENT && p.value().linkedPatientId == 1);

    CHECK(!auth.changeOwnPassword(p.value(), "nope-nope", "new-password-1").ok);
    CHECK(auth.changeOwnPassword(p.value(), "password-1", "new-password-1").ok);
    CHECK(!auth.login("pat1", "password-1").ok());
    CHECK(auth.login("pat1", "new-password-1").ok());
}

static void testBackupAndAtomicWrite() {
    Fixture fx;
    PatientService(fx.storage->patients()).add(kAdmin, makePatient(1));
    DataService data(*fx.storage);
    Result<string> loc = data.location(kAdmin);
    CHECK(loc.ok() && loc.value() == ".");

    Result<string> b = data.createBackup(kAdmin);
    CHECK(b.ok());
    fx.trackBackup(b.value());
    string backupPatients = b.value() + "-patients.dat";
    ifstream orig((fx.prefix + "patients.dat").c_str(), ios::binary);
    ifstream copy(backupPatients.c_str(), ios::binary);
    CHECK(orig.good() && copy.good());
    stringstream a, c;
    a << orig.rdbuf();
    c << copy.rdbuf();
    CHECK(a.str() == c.str() && !a.str().empty());

    Result<string> b2 = data.createBackup(kAdmin);
    CHECK(b2.ok() && b2.value() != b.value());
    fx.trackBackup(b2.value());
    ifstream tmpCheck((fx.prefix + "appointments.dat.tmp").c_str());
    CHECK(!tmpCheck.good());
}

static void testAppendAfterMissingNewline() {
    Fixture fx;
    fx.writeFile("patients.dat", "1|A|20|M|||O+|x|1");
    PatientService svc(fx.storage->patients());
    CHECK(svc.add(kAdmin, makePatient(2)).ok);
    Result<vector<Patient> > all = svc.list(kAdmin);
    CHECK(all.ok() && all.value().size() == 2 && all.warnings().empty());
}

int main() {
    struct TestCase {
        const char* name;
        void (*fn)();
    };
    static const TestCase tests[] = {
        {"date", testDate},
        {"bill formula", testBillFormula},
        {"validation", testValidation},
        {"field splitting", testFieldSplitting},
        {"patient persistence", testPatientPersistence},
        {"malformed rows and empty fields", testMalformedRowsAndEmptyFields},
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
    const size_t count = sizeof(tests) / sizeof(tests[0]);
    for (size_t i = 0; i < count; ++i) {
        g_current = tests[i].name;
        int before = g_failures;
        tests[i].fn();
        cout << (g_failures == before ? "[ OK ] " : "[FAIL] ") << tests[i].name << "\n";
    }
    cout << "\n" << g_checks << " checks, " << g_failures << " failed\n";
    return g_failures == 0 ? 0 : 1;
}
