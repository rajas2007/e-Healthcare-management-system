#ifndef EHC_SERVICES_CPP
#define EHC_SERVICES_CPP

#include <cstddef>
#include <string>
#include <vector>

#include "security.cpp"

using namespace std;

namespace ehc {

// ============================================================================
// 6. GENERIC HELPERS & HEALTHCARE SERVICES
// ============================================================================

template <class T>
Status addEntity(const Session& session, Permission perm, Repository<T>& repo, const T& item,
                 const char* label) {
    Status s1 = requirePermission(session, perm);
    if (!s1) return s1;
    Status s2 = validate(item);
    if (!s2) return s2;
    Status s3 = requireNotExists(repo, item.id(), label);
    if (!s3) return s3;
    return repo.add(item);
}

template <class T>
Result<vector<T> > filterByPatientScope(const Session& session, Permission perm,
                                        const Repository<T>& repo, int requestedPatientId) {
    Status s = requirePermission(session, perm);
    if (!s) return Result<vector<T> >::failure(s.message);
    Result<vector<T> > all = repo.getAll();
    if (!all) return all;

    int wanted = session.isPatient() ? session.linkedPatientId : requestedPatientId;
    if (wanted == 0) return all;

    vector<T> matches;
    for (size_t i = 0; i < all.value().size(); ++i)
        if (all.value()[i].patientId() == wanted) matches.push_back(all.value()[i]);
    return Result<vector<T> >::success(matches, all.warnings());
}

template <class T>
Result<vector<T> > searchByText(const Session& session, Permission perm,
                                const Repository<T>& repo, const string& text,
                                const string& (*field)(const T&)) {
    Status s = requirePermission(session, perm);
    if (!s) return Result<vector<T> >::failure(s.message);
    Result<vector<T> > all = repo.getAll();
    if (!all) return all;

    vector<T> matches;
    for (size_t i = 0; i < all.value().size(); ++i)
        if (field(all.value()[i]).find(text) != string::npos) matches.push_back(all.value()[i]);
    return Result<vector<T> >::success(matches, all.warnings());
}

template <class T>
Status addClinicalEntry(const Session& session, Permission perm, Repository<T>& repo,
                        PatientRepository& patients, DoctorRepository& doctors, const T& item,
                        const char* label, bool requireExistingDoctor) {
    Status s1 = requirePermission(session, perm);
    if (!s1) return s1;
    Status s2 = validate(item);
    if (!s2) return s2;
    Status s3 = requireNotExists(repo, item.id(), label);
    if (!s3) return s3;
    Status s4 = requireExists(patients, item.patientId(), "Patient");
    if (!s4) return s4;
    if (requireExistingDoctor) {
        Status s5 = requireExists(doctors, item.doctorId(), "Doctor");
        if (!s5) return s5;
    }
    return repo.add(item);
}

namespace service_detail {
inline const string& patientName(const Patient& p) { return p.name(); }
inline const string& doctorName(const Doctor& d) { return d.name(); }
inline const string& doctorSpecialization(const Doctor& d) { return d.specialization(); }
}  // namespace service_detail

class PatientService {
public:
    explicit PatientService(PatientRepository& patients) : patients_(patients) {}

    Status add(const Session& session, const Patient& patient) const {
        return addEntity(session, PERM_ADD_PATIENT, patients_, patient, "Patient");
    }

    Result<vector<Patient> > list(const Session& session) const {
        Status s = requirePermission(session, PERM_VIEW_PATIENTS);
        if (!s) return Result<vector<Patient> >::failure(s.message);
        return patients_.getAll();
    }

    Result<vector<Patient> > sortedById(const Session& session) const {
        Status s = requirePermission(session, PERM_SEARCH_PATIENTS);
        if (!s) return Result<vector<Patient> >::failure(s.message);
        Result<vector<Patient> > all = patients_.getAll();
        if (!all) return all;

        vector<Patient> sorted = all.value();
        for (size_t i = 1; i < sorted.size(); ++i) {
            Patient key = sorted[i];
            size_t j = i;
            while (j > 0 && sorted[j - 1].id() > key.id()) {
                sorted[j] = sorted[j - 1];
                --j;
            }
            sorted[j] = key;
        }
        return Result<vector<Patient> >::success(sorted, all.warnings());
    }

    Result<Found<Patient> > findById(const Session& session, int id) const {
        Status s = requirePermission(session, PERM_SEARCH_PATIENTS);
        if (!s) return Result<Found<Patient> >::failure(s.message);
        return patients_.findById(id);
    }

    Result<vector<Patient> > searchByName(const Session& session, const string& text) const {
        return searchByText(session, PERM_SEARCH_PATIENTS, patients_, text,
                            service_detail::patientName);
    }

private:
    PatientRepository& patients_;
};

class DoctorService {
public:
    explicit DoctorService(DoctorRepository& doctors) : doctors_(doctors) {}

    Status add(const Session& session, const Doctor& doctor) const {
        return addEntity(session, PERM_ADD_DOCTOR, doctors_, doctor, "Doctor");
    }

    Result<vector<Doctor> > list(const Session& session) const {
        Status s = requirePermission(session, PERM_VIEW_DOCTORS);
        if (!s) return Result<vector<Doctor> >::failure(s.message);
        return doctors_.getAll();
    }

    Result<Found<Doctor> > findById(const Session& session, int id) const {
        Status s = requirePermission(session, PERM_SEARCH_DOCTORS);
        if (!s) return Result<Found<Doctor> >::failure(s.message);
        return doctors_.findById(id);
    }

    Result<vector<Doctor> > searchByName(const Session& session, const string& text) const {
        return searchByText(session, PERM_SEARCH_DOCTORS, doctors_, text,
                            service_detail::doctorName);
    }

    Result<vector<Doctor> > searchBySpecialization(const Session& session,
                                                   const string& text) const {
        return searchByText(session, PERM_SEARCH_DOCTORS, doctors_, text,
                            service_detail::doctorSpecialization);
    }

private:
    DoctorRepository& doctors_;
};

class AppointmentService {
public:
    AppointmentService(AppointmentRepository& appointments, PatientRepository& patients,
                       DoctorRepository& doctors)
        : appointments_(appointments), patients_(patients), doctors_(doctors) {}

    Status book(const Session& session, const Appointment& a) const {
        Status s1 = requirePermission(session, PERM_BOOK_APPOINTMENT);
        if (!s1) return s1;
        if (session.isPatient() && a.patientId() != session.linkedPatientId)
            return Status::failure("You can only book appointments for yourself.");
        Status s2 = validate(a);
        if (!s2) return s2;
        Status s3 = requireNotExists(appointments_, a.id(), "Appointment");
        if (!s3) return s3;
        Status s4 = requireExists(patients_, a.patientId(), "Patient");
        if (!s4) return s4;
        Status s5 = requireExists(doctors_, a.doctorId(), "Doctor");
        if (!s5) return s5;

        Result<vector<Appointment> > all = appointments_.getAll();
        if (!all) return all.status();
        for (size_t i = 0; i < all.value().size(); ++i)
            if (all.value()[i].sameSlot(a))
                return Status::failure("Doctor is already booked at this time.");

        return appointments_.add(a);
    }

    Result<vector<Appointment> > list(const Session& session) const {
        return filterByPatientScope(session, PERM_VIEW_APPOINTMENTS, appointments_, 0);
    }

    Status cancel(const Session& session, int appointmentId) const {
        Status s = requirePermission(session, PERM_CANCEL_APPOINTMENT);
        if (!s) return s;
        Result<Found<Appointment> > found = appointments_.findById(appointmentId);
        if (!found) return found.status();
        if (!found.value()) return Status::failure("Appointment not found.");
        Appointment a = found.value().item;
        a.cancel();
        return appointments_.update(a);
    }

private:
    AppointmentRepository& appointments_;
    PatientRepository& patients_;
    DoctorRepository& doctors_;
};

class RecordService {
public:
    RecordService(RecordRepository& records, PatientRepository& patients, DoctorRepository& doctors,
                  bool requireExistingDoctor = false)
        : records_(records), patients_(patients), doctors_(doctors),
          requireExistingDoctor_(requireExistingDoctor) {}

    Status add(const Session& session, const MedicalRecord& r) const {
        return addClinicalEntry(session, PERM_ADD_RECORD, records_, patients_, doctors_, r,
                                "Medical record", requireExistingDoctor_);
    }

    Result<vector<MedicalRecord> > list(const Session& session, int patientId) const {
        return filterByPatientScope(session, PERM_VIEW_RECORDS, records_, patientId);
    }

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

    Status create(const Session& session, const Prescription& p) const {
        return addClinicalEntry(session, PERM_CREATE_PRESCRIPTION, prescriptions_, patients_,
                                doctors_, p, "Prescription", requireExistingDoctor_);
    }

    Result<vector<Prescription> > list(const Session& session, int patientId) const {
        return filterByPatientScope(session, PERM_VIEW_PRESCRIPTIONS, prescriptions_, patientId);
    }

private:
    PrescriptionRepository& prescriptions_;
    PatientRepository& patients_;
    DoctorRepository& doctors_;
    bool requireExistingDoctor_;
};

class BillingService {
public:
    BillingService(BillRepository& bills, PatientRepository& patients)
        : bills_(bills), patients_(patients) {}

    Result<Bill> generate(const Session& session, const Bill& input) const {
        Status s1 = requirePermission(session, PERM_GENERATE_BILL);
        if (!s1) return Result<Bill>::failure(s1.message);
        Status s2 = validate(input);
        if (!s2) return Result<Bill>::failure(s2.message);
        Status s3 = requireNotExists(bills_, input.id(), "Bill");
        if (!s3) return Result<Bill>::failure(s3.message);
        Status s4 = requireExists(patients_, input.patientId(), "Patient");
        if (!s4) return Result<Bill>::failure(s4.message);

        Bill bill(input.id(), input.patientId(), input.consultation(), input.medicineCharge(),
                  input.testCharge(), input.roomCharge(), input.discount(), input.tax());
        Status s5 = bills_.add(bill);
        if (!s5) return Result<Bill>::failure(s5.message);
        return Result<Bill>::success(bill);
    }

    Result<vector<Bill> > list(const Session& session, int patientId) const {
        return filterByPatientScope(session, PERM_VIEW_BILLS, bills_, patientId);
    }

private:
    BillRepository& bills_;
    PatientRepository& patients_;
};

struct SystemReport {
    size_t patients;
    size_t doctors;
    size_t appointments;
    size_t records;
    size_t prescriptions;
    size_t bills;
    double totalBillValue;
    vector<string> warnings;

    SystemReport()
        : patients(0), doctors(0), appointments(0), records(0), prescriptions(0), bills(0),
          totalBillValue(0) {}
};

template <class T>
Status collectCount(const Result<vector<T> >& r, size_t& count, SystemReport& report) {
    if (!r) return r.status();
    count = r.value().size();
    report.warnings.insert(report.warnings.end(), r.warnings().begin(), r.warnings().end());
    return Status::success();
}

class ReportService {
public:
    ReportService(PatientRepository& patients, DoctorRepository& doctors,
                  AppointmentRepository& appointments, RecordRepository& records,
                  PrescriptionRepository& prescriptions, BillRepository& bills)
        : patients_(patients), doctors_(doctors), appointments_(appointments), records_(records),
          prescriptions_(prescriptions), bills_(bills) {}

    Result<SystemReport> generate(const Session& session) const {
        Status sp = requirePermission(session, PERM_VIEW_REPORTS);
        if (!sp) return Result<SystemReport>::failure(sp.message);

        SystemReport report;
        Status s1 = collectCount(patients_.getAll(), report.patients, report);
        if (!s1) return Result<SystemReport>::failure(s1.message);
        Status s2 = collectCount(doctors_.getAll(), report.doctors, report);
        if (!s2) return Result<SystemReport>::failure(s2.message);
        Status s3 = collectCount(appointments_.getAll(), report.appointments, report);
        if (!s3) return Result<SystemReport>::failure(s3.message);
        Status s4 = collectCount(records_.getAll(), report.records, report);
        if (!s4) return Result<SystemReport>::failure(s4.message);
        Status s5 = collectCount(prescriptions_.getAll(), report.prescriptions, report);
        if (!s5) return Result<SystemReport>::failure(s5.message);

        Result<vector<Bill> > bills = bills_.getAll();
        Status s6 = collectCount(bills, report.bills, report);
        if (!s6) return Result<SystemReport>::failure(s6.message);
        for (size_t i = 0; i < bills.value().size(); ++i)
            report.totalBillValue += bills.value()[i].total();

        return Result<SystemReport>::success(report);
    }

private:
    PatientRepository& patients_;
    DoctorRepository& doctors_;
    AppointmentRepository& appointments_;
    RecordRepository& records_;
    PrescriptionRepository& prescriptions_;
    BillRepository& bills_;
};

class DataService {
public:
    explicit DataService(StorageAdmin& storage) : storage_(storage) {}

    Result<string> location(const Session& session) const {
        Status s = requirePermission(session, PERM_MANAGE_DATA);
        if (!s) return Result<string>::failure(s.message);
        return Result<string>::success(storage_.location());
    }

    Result<string> createBackup(const Session& session) const {
        Status s = requirePermission(session, PERM_MANAGE_DATA);
        if (!s) return Result<string>::failure(s.message);
        return storage_.createBackup();
    }

private:
    StorageAdmin& storage_;
};

}  // namespace ehc

#endif
