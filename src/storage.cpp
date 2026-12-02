#ifndef EHC_STORAGE_CPP
#define EHC_STORAGE_CPP

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

#include "domain.cpp"

using namespace std;

namespace ehc {

// ============================================================================
// 3. REPOSITORY INTERFACES & FILE STORAGE
// ============================================================================

template <class T>
class Repository {
public:
    virtual ~Repository() {}
    virtual Status add(const T& item) = 0;
    virtual Result<vector<T> > getAll() const = 0;
    virtual Result<Found<T> > findById(int id) const = 0;
};

typedef Repository<Patient> PatientRepository;
typedef Repository<Doctor> DoctorRepository;
typedef Repository<MedicalRecord> RecordRepository;
typedef Repository<Prescription> PrescriptionRepository;
typedef Repository<Bill> BillRepository;

class AppointmentRepository : public Repository<Appointment> {
public:
    virtual Status update(const Appointment& appointment) = 0;
};

class UserRepository {
public:
    virtual ~UserRepository() {}
    virtual Status add(const UserAccount& user) = 0;
    virtual Status update(const UserAccount& user) = 0;
    virtual Result<vector<UserAccount> > getAll() const = 0;
    virtual Result<Found<UserAccount> > findByUsername(const string& username) const = 0;
};

class StorageAdmin {
public:
    virtual ~StorageAdmin() {}
    virtual string location() const = 0;
    virtual Result<string> createBackup() = 0;
};

namespace file_detail {

inline string joinPath(const string& dir, const string& file) {
    if (dir.empty() || dir == ".") return file;
    char back = dir[dir.size() - 1];
    return (back == '/' || back == '\\') ? (dir + file) : (dir + "/" + file);
}

inline bool fileExists(const string& path) {
    ifstream in(path.c_str(), ios::binary);
    return in.good();
}

inline string countError(size_t expected, size_t found) {
    return "expected " + toStr(expected) + " fields but found " + toStr(found);
}

inline string timestamp() {
    time_t t = time(NULL);
    tm* tmPtr = localtime(&t);
    if (!tmPtr) return "00000000-000000";
    char buf[32];
    strftime(buf, sizeof(buf), "%Y%m%d-%H%M%S", tmPtr);
    return buf;
}

}  // namespace file_detail

inline vector<string> splitFields(const string& line) {
    vector<string> fields;
    string current;
    for (size_t i = 0; i < line.size(); ++i) {
        if (line[i] == '|') {
            fields.push_back(current);
            current.clear();
        } else {
            current += line[i];
        }
    }
    fields.push_back(current);
    return fields;
}

inline string joinFields(const vector<string>& fields) {
    string out;
    for (size_t i = 0; i < fields.size(); ++i) {
        if (i > 0) out += '|';
        out += fields[i];
    }
    return out;
}

inline bool parseInt(const string& text, int& out) {
    if (text.empty()) return false;
    errno = 0;
    char* end = NULL;
    long v = strtol(text.c_str(), &end, 10);
    if (errno != 0 || end == text.c_str() || *end != '\0') return false;
    if (v < -2147483647L || v > 2147483647L) return false;
    out = static_cast<int>(v);
    return true;
}

inline bool parseDouble(const string& text, double& out) {
    if (text.empty()) return false;
    errno = 0;
    char* end = NULL;
    double v = strtod(text.c_str(), &end);
    bool finite = (v == v) && ((v - v) == 0.0);
    if (errno != 0 || end == text.c_str() || *end != '\0' || !finite) return false;
    out = v;
    return true;
}

inline string formatDouble(double value) {
    ostringstream out;
    out << fixed << setprecision(2) << value;
    return out.str();
}

namespace file_detail {

inline bool toInt(const vector<string>& f, size_t i, int& out, string& error, const char* name) {
    if (parseInt(f[i], out)) return true;
    error = string("invalid number in field '") + name + "'";
    return false;
}

inline bool toDouble(const vector<string>& f, size_t i, double& out, string& error,
                     const char* name) {
    if (parseDouble(f[i], out)) return true;
    error = string("invalid amount in field '") + name + "'";
    return false;
}

inline bool decodeDate(const vector<string>& f, size_t startIdx, Date& out, string& error) {
    int d = 0, m = 0, y = 0;
    if (!toInt(f, startIdx, d, error, "day") || !toInt(f, startIdx + 1, m, error, "month") ||
        !toInt(f, startIdx + 2, y, error, "year")) {
        return false;
    }
    out = Date(d, m, y);
    return true;
}

}  // namespace file_detail

class FileTable {
public:
    FileTable(const string& path, const string& displayName)
        : path_(path), displayName_(displayName) {}

    const string& path() const { return path_; }
    const string& displayName() const { return displayName_; }

    Status ensureExists() const {
        if (file_detail::fileExists(path_)) return Status::success();
        ofstream out(path_.c_str(), ios::app);
        if (!out) return Status::failure("Cannot create data file: " + path_);
        return Status::success();
    }

    Result<vector<string> > readLines() const {
        if (!file_detail::fileExists(path_))
            return Result<vector<string> >::success(vector<string>());

        ifstream in(path_.c_str());
        if (!in) return Result<vector<string> >::failure("Cannot read data file: " + path_);

        vector<string> lines;
        string line;
        while (getline(in, line)) {
            if (!line.empty() && line[line.size() - 1] == '\r')
                line.erase(line.size() - 1);
            if (line.find_first_not_of(" \t") == string::npos) continue;
            lines.push_back(line);
        }
        if (in.bad()) return Result<vector<string> >::failure("I/O error reading: " + path_);
        return Result<vector<string> >::success(lines);
    }

    Status appendLine(const string& line) const {
        bool needsNewline = false;
        {
            ifstream in(path_.c_str(), ios::binary | ios::ate);
            if (in && in.tellg() > 0) {
                in.seekg(-1, ios::end);
                char last = 0;
                in.get(last);
                needsNewline = (last != '\n');
            }
        }
        ofstream out(path_.c_str(), ios::app | ios::binary);
        if (!out) return Status::failure("Cannot open data file for writing: " + path_);
        if (needsNewline) out << '\n';
        out << line << '\n';
        out.flush();
        if (!out) return Status::failure("Failed to write to data file: " + path_);
        return Status::success();
    }

    Status rewrite(const vector<string>& lines) const {
        const string tmp = path_ + ".tmp";
        {
            ofstream out(tmp.c_str(), ios::trunc | ios::binary);
            if (!out) return Status::failure("Cannot create temporary file: " + tmp);
            for (size_t i = 0; i < lines.size(); ++i) out << lines[i] << '\n';
            out.flush();
            if (!out) {
                remove(tmp.c_str());
                return Status::failure("Failed to write temporary file: " + tmp);
            }
        }
        if (file_detail::fileExists(path_)) remove(path_.c_str());
        if (rename(tmp.c_str(), path_.c_str()) != 0) {
            remove(tmp.c_str());
            return Status::failure("Cannot replace data file " + path_);
        }
        return Status::success();
    }

private:
    string path_;
    string displayName_;
};

// Function overloading for row encoding / decoding (Unit 2).
inline string encodeRow(const Patient& p) {
    vector<string> f;
    f.push_back(toStr(p.id()));
    f.push_back(p.name());
    f.push_back(toStr(p.age()));
    f.push_back(p.gender());
    f.push_back(p.phone());
    f.push_back(p.email());
    f.push_back(p.bloodGroup());
    f.push_back(p.problem());
    f.push_back(p.emergencyContact());
    return joinFields(f);
}

inline bool decodeRow(const vector<string>& f, Patient& out, string& error) {
    if (f.size() != 9) { error = file_detail::countError(9, f.size()); return false; }
    int id = 0, age = 0;
    if (!file_detail::toInt(f, 0, id, error, "id") ||
        !file_detail::toInt(f, 2, age, error, "age"))
        return false;
    out = Patient(id, f[1], age, f[3], f[4], f[5], f[6], f[7], f[8]);
    return true;
}

inline string encodeRow(const Doctor& d) {
    vector<string> f;
    f.push_back(toStr(d.id()));
    f.push_back(d.name());
    f.push_back(toStr(d.age()));
    f.push_back(d.gender());
    f.push_back(d.phone());
    f.push_back(d.email());
    f.push_back(d.specialization());
    f.push_back(formatDouble(d.consultationFee()));
    return joinFields(f);
}

inline bool decodeRow(const vector<string>& f, Doctor& out, string& error) {
    if (f.size() != 8) { error = file_detail::countError(8, f.size()); return false; }
    int id = 0, age = 0;
    double fee = 0;
    if (!file_detail::toInt(f, 0, id, error, "id") ||
        !file_detail::toInt(f, 2, age, error, "age") ||
        !file_detail::toDouble(f, 7, fee, error, "fee"))
        return false;
    out = Doctor(id, f[1], age, f[3], f[4], f[5], f[6], fee);
    return true;
}

inline string encodeRow(const Appointment& a) {
    vector<string> f;
    f.push_back(toStr(a.id()));
    f.push_back(toStr(a.patientId()));
    f.push_back(toStr(a.doctorId()));
    f.push_back(toStr(a.date().day()));
    f.push_back(toStr(a.date().month()));
    f.push_back(toStr(a.date().year()));
    f.push_back(toStr(a.hour()));
    f.push_back(a.reason());
    f.push_back(a.isCancelled() ? "CANCELLED" : "BOOKED");
    return joinFields(f);
}

inline bool decodeRow(const vector<string>& f, Appointment& out, string& error) {
    if (f.size() != 9) { error = file_detail::countError(9, f.size()); return false; }
    int id = 0, pid = 0, did = 0, hour = 0;
    Date date;
    if (!file_detail::toInt(f, 0, id, error, "appointmentId") ||
        !file_detail::toInt(f, 1, pid, error, "patientId") ||
        !file_detail::toInt(f, 2, did, error, "doctorId") ||
        !file_detail::decodeDate(f, 3, date, error) ||
        !file_detail::toInt(f, 6, hour, error, "hour"))
        return false;
    AppointmentStatus st;
    if (f[8] == "BOOKED") st = APPT_BOOKED;
    else if (f[8] == "CANCELLED") st = APPT_CANCELLED;
    else { error = "unknown status '" + f[8] + "'"; return false; }
    out = Appointment(id, pid, did, date, hour, f[7], st);
    return true;
}

inline string encodeRow(const MedicalRecord& r) {
    vector<string> f;
    f.push_back(toStr(r.id()));
    f.push_back(toStr(r.patientId()));
    f.push_back(toStr(r.doctorId()));
    f.push_back(toStr(r.visitDate().day()));
    f.push_back(toStr(r.visitDate().month()));
    f.push_back(toStr(r.visitDate().year()));
    f.push_back(r.diagnosis());
    f.push_back(r.treatment());
    f.push_back(r.testResult());
    f.push_back(r.notes());
    return joinFields(f);
}

inline bool decodeRow(const vector<string>& f, MedicalRecord& out, string& error) {
    if (f.size() != 10) { error = file_detail::countError(10, f.size()); return false; }
    int id = 0, pid = 0, did = 0;
    Date date;
    if (!file_detail::toInt(f, 0, id, error, "recordId") ||
        !file_detail::toInt(f, 1, pid, error, "patientId") ||
        !file_detail::toInt(f, 2, did, error, "doctorId") ||
        !file_detail::decodeDate(f, 3, date, error))
        return false;
    out = MedicalRecord(id, pid, did, date, f[6], f[7], f[8], f[9]);
    return true;
}

inline string encodeRow(const Prescription& p) {
    vector<string> f;
    f.push_back(toStr(p.id()));
    f.push_back(toStr(p.patientId()));
    f.push_back(toStr(p.doctorId()));
    f.push_back(toStr(p.date().day()));
    f.push_back(toStr(p.date().month()));
    f.push_back(toStr(p.date().year()));
    f.push_back(p.instructions());
    f.push_back(p.medicine().name());
    f.push_back(p.medicine().dosage());
    f.push_back(p.medicine().frequency());
    f.push_back(toStr(p.medicine().durationDays()));
    return joinFields(f);
}

inline bool decodeRow(const vector<string>& f, Prescription& out, string& error) {
    if (f.size() != 11) { error = file_detail::countError(11, f.size()); return false; }
    int id = 0, pid = 0, did = 0, days = 0;
    Date date;
    if (!file_detail::toInt(f, 0, id, error, "prescriptionId") ||
        !file_detail::toInt(f, 1, pid, error, "patientId") ||
        !file_detail::toInt(f, 2, did, error, "doctorId") ||
        !file_detail::decodeDate(f, 3, date, error) ||
        !file_detail::toInt(f, 10, days, error, "durationDays"))
        return false;
    out = Prescription(id, pid, did, date, Medicine(f[7], f[8], f[9], days), f[6]);
    return true;
}

inline string encodeRow(const Bill& b) {
    vector<string> f;
    f.push_back(toStr(b.id()));
    f.push_back(toStr(b.patientId()));
    f.push_back(formatDouble(b.consultation()));
    f.push_back(formatDouble(b.medicineCharge()));
    f.push_back(formatDouble(b.testCharge()));
    f.push_back(formatDouble(b.roomCharge()));
    f.push_back(formatDouble(b.discount()));
    f.push_back(formatDouble(b.tax()));
    f.push_back(formatDouble(b.total()));
    f.push_back(b.status() == BILL_PAID ? "PAID" : "UNPAID");
    return joinFields(f);
}

inline bool decodeRow(const vector<string>& f, Bill& out, string& error) {
    if (f.size() != 10) { error = file_detail::countError(10, f.size()); return false; }
    int id = 0, pid = 0;
    double v[7] = {0, 0, 0, 0, 0, 0, 0};
    if (!file_detail::toInt(f, 0, id, error, "billId") ||
        !file_detail::toInt(f, 1, pid, error, "patientId"))
        return false;
    static const char* const names[7] = {"consultation", "medicine", "tests", "room",
                                         "discount",     "tax",      "total"};
    for (size_t i = 0; i < 7; ++i)
        if (!file_detail::toDouble(f, i + 2, v[i], error, names[i])) return false;
    PaymentStatus st;
    if (f[9] == "PAID") st = BILL_PAID;
    else if (f[9] == "UNPAID") st = BILL_UNPAID;
    else { error = "unknown status '" + f[9] + "'"; return false; }
    out = Bill::restore(id, pid, v[0], v[1], v[2], v[3], v[4], v[5], v[6], st);
    return true;
}

inline string encodeRow(const UserAccount& u) {
    vector<string> f;
    f.push_back(u.username);
    f.push_back(roleToString(u.role));
    f.push_back(toStr(u.linkedPatientId));
    f.push_back(toStr(u.password.iterations));
    f.push_back(u.password.saltHex);
    f.push_back(u.password.hashHex);
    return joinFields(f);
}

inline bool decodeRow(const vector<string>& f, UserAccount& out, string& error) {
    if (f.size() != 6) { error = file_detail::countError(6, f.size()); return false; }
    Role role;
    if (!roleFromString(f[1], role)) { error = "unknown role '" + f[1] + "'"; return false; }
    UserAccount u;
    u.username = f[0];
    u.role = role;
    if (!file_detail::toInt(f, 2, u.linkedPatientId, error, "linkedPatientId") ||
        !file_detail::toInt(f, 3, u.password.iterations, error, "iterations"))
        return false;
    u.password.saltHex = f[4];
    u.password.hashHex = f[5];
    out = u;
    return true;
}

template <class T>
Result<vector<T> > loadTableRows(const FileTable& table) {
    Result<vector<string> > lines = table.readLines();
    if (!lines) return Result<vector<T> >::failure(lines.error());

    vector<T> items;
    vector<string> warnings;
    for (size_t i = 0; i < lines.value().size(); ++i) {
        T item;
        string error;
        if (decodeRow(splitFields(lines.value()[i]), item, error)) {
            items.push_back(item);
        } else {
            warnings.push_back(table.displayName() + " row " + toStr(i + 1) +
                               " skipped: " + error);
        }
    }
    return Result<vector<T> >::success(items, warnings);
}

template <class T>
Status replaceRowInTable(const FileTable& table, const T& replacement,
                         bool (*matches)(const T&, const T&), const char* notFoundMessage) {
    Result<vector<string> > lines = table.readLines();
    if (!lines) return lines.status();

    vector<string> out;
    bool replaced = false;
    for (size_t i = 0; i < lines.value().size(); ++i) {
        const string& line = lines.value()[i];
        T existing;
        string error;
        if (!replaced && decodeRow(splitFields(line), existing, error) &&
            matches(existing, replacement)) {
            out.push_back(encodeRow(replacement));
            replaced = true;
        } else {
            out.push_back(line);
        }
    }
    if (!replaced) return Status::failure(notFoundMessage);
    return table.rewrite(out);
}

template <class T, class Interface = Repository<T> >
class FileRepository : public Interface {
public:
    FileRepository(const string& path, const string& displayName)
        : table_(path, displayName) {}

    Status add(const T& item) { return table_.appendLine(encodeRow(item)); }

    Result<vector<T> > getAll() const { return loadTableRows<T>(table_); }

    Result<Found<T> > findById(int id) const {
        Result<vector<T> > all = getAll();
        if (!all) return Result<Found<T> >::failure(all.error());
        for (size_t i = 0; i < all.value().size(); ++i) {
            if (all.value()[i].id() == id) {
                Found<T> found;
                found.exists = true;
                found.item = all.value()[i];
                return Result<Found<T> >::success(found);
            }
        }
        return Result<Found<T> >::success(Found<T>());
    }

protected:
    static bool sameId(const T& a, const T& b) { return a.id() == b.id(); }

    Status replaceById(const T& replacement) {
        return replaceRowInTable<T>(table_, replacement, sameId, "Record not found.");
    }

    FileTable table_;
};

class FileAppointmentRepository : public FileRepository<Appointment, AppointmentRepository> {
public:
    FileAppointmentRepository(const string& path, const string& displayName)
        : FileRepository<Appointment, AppointmentRepository>(path, displayName) {}
    Status update(const Appointment& appointment) { return replaceById(appointment); }
};

class FileUserRepository : public UserRepository {
public:
    FileUserRepository(const string& path, const string& displayName)
        : table_(path, displayName) {}

    Status add(const UserAccount& user) { return table_.appendLine(encodeRow(user)); }

    Status update(const UserAccount& user) {
        return replaceRowInTable<UserAccount>(table_, user, sameUsername, "User not found.");
    }

    Result<vector<UserAccount> > getAll() const { return loadTableRows<UserAccount>(table_); }

    Result<Found<UserAccount> > findByUsername(const string& username) const {
        Result<vector<UserAccount> > all = getAll();
        if (!all) return Result<Found<UserAccount> >::failure(all.error());
        for (size_t i = 0; i < all.value().size(); ++i) {
            if (all.value()[i].username == username) {
                Found<UserAccount> found;
                found.exists = true;
                found.item = all.value()[i];
                return Result<Found<UserAccount> >::success(found);
            }
        }
        return Result<Found<UserAccount> >::success(Found<UserAccount>());
    }

private:
    static bool sameUsername(const UserAccount& a, const UserAccount& b) {
        return a.username == b.username;
    }

    FileTable table_;
};

class FileStorage : public StorageAdmin {
public:
    explicit FileStorage(const string& dataDirectory, const string& filePrefix = "")
        : dir_(dataDirectory.empty() ? "." : dataDirectory),
          prefix_(filePrefix),
          patients_(file_detail::joinPath(dir_, prefix_ + kFileNames[0]), kFileNames[0]),
          doctors_(file_detail::joinPath(dir_, prefix_ + kFileNames[1]), kFileNames[1]),
          appointments_(file_detail::joinPath(dir_, prefix_ + kFileNames[2]), kFileNames[2]),
          records_(file_detail::joinPath(dir_, prefix_ + kFileNames[3]), kFileNames[3]),
          prescriptions_(file_detail::joinPath(dir_, prefix_ + kFileNames[4]), kFileNames[4]),
          bills_(file_detail::joinPath(dir_, prefix_ + kFileNames[5]), kFileNames[5]),
          users_(file_detail::joinPath(dir_, prefix_ + kFileNames[6]), kFileNames[6]) {}

    Status initialize() {
        for (int i = 0; i < 7; ++i) {
            FileTable table(file_detail::joinPath(dir_, prefix_ + kFileNames[i]), kFileNames[i]);
            Status s = table.ensureExists();
            if (!s) return s;
        }
        return Status::success();
    }

    PatientRepository& patients() { return patients_; }
    DoctorRepository& doctors() { return doctors_; }
    AppointmentRepository& appointments() { return appointments_; }
    RecordRepository& records() { return records_; }
    PrescriptionRepository& prescriptions() { return prescriptions_; }
    BillRepository& bills() { return bills_; }
    UserRepository& users() { return users_; }

    string location() const { return dir_; }

    Result<string> createBackup() {
        const string stamp = file_detail::timestamp();
        string backupTag;
        for (int n = 0; n < 100; ++n) {
            string candidate =
                prefix_ + "backup-" + stamp + (n ? "-" + toStr(n) : "");
            if (!file_detail::fileExists(file_detail::joinPath(dir_, candidate + "-" + kFileNames[0]))) {
                backupTag = candidate;
                break;
            }
        }
        if (backupTag.empty())
            return Result<string>::failure("Cannot find a free backup name.");

        for (int i = 0; i < 7; ++i) {
            const string srcPath = file_detail::joinPath(dir_, prefix_ + kFileNames[i]);
            if (!file_detail::fileExists(srcPath)) continue;
            const string dstPath = file_detail::joinPath(dir_, backupTag + "-" + kFileNames[i]);
            ifstream src(srcPath.c_str(), ios::binary);
            ofstream dst(dstPath.c_str(), ios::binary | ios::trunc);
            if (!src || !dst)
                return Result<string>::failure(string("Backup failed for ") + kFileNames[i]);
            if (src.peek() != ifstream::traits_type::eof()) dst << src.rdbuf();
            dst.flush();
            if (!dst)
                return Result<string>::failure(string("Backup write failed for ") + kFileNames[i]);
        }
        return Result<string>::success(file_detail::joinPath(dir_, backupTag));
    }

    static const char* const kFileNames[7];

private:
    string dir_;
    string prefix_;
    FileRepository<Patient> patients_;
    FileRepository<Doctor> doctors_;
    FileAppointmentRepository appointments_;
    FileRepository<MedicalRecord> records_;
    FileRepository<Prescription> prescriptions_;
    FileRepository<Bill> bills_;
    FileUserRepository users_;
};

const char* const FileStorage::kFileNames[7] = {"patients.dat",      "doctors.dat",
                                                "appointments.dat",  "records.dat",
                                                "prescriptions.dat", "bills.dat",
                                                "users.dat"};

template <class T>
Status requireExists(const Repository<T>& repo, int id, const string& label) {
    Result<Found<T> > r = repo.findById(id);
    if (!r) return Status::failure(r.error());
    if (!r.value()) return Status::failure(label + " does not exist.");
    return Status::success();
}

template <class T>
Status requireNotExists(const Repository<T>& repo, int id, const string& label) {
    Result<Found<T> > r = repo.findById(id);
    if (!r) return Status::failure(r.error());
    if (r.value()) return Status::failure(label + " ID already exists.");
    return Status::success();
}

}  // namespace ehc

#endif
